#!/usr/bin/env python3
"""Run XC8-built HEX files in gpsim and check behaviour cycle-accurately.

    python3 -I tests/simulation/gpsim_check.py <dir-with-example-builds> [-o report.md]

<dir>/<example>/<example>.hex is expected (the layout tools/build.sh produces).
At 20 MHz one instruction cycle = 200 ns, so 1 ms = 5000 cycles, 1 s = 5,000,000.
Each scenario logs writes to chosen registers and asserts on values and timing.
"""
import argparse, os, pathlib, re, shutil, subprocess, sys, tempfile

CYC_PER_MS = 5000          # 20 MHz / 4
TOL = 0.002                # 0.2 % timing tolerance for constant delays

# ----------------------------------------------------------------------------- gpsim
def module_library(directory):
    """Homebrew supplies the optional devices as a static archive on macOS."""
    if os.environ.get("GPSIM_MODULE_LIBRARY"):
        return os.environ["GPSIM_MODULE_LIBRARY"]
    if sys.platform == "darwin" and shutil.which("brew"):
        prefix = subprocess.check_output(["brew", "--prefix", "gpsim"], text=True).strip()
        archive = pathlib.Path(prefix) / "lib/libgpsim_modules.a"
        if archive.is_file():
            library = pathlib.Path(directory) / "libgpsim_modules.dylib"
            subprocess.run(["clang++", "-dynamiclib", "-undefined", "dynamic_lookup",
                            "-Xlinker", "-force_load", "-Xlinker", str(archive),
                            "-o", str(library)], check=True)
            return str(library)
    return "libgpsim_modules"


def run_gpsim(hexfile, cycles, regs, extra="", mid=""):
    with tempfile.TemporaryDirectory() as td:
        td = pathlib.Path(td)
        log = td / "trace.log"
        stc = td / "run.stc"
        lines = [extra, f"log on {log}"] + [f"log w {r}" for r in regs] + ([mid] if mid else []) + [f"break c {cycles}", "run", "quit"]
        stc.write_text("\n".join(lines) + "\n")
        p = subprocess.run(["gpsim", "-i", "-p", "p16f877a", "-c", str(stc), str(hexfile)],
                           capture_output=True, text=True, timeout=600)
        events, cyc = [], 0
        if log.exists():
            for ln in log.read_text(errors="replace").splitlines():
                m = re.match(r"0x([0-9A-Fa-f]+) p16f877a", ln)
                if m:
                    cyc = int(m.group(1), 16); continue
                m = re.match(r"\s+Wrote: 0x([0-9A-Fa-f]+) to (\w+)\(0x([0-9A-Fa-f]+)\)", ln)
                if m and m.group(2) in regs:
                    events.append((cyc, m.group(2), int(m.group(1), 16)))
        return events, p.stdout + p.stderr

def series(events, reg):
    return [(c, v) for c, r, v in events if r == reg]

def changes(seq):
    """collapse consecutive identical values -> list of (cycle, value)"""
    out = []
    for c, v in seq:
        if not out or out[-1][1] != v:
            out.append((c, v))
    return out

def intervals_ok(times, expect, tol=TOL):
    bad = [(b - a) for a, b in zip(times, times[1:]) if abs((b - a) - expect) > expect * tol]
    return not bad, bad

# ----------------------------------------------------------------------------- HEX config
def config_word(hexfile):
    mem, base = {}, 0
    for ln in pathlib.Path(hexfile).read_text().split():
        n, addr, typ = int(ln[1:3], 16), int(ln[3:7], 16), int(ln[7:9], 16)
        data = bytes.fromhex(ln[9:9 + 2 * n])
        if typ == 4:
            base = int.from_bytes(data, "big") << 16
        elif typ == 0:
            for i, b in enumerate(data):
                mem[base + addr + i] = b
    if 0x400E not in mem:
        return None
    return mem[0x400E] | (mem.get(0x400F, 0xFF) << 8)

# ----------------------------------------------------------------------------- HD44780 model
class HD44780:
    """Minimal HD44780 model fed with (cycle, rs, en, nibble) pin states."""
    def __init__(self, cols=16):
        self.cols, self.ddram, self.addr, self.four_bit = cols, [" "] * 128, 0, False
        self.pending, self.busy_until, self.violations, self.cgram = None, 0, [], False
        self.display_on, self.first_cycle, self.instr = False, None, []
    def falling_edge(self, cyc, rs, nib):
        if self.first_cycle is None:
            self.first_cycle = cyc
        if cyc < self.busy_until:
            self.violations.append((cyc, self.busy_until - cyc))
        if not self.four_bit:                       # 8-bit interface: DB7..4 = nibble
            byte = nib << 4
            self.exec(cyc, rs, byte, eight=True)
            return
        if self.pending is None:
            self.pending = (rs, nib); return
        prs, hi = self.pending; self.pending = None
        self.exec(cyc, prs, (hi << 4) | nib)
    def exec(self, cyc, rs, b, eight=False):
        busy = 37 * CYC_PER_MS // 1000
        if rs:
            if not self.cgram:
                self.ddram[self.addr & 0x7F] = chr(b) if 32 <= b < 127 else "?"
            self.addr += 1
        else:
            self.instr.append(b)
            if b == 0x01:   self.ddram = [" "] * 128; self.addr = 0; busy = 1520 * CYC_PER_MS // 1000
            elif b in (0x02, 0x03): self.addr = 0; busy = 1520 * CYC_PER_MS // 1000
            elif b & 0x80:  self.addr = b & 0x7F; self.cgram = False
            elif b & 0x40:  self.cgram = True
            elif b & 0x20:  self.four_bit = not (b & 0x10)
            elif b & 0x08:  self.display_on = bool(b & 0x04)
        self.busy_until = cyc + busy
    def row(self, n):
        start = {1: 0x00, 2: 0x40, 3: self.cols, 4: 0x40 + self.cols}[n]
        return "".join(self.ddram[start:start + self.cols])

def decode_lcd(events, reg="portb", rs=4, en=5, d4=0):
    lcd, prev = HD44780(), None
    snapshots = []
    for c, r, v in events:
        if r != reg:
            continue
        e = (v >> en) & 1
        if prev is not None and prev == 1 and e == 0:
            lcd.falling_edge(c, (v >> rs) & 1, (v >> d4) & 0xF)
            snapshots.append((c, lcd.row(1), lcd.row(2)))
        prev = e
    return lcd, snapshots

# ----------------------------------------------------------------------------- scenarios
def sc_blink(hexf, reg="portb"):
    ev, _ = run_gpsim(hexf, 12_000_000, [reg, "trisb"])
    rb1 = changes([(c, (v >> 1) & 1) for c, v in series(ev, reg)])
    rb1 = [x for x in rb1 if x[0] > 0]
    times = [c for c, _ in rb1[1:]]
    ok_t, bad = intervals_ok(times, 200 * CYC_PER_MS)
    tris_ok = any(((v >> 1) & 1) == 0 for _, v in series(ev, "trisb"))
    n = len(times)
    return (ok_t and n >= 10 and tris_ok,
            f"RB1 toggles={n} in 2.4 s, every {(times[1]-times[0])/CYC_PER_MS if n>1 else 0:.3f} ms "
            f"(want 200.000 +-0.2%), off-tolerance={len(bad)}, TRISB1 cleared={tris_ok}")

def sc_sequence(hexf, reg, expect, step_ms, cycles):
    ev, _ = run_gpsim(hexf, cycles, [reg])
    ch = changes(series(ev, reg))
    vals = [v for _, v in ch]
    # skip power-on writes before the first expected value
    while vals and vals[0] != expect[0]:
        vals.pop(0); ch.pop(0)
    got = vals[:len(expect)]
    zero_after_start = any(v == 0 for v in vals)
    ok_t, bad = intervals_ok([c for c, _ in ch[:len(expect)]], step_ms * CYC_PER_MS)
    ok = got == expect and ok_t and not zero_after_start
    return ok, (f"{reg}: {' '.join(f'{v:02X}' for v in got)} | step {(ch[1][0]-ch[0][0])/CYC_PER_MS if len(ch)>1 else 0:.3f} ms "
                f"(want {step_ms}) | all-zero seen={zero_after_start} | off-tolerance={len(bad)}")

def sc_lcd_hello(hexf):
    ev, _ = run_gpsim(hexf, 15_000_000, ["portb", "trisb"])
    lcd, snaps = decode_lcd(ev)
    counts = sorted({int(m.group(1)) for _, _, r2 in snaps for m in [re.match(r"Count: +(-?\d+)", r2)] if m})
    r1, r2 = lcd.row(1), lcd.row(2)
    init_ms = lcd.first_cycle / CYC_PER_MS if lcd.first_cycle else 0
    ok = (r1.startswith("Hello EasyPIC") and r2.startswith("Count:") and counts[:3] == [0, 1, 2]
          and not lcd.violations and lcd.display_on and lcd.four_bit and init_ms >= 40)
    return ok, (f"row1='{r1}' row2='{r2}' counts seen={counts} 4-bit={lcd.four_bit} on={lcd.display_on} "
                f"first E pulse at {init_ms:.1f} ms timing violations={len(lcd.violations)}")

def sc_mikroc_style(hexf):
    ev, _ = run_gpsim(hexf, 15_000_000, ["portb", "portd", "trisd"])
    lcd, _ = decode_lcd(ev)
    pd = changes(series(ev, "portd"))
    seq = [v for _, v in pd]
    has_whole_and_bit = len(seq) >= 2 and seq[0] == 0xFF and seq[1] == 0xFE
    rd7 = changes([(c, v >> 7) for c, v in pd if pd.index((c, v)) >= 2])
    ok_t, bad = intervals_ok([c for c, _ in rd7[:6]], 250 * CYC_PER_MS)
    ok = lcd.row(1).startswith("mikroC style") and has_whole_and_bit and ok_t and not lcd.violations
    return ok, (f"row1='{lcd.row(1)}' PORTD writes start {' '.join(f'{v:02X}' for v in seq[:4])} "
                f"(want FF FE: whole-port then .F0=0) RD7 period ok={ok_t} timing violations={len(lcd.violations)}")

def uart_peer():
    return "\n".join([f'module library "{MODULE_LIBRARY}"', "module load usart U1", "node ntx nrx",
                       "attach ntx portc6 U1.RXPIN", "attach nrx portc7 U1.TXPIN",
                       "U1.rxbaud = 9600", "U1.txbaud = 9600"])


def sc_ctype(hexf):
    mid = 'break c 5000\nrun\nU1.tx = "a7z!"'
    events, _ = run_gpsim(hexf, 100000, ["txreg"], uart_peer(), mid)
    reply = bytes(v for _, v in series(events, "txreg"))
    return reply == b"A7Z!", repr(reply)


def sc_string(hexf):
    events, _ = run_gpsim(hexf, 90000, ["txreg"])
    reply = bytes(v for _, v in series(events, "txreg"))
    return reply == b"blue", repr(reply)


def sc_stdlib(hexf):
    events, _ = run_gpsim(hexf, 100000, ["txreg"])
    reply = bytes(v for _, v in series(events, "txreg"))
    return reply == b"511", repr(reply)


def sc_trigonometry(hexf):
    events, _ = run_gpsim(hexf, 50000, ["portb"])
    return bool(series(events, "portb")[-1][1] & 2), "RB1 indicates sinE3(45) = cosE3(45) = 707"


def sc_time(hexf):
    events, _ = run_gpsim(hexf, 350000, ["portb"])
    return bool(series(events, "portb")[-1][1] & 2), "RB1 indicates Tuesday 2000-02-29"


def sc_keypad(hexf):
    # Close row 1 to column 2 (zero-based), and pull all four columns high.
    wiring = [f'module library "{MODULE_LIBRARY}"']
    for col in range(4):
        wiring.extend([f"module load pullup P{col}", f"node col{col}",
                       f"attach col{col} P{col}.pin portd{col + 4}" + (" portd1" if col == 2 else "")])
    events, _ = run_gpsim(hexf, 14000, ["portb"], "\n".join(wiring))
    sampled = [v for _, v in series(events, "portb")]
    return len(sampled) > 3 and sampled[-3:] == [7, 7, 7], f"row 2 column 3 gives {sampled[-3:]}"

def sc_sound(hexf):
    events, _ = run_gpsim(hexf, 1100000, ["portb"])
    edges = changes([(c, v & 2) for c, v in series(events, "portb")])
    rises = [c for c, high in edges if high]
    falls = [c for c, high in edges if not high and rises and c > rises[0]]
    periods = [b - a for a, b in zip(rises, rises[1:])]
    widths = [fall - rise for rise, fall in zip(rises, falls)]
    ok = (len(rises) == len(falls) == 100 and all(4850 <= p <= 5150 for p in periods)
          and all(2375 <= width <= 2625 for width in widths))
    return ok, (f"{len(rises)} pulses, period {min(periods, default=0)}..{max(periods, default=0)}"
                f" cycles, high {min(widths, default=0)}..{max(widths, default=0)}")

def sc_soft_i2c(hexf):
    wiring = "\n".join([f'module library "{MODULE_LIBRARY}"', "module load pullup CK",
                        "module load pullup DA", "node ck da", "attach ck CK.pin portd0",
                        "attach da DA.pin portd1"])
    events, _ = run_gpsim(hexf, 90000, ["trisd", "portb"], wiring)
    states = [v & 3 for _, v in series(events, "trisd")]
    bits = [(b >> 1) & 1 for a, b in zip(states, states[1:]) if not a & 1 and b & 1]
    starts = any(a == 3 and b == 1 for a, b in zip(states, states[1:]))
    stops = any(a == 1 and b == 3 for a, b in zip(states, states[1:]))
    ok = starts and stops and bits[:9] == [1,0,1,0,0,1,0,1,1] and series(events, "portb")[-1][1] & 2
    return bool(ok), f"START, SDA on rising SCL {bits}, STOP, NACK on RB1"


def sc_soft_spi(hexf):
    wiring = "node loopback\nattach loopback portd3 portd4"
    events, _ = run_gpsim(hexf, 16000, ["portd", "portb"], wiring)
    outputs = series(events, "portd")
    clocks = [(cy, int(bool(now & 16))) for (_, prev), (cy, now) in zip(outputs, outputs[1:])
              if prev & 4 and not now & 4]
    bits = [bit for _, bit in clocks]
    periods = [b[0] - a[0] for a, b in zip(clocks, clocks[1:])]
    ok = bits == [1,0,1,0,0,1,0,1] and all(220 <= p <= 280 for p in periods)
    return bool(ok and series(events, "portb")[-1][1] & 2), f"falling-edge bits {bits}, periods {periods}"


def sc_onewire(hexf):
    wiring = "\n".join([f'module library "{MODULE_LIBRARY}"', "module load pullup DQ",
                        "DQ.resistance = 4700", "node wire", "attach wire portd0 DQ.pin"])
    def pulse(start, stop):
        return f"break c {start}\nrun\nDQ.voltage = 0\nbreak c {stop}\nrun\nDQ.voltage = 5"

    def trace(mid):
        events, _ = run_gpsim(hexf, 4100000, ["trisd", "portb"], wiring, mid)
        edges = changes([(c, v & 1) for c, v in series(events, "trisd")])
        lows = [(a, b) for (a, state), (b, _) in zip(edges, edges[1:]) if not state]
        return lows, series(events, "portb")[-1][1] & 2

    # A resistor-controlled peer pulls down during each presence window.
    # Discover the slot positions from the running firmware at each optimization.
    reset, _ = trace("")
    first = reset[0][1]
    presence = pulse(first + 150, first + 750)
    first_cmd, _ = trace(presence)
    if len(first_cmd) != 18:
        return False, f"expected convert command and next reset, got {len(first_cmd)} slots"
    second = first_cmd[17][1]
    presence += "\n" + pulse(second + 150, second + 750)
    slots, _ = trace(presence)
    if len(slots) != 106:
        return False, f"expected reset/commands and 72 read slots, got {len(slots)}"
    commands = slots[1:17] + slots[18:34]
    want = [(byte >> bit) & 1 for byte in (0xcc, 0x44, 0xcc, 0xbe) for bit in range(8)]
    timing = (all(2400 <= slots[i][1] - slots[i][0] <= 2700 for i in (0, 17))
              and all((5 <= b-a <= 75) if bit else (300 <= b-a <= 600)
                      for (a, b), bit in zip(commands, want))
              and all(5 <= b-a <= 75 for a, b in slots[34:]))
    # +25 C in 1/16 C units, TH/TL defaults, 12-bit resolution and Dallas CRC8.
    scratch = bytes.fromhex("90 01 4b 46 7f ff 0c 10 33")
    def read_scratch(data):
        bits = [(byte >> bit) & 1 for byte in data for bit in range(8)]
        # The peer holds zero through the sample, then releases during the slot.
        reply = [pulse(a - 8, a + 200) for (a, _), bit in zip(slots[34:], bits) if not bit]
        return trace("\n".join([presence, *reply]))[1]

    valid = read_scratch(scratch)
    corrupt = read_scratch(scratch[:-1] + bytes([scratch[-1] ^ 1]))
    ok = timing and valid and not corrupt
    return bool(ok), f"reset {first_cmd[0][1]-first_cmd[0][0]} cycles, 25 C accepted, corrupt CRC rejected"



def sc_manchester(hexf):
    start, half, byte = 20000, 5000, 0xa6
    pattern = [0,0,0,1]
    for bit in range(7, -1, -1):
        value = (byte >> bit) & 1
        pattern.extend([1 ^ value, value])
    pattern.append(1)
    frames = [(start + i * half, state) for i, state in enumerate(pattern) if not i or pattern[i-1] != state]
    stimulus = "\n".join(["stimulus asynchronous_stimulus", "initial_state 1", "start_cycle 0",
                   "{ " + ", ".join(f"{cy}, {v}" for cy, v in frames) + " }",
                   "name txpeer", "end", "node rx", "attach rx portd3 txpeer"])
    events, _ = run_gpsim(hexf, 260000, ["portb", "portd"], stimulus)
    tx = changes([(c, int(bool(v & 4))) for c, v in series(events, "portd")])
    origin = next((c for c, v in tx if not v and c > start), None)
    if origin is None:
        return False, "no echoed start marker"
    observed = [next(v for c, v in reversed(tx) if c <= origin + i * half + half // 2)
                for i in range(len(pattern))]
    return series(events, "portb")[-1][1] == byte and observed == pattern, f"received and echoed 0x{byte:02x} at 500 bit/s"


def sc_ps2(hexf):
    times = {"clk": [], "data": []}
    for i, (byte, corrupt) in enumerate([(0x12,0), (0x1c,0), (0xf0,0), (0x12,0), (0x1c,0), (0x32,1)]):
        bits = [(byte >> n) & 1 for n in range(8)]
        frame = [0] + bits + [1 ^ (sum(bits) & 1) ^ corrupt, 1]
        for n, data in enumerate(frame):
            edge = 6000 + i * 14000 + n * 400
            times["data"].append((edge, data))
            times["clk"].extend([(edge+100, 0),(edge+300, 1)])
    script = []
    for signal, pin in [("clk",1),("data",0)]:
        pairs = times[signal]
        script.extend(["stimulus asynchronous_stimulus", "initial_state 1", "start_cycle 0",
                       "{ " + ", ".join(f"{c}, {v}" for c, v in pairs) + " }",
                       f"name {signal}", "end", f"node n{pin}", f"attach n{pin} portd{pin} {signal}"])
    events, _ = run_gpsim(hexf, 120000, ["txreg"], "\n".join(script))
    out = bytes(v for _, v in series(events, "txreg"))
    return out == b"Aa", f"Shift/make/break/parity sequence produced {out!r}"


def sc_rs485(hexf):
    def frame(header):
        body = [7, header, 0x41]
        crc = 0
        for byte in body:
            crc ^= byte
            for _ in range(8):
                crc = ((crc << 1) ^ (7 if crc & 128 else 0)) & 255
        escaped = []
        for byte in [*body, crc]:
            escaped.extend([0x7d, byte ^ 0x20] if byte in (0x7d,0x96,0xa9) else [byte])
        return [0x96, *escaped, 0xa9]
    mid = "\n".join(f"break c {9000 + i*6500}\nrun\nU1.tx = {byte}" for i, byte in enumerate(frame(1)))
    events, _ = run_gpsim(hexf, 120000, ["txreg","portd"], uart_peer(), mid)
    out = series(events,"txreg")
    direction = changes([(c, bool(v & 4)) for c, v in series(events,"portd")])
    ok = [v for _,v in out] == frame(0x81) and len(direction) == 3 and direction[-2][1]
    if ok:
        ok = direction[-2][0] < out[0][0] and not direction[-1][1] and direction[-1][0] - out[-1][0] >= 5100
    return bool(ok), f"echo bytes {[v for _,v in out]}, DE transitions {direction}"


def sc_flash(hexf):
    events, _ = run_gpsim(hexf, 250000, ["portb","eecon1","eeadr"])
    writes = [(c, v) for c,v in series(events,"eecon1") if v & 0x86 == 0x86]
    pins = series(events,"portb")
    return bool(pins and pins[-1][1] & 2 and len(writes) >= 4), f"program writes {len(writes)}, RB1 readback {pins[-1:]}"


def sc_expander(hexf):
    events, _ = run_gpsim(hexf, 85000, ["sspbuf","portb"])
    data = [v for _,v in series(events,"sspbuf")]
    pins = [v for _,v in series(events,"portb")]
    ok = data[-6:] == [0x40,0,0xfe,0x40,0x14,1] and pins and pins[-1] & 3 == 3
    return bool(ok), f"MCP23S17 direction and output transactions {data[-6:]}"


def sc_glcd(hexf):
    events, _ = run_gpsim(hexf, 1500000, ["portb","portd"])
    ram = [bytearray(1024),bytearray(1024)]
    page, x, enabled = [0,0], [0,0], [False,False]
    ctrl = data = 0
    for _, reg, value in events:
        if reg == "portd":
            data = value
        else:
            if ctrl & 16 and not value & 16 and not ctrl & 8:
                for side in range(2):
                    if not ctrl & (1 << side): continue
                    if ctrl & 4:
                        ram[side][page[side]*64 + x[side]] = data
                        x[side] = (x[side]+1) & 63
                    elif data & 0xf8 == 0xb8: page[side] = data & 7
                    elif data & 0xc0 == 0x40: x[side] = data & 63
                    elif data == 0x3f: enabled[side] = True
            ctrl = value
    row = ram[0][128:192]+ram[1][128:192]
    return all(enabled) and row[60:65]==bytes([127,8,8,8,127]) and any(row[66:71]), "page 2 displays Hi across the two KS0108 chips"


def sc_t6963c(hexf):
    wiring = "\n".join([f'module library "{MODULE_LIBRARY}"', "module load pullup S0",
                        "module load pullup S1", "node d0 d1", "attach d0 S0.pin portd0",
                        "attach d1 S1.pin portd1"])
    events, _ = run_gpsim(hexf, 2200000, ["portb","portd"], wiring)
    ctrl = data = ptr = 0
    params, mem, settings = [], {}, {}
    for _, reg, value in events:
        if reg == "portd": data = value
        else:
            if not ctrl & 1 and value & 1 and ctrl & 8:
                if ctrl & 4:
                    if data in (0x24,0x40,0x41,0x42,0x43) and len(params)>=2:
                        word = params[-2] | (params[-1]<<8)
                        if data==0x24: ptr=word
                        else: settings[data]=word
                    if data==0xc0 and params:
                        mem[ptr]=params[-1]; ptr+=1
                    params=[]
                else: params.append(data)
            ctrl=value
    out = bytes(mem.get(3840+i,255) for i in range(3))
    return settings=={0x40:3840,0x41:30,0x42:0,0x43:30} and out==bytes([48,41,35]), f"area/home {settings}, ROM text bytes {list(out)}"


def sc_s1d13700(hexf):
    events, _ = run_gpsim(hexf, 2200000, ["portb","portd"])
    ctrl=data=cmd=ptr=0
    params=[]; text={}
    for _,reg,v in events:
        if reg=="portd": data=v
        else:
            if not ctrl & 1 and v & 1 and not ctrl & 16 and ctrl & 8:
                if ctrl & 4: cmd=data; params=[]
                elif cmd==0x42: text[ptr]=data; ptr+=1
                else:
                    params.append(data)
                    if cmd==0x46 and len(params)==2: ptr=params[0]|(params[1]<<8)
            ctrl=v
    out=bytes(text.get(i,0) for i in range(4))
    return out==b"PIC " and text.get(1199)==32, f"VRAM text {out!r}, last text cell {text.get(1199)}"


def sc_spi_lcd(hexf):
    events, _ = run_gpsim(hexf, 750000, ["sspbuf"])
    transfers = [v for _, v in series(events, "sspbuf")]
    writes = [transfers[i+1:i+3] for i in range(0, len(transfers)-2, 3)
              if transfers[i] == 0x40]
    edges = [(v >> 4, bool(v & 4)) for r,v in writes if r == 0x15 and v & 8]
    output = [((a << 4) | b, rs) for (a,rs),(b,_) in zip(edges[4::2],edges[5::2])]
    reset = [x for x,_ in edges[:4]] == [3,3,3,2]
    ok = reset and output[-4:] == [(0xc2,False),(80,True),(73,True),(67,True)]
    return ok, f"HD44780 cursor and PIC bytes {output[-4:]}"


def sc_spi_lcd8(hexf):
    events, _ = run_gpsim(hexf, 750000, ["sspbuf"])
    transfers = [v for _, v in series(events, "sspbuf")]
    writes = [transfers[i+1:i+3] for i in range(0, len(transfers)-2, 3)
              if transfers[i] == 0x40]
    data = 0
    output = []
    for reg, value in writes:
        if reg == 0x15: data = value
        if reg == 0x14 and value & 16: output.append((data, bool(value & 4)))
    reset = output[:4] == [(0x30,False)]*3 + [(0x38,False)]
    ok = reset and output[-4:] == [(0xc2,False),(80,True),(73,True),(67,True)]
    return ok, f"HD44780 cursor and PIC bytes {output[-4:]}"


def sc_spi_glcd(hexf):
    events, _ = run_gpsim(hexf, 650000, ["sspbuf"])
    data = [v for _,v in series(events,"sspbuf")]
    control = value = 0
    enabled = [False,False]
    page = [0,0]
    col = [0,0]
    cells = {}
    for i in range(0,len(data)-2,3):
        op, reg, d = data[i:i+3]
        if op != 0x40: continue
        if reg == 0x15: value = d
        if reg != 0x14: continue
        if (control & 0x30) == 0x30 and not d & 16 and not control & 8:
            side = 1 if control & 2 else 0
            if control & 4:
                cells[page[side],64*side+col[side]] = value
                col[side] = (col[side]+1)&63
            elif value == 0x3f: enabled[side] = True
            elif value & 0xf8 == 0xb8: page[side] = value & 7
            elif value & 0xc0 == 0x40: col[side] = value & 63
        control = d
    glyph = [cells.get((2,x)) for x in range(60,65)]
    return all(enabled) and glyph == [127,8,8,8,127], f"KS0108 H across both chips {glyph}"


def sc_spi_t6963c(hexf):
    wiring = "\n".join([f'module library "{MODULE_LIBRARY}"', "module load pullup Ready",
                         "node sdi", "attach sdi Ready.pin portc4"])
    events, _ = run_gpsim(hexf, 900000, ["sspbuf"], wiring)
    spi = [v for _,v in series(events,"sspbuf")]
    control = data = pointer = 0
    params, settings, ram = [], {}, {}
    for i in range(0,len(spi)-2,3):
        op, reg, value = spi[i:i+3]
        if op != 0x40: continue
        if reg == 0x15: data = value
        if reg != 0x14: continue
        if not control & 1 and value & 1 and control & 8:
            if control & 4:
                if data in (0x24,0x40,0x41,0x42,0x43) and len(params)>=2:
                    word = params[-2] | params[-1]<<8
                    if data == 0x24: pointer = word
                    else: settings[data] = word
                if data == 0xc0 and params:
                    ram[pointer] = params[-1]; pointer += 1
            else: params.append(data)
        control = value
    chars = [ram.get(i) for i in range(3840,3843)]
    return settings == {0x40:3840,0x41:30,0x42:0,0x43:30} and chars == [48,41,35], f"T6963C RAM layout {settings}, text {chars}"


def sc_touch_panel(hexf):
    wiring = analog_source(2.5) + "\n" + "module load pullup YSRC\nYSRC.voltage = 4.8\nYSRC.resistance = 1000\nnode yan\nattach yan porta1 YSRC.pin"
    events, _ = run_gpsim(hexf, 750000, ["portc","txreg"], wiring)
    coords = [v for _,v in series(events,"txreg")]
    drives = [v & 3 for _,v in series(events,"portc")]
    ok = len(coords)>=2 and 62<=coords[0]<=64 and 1<=coords[1]<=3 and 1 in drives and 2 in drives
    return ok, f"fixed ADC nodes, first coordinate {coords[:2]}, both electrode drive phases {1 in drives and 2 in drives}"


def sc_canspi(hexf):
    events, _ = run_gpsim(hexf, 750000, ["portc","sspbuf"])
    transactions, frame = [], []
    selected = False
    for _, reg, value in events:
        if reg == "portc":
            active = not (value & 1)
            if selected and not active:
                transactions.append(frame); frame = []
            selected = active
        elif selected: frame.append(value)
    expected = [2,0x31,0x64,0x20,0,0,2,0x50,0x49]
    timing = [2,0x2a,1] in transactions and [2,0x29,0x90] in transactions
    return timing and expected in transactions and [2,0x30,11] in transactions, "MCP2515 timing, ID 0x321, DLC 2, PI payload and TXREQ on SPI"


def sc_mmc(hexf):
    wiring = "\n".join([f'module library "{MODULE_LIBRARY}"', "module load pullup NoCard",
                         "node sdi", "attach sdi NoCard.pin portc4"])
    events, _ = run_gpsim(hexf, 650000, ["portc","sspbuf","portb"], wiring)
    selected = False
    idle = 0; frame=[]; commands=[]
    for _,reg,value in events:
        if reg=="portc":
            active=not(value&1)
            if selected and not active and frame: commands.append(frame); frame=[]
            selected=active
        elif reg=="sspbuf":
            if selected: frame.append(value)
            elif not commands and value==255: idle+=1
    cmd0=[255,0x40,0,0,0,0,0x95]
    out=series(events,"portb")
    return idle>=10 and any(f[:7]==cmd0 for f in commands) and out and (out[-1][1]&3)==2, f"startup idle bytes {idle}, CMD0 retries {len(commands)}, missing-card LED {out[-1:]}"


def sc_memory_manager(hexf):
    events, _ = run_gpsim(hexf, 100000, ["portb"])
    out = series(events,"portb")
    return bool(out and out[-1][1]&1), f"RB0 full coalescing and pointer readback {out[-1:]}"


def sc_printout(hexf):
    events, _ = run_gpsim(hexf, 350000, ["txreg"])
    data = bytes(v for _,v in series(events,"txreg"))
    return data == b"ID=002A count=-7%", f"UART sink {data!r}"


def sc_spi_active(hexf):
    events, _=run_gpsim(hexf,85000,["sspbuf","txreg"])
    spi=series(events,"sspbuf"); uart=series(events,"txreg")
    return bool(spi and uart and spi[-1][1]==uart[-1][1]==0xa5), "0xA5 from the SSP and selected UART sink"


def sc_builtins(hexf):
    events, _=run_gpsim(hexf,85000,["portb","txreg"])
    edges=changes([(c,v&1) for c,v in series(events,"portb")])
    highs=[edges[i+1][0]-e[0] for i,e in enumerate(edges[:-1]) if e[1]]
    out=series(events,"txreg")
    return bool(highs and 20000<=highs[-1]<=21100 and out and out[-1][1]==0x87), f"four-ms delay {highs} cycles and swapped byte {out[-1:]}"


def sc_link(hexf):
    # A damaged partial frame runs into a valid start one byte early.
    stream = bytes.fromhex("01 aa 41 aa 42 31 26 aa 11 22 66")
    mid = "\n".join(f"break c {9000 + i*6500}\nrun\nU1.tx = {b}" for i, b in enumerate(stream))
    ev, _ = run_gpsim(hexf, 100000, ["portd", "portb"], uart_peer(), mid)
    args = [v for _, v in series(ev, "portd")]
    toggles = [v & 1 for _, v in changes(series(ev, "portb"))]
    return args == [0, 0x31, 0x22] and toggles == [0, 1, 0], f"decoded arguments {args}, RB0 {toggles}"


def sc_link_tx(hexf):
    ev, _ = run_gpsim(hexf, 26000, ["portd"])
    edges = changes([(cy, (v >> 7) & 1) for cy, v in series(ev, "portd")])
    limit, data = 0, []
    for _ in range(4):
        start = next((c for (p, a), (c, b) in zip(edges, edges[1:]) if c > limit and a and not b), None)
        if start is None: break
        bits = [next(b for c, b in reversed(edges) if c <= start + (i + 0.5) * 520.83)
                for i in range(10)]
        if bits[0] or not bits[-1]: break
        data.append(sum(bits[i+1] << i for i in range(8)))
        limit = start + 9.5 * 520.83
    return data == [0xaa, 0x41, 0x12, 6], f"RD7 9600 8N1 frame {data}"


def sc_dfplayer(hexf):
    ev, _ = run_gpsim(hexf, 5800000, ["txreg"])
    tx = bytes(v for _, v in series(ev, "txreg"))
    wanted = bytes.fromhex("7e ff 06 06 00 00 12 fe e3 ef 7e ff 06 12 00 00 01 fe e8 ef")
    return tx == wanted, f"volume 18 and /MP3/0001.mp3: {tx.hex(' ')}"


def sc_servo(hexf, phase_cycles=50000):
    ev, _ = run_gpsim(hexf, 370000, ["portb"])
    results, rising = [], []
    for mask, target in [(1, 5000), (2, 10000)]:
        edges = changes([(cy, bool(v & mask)) for cy, v in series(ev, "portb")])
        rises = [cy for cy, level in edges if level]
        widths = [t1 - t0 for (t0, a), (t1, b) in zip(edges, edges[1:]) if a and not b]
        periods = [b-a for a, b in zip(rises, rises[1:])]
        ok = (len(widths) >= 3 and len(periods) >= 2 and all(abs(w-target) < 150 for w in widths)
              and all(abs(t-100000) < 650 for t in periods))
        results.append((ok, widths, periods))
        rising.append(rises)
    offsets = [b-a for a, b in zip(*rising)]
    phase_ok = len(offsets) >= 3 and all(abs(t-phase_cycles) < 400 for t in offsets)
    return phase_ok and all(r[0] for r in results), f"RB0/RB1 widths, periods {results}, offsets {offsets}"



def sc_hcsr04(hexf):
    fixture = "\n".join(["stimulus asynchronous_stimulus", "initial_state 0", "start_cycle 0",
                         "{ 4500, 1, 9500, 0 }", "name echo1", "end",
                         "node necho", "attach necho portd1 echo1"])
    ev, _ = run_gpsim(hexf, 550000, ["txreg", "portd", "portb"], fixture)
    output = bytes(v for _, v in series(ev, "txreg")).splitlines()
    edges = changes([(cy, value & 1) for cy, value in series(ev, "portd")])
    pulses = [end - start for (start, a), (end, b) in zip(edges, edges[1:]) if a and not b]
    ok = (len(output) == 2 and output[0].strip().isdigit() and 167 <= int(output[0]) <= 175
          and output[1] == b"none" and len(pulses) == 2 and all(50 <= t <= 65 for t in pulses))
    return ok, f"1 ms echo and missing echo: {output!r}, trigger widths {pulses} cycles"


def sc_r307(hexf):
    header = bytes.fromhex("ef 01 ff ff ff ff")
    password = header + bytes.fromhex("01 00 07 13 00 00 00 00 00 1b")
    count = header + bytes.fromhex("01 00 03 1d 00 21")
    packets = [(2550000, header + bytes.fromhex("07 00 03 00 00 0a")),
               (2620000, header + bytes.fromhex("07 00 05 00 01 23 00 30"))]
    mid = "\n".join(f"break c {start + i * 1000}\nrun\nU1.tx = {byte}"
                    for start, ack in packets for i, byte in enumerate(ack))
    events, _ = run_gpsim(hexf, 2700000, ["txreg", "portb", "portd"],
                          uart_peer().replace("9600", "57600"), mid)
    tx = bytes(byte for _, byte in series(events, "txreg"))
    ok = (tx == password + count and series(events, "portb")[-1][1] == 3
          and series(events, "portd")[-1][1] == 0x23)
    return ok, f"UART commands {tx.hex(' ')}, status and template count on ports B/D"


def sc_rc522(hexf):
    # Tie MISO low to model an absent reader. Validate bytes the PIC actually clocks.
    events, _ = run_gpsim(hexf, 1000000, ["sspbuf", "sspcon", "txreg", "portc"])
    data = [v for _, v in series(events, "sspbuf")]
    control = [v for _, v in series(events, "sspcon")]
    tx = bytes(v for _, v in series(events, "txreg"))
    pairs = list(zip(data[::2], data[1::2]))
    ok = (0x22 in control and (0x02, 0x0f) in pairs and (0xee, 0) in pairs
          and (0x12, 0x26) in pairs and (0x1a, 0x87) in pairs and b"00\r\n" in tx)
    return ok, f"Fosc/64, soft reset, version read and seven-bit REQA, UART {tx[:4]!r}"


def sc_eeprom(hexf):
    events, _=run_gpsim(hexf,150000,["portb","eeadr","eecon1"])
    ok=any(v==0x10 for _,v in series(events,"eeadr")) and any(v&2 for _,v in series(events,"eecon1"))
    pins=series(events,"portb")
    return bool(ok and pins and pins[-1][1]&1), "EEPROM write 0x10 and successful RB0 readback"


def sc_at24c(hexf):
    wiring="\n".join([f'module library "{MODULE_LIBRARY}"',"module load pullup SCL","module load pullup SDA",
                      "module load I2C-EEPROM256k nv","node scl sda","attach scl SCL.pin nv.SCL portc3","attach sda SDA.pin nv.SDA portc4"])
    ev, _ = run_gpsim(hexf, 300000, ["portb", "sspbuf"], wiring)
    bus = [v for _, v in series(ev, "sspbuf")]
    ok = series(ev, "portb")[-1][1] == 3 and 0xa1 in bus
    return ok, f"24C256 page boundary write/read, RB0/RB1 and bus bytes {bus}"


def sc_i2c(hexf):
    wiring="\n".join([f'module library "{MODULE_LIBRARY}"',"module load pullup SCL","module load pullup SDA",
                      "module load I2C-EEPROM256k nv","node scl sda","attach scl SCL.pin nv.SCL portc3","attach sda SDA.pin nv.SDA portc4"])
    events, _=run_gpsim(hexf,350000,["sspbuf","portb","sspcon2"],wiring)
    pins=series(events,"portb")
    return bool(any(v==0xa0 for _,v in series(events,"sspbuf")) and pins and (pins[-1][1]&3)==1), "START, slave address 0x50 and ACK LED with 24C256 model"


def sc_math(hexf):
    events, _ = run_gpsim(hexf, 200000, ["portb"])
    return bool(series(events, "portb")[-1][1] & 2), "RB1 indicates sqrt(9) = 3"


def sc_sprint(hexf):
    ev, _ = run_gpsim(hexf, 550000, ["txreg"])
    text = bytes(v for _, v in series(ev, "txreg"))
    return text == b"-00042 00AB A OK 4000000000 OK 17", repr(text)


def sc_conversions(hexf):
    ev, _ = run_gpsim(hexf, 550000, ["txreg"])
    text = bytes(v for _, v in series(ev, "txreg"))
    return text == b"00437\r\n-03276\r\nBEEF\r\n123.4567\r\n", repr(text)


def sc_soft_uart(hexf):
    # RX idles high; a falling edge on INT interrupts the pending read.
    extra = "\n".join(["stimulus asynchronous_stimulus", "initial_state 1", "start_cycle 0",
                        "{ 7000, 0, 11000, 1 }", "name button", "end", "node nint",
                        "attach nint portb0 button", "stimulus asynchronous_stimulus",
                        "initial_state 1", "start_cycle 0", "{ 70000, 1 }", "name idle",
                        "end", "node nrx", "attach nrx portd0 idle"])
    ev, _ = run_gpsim(hexf, 40000, ["portd"], extra)
    edges = changes([(c, (value >> 1) & 1) for c, value in series(ev, "portd")])
    starts = [c for c, bit in edges if c > 7000 and not bit]
    if not starts:
        return False, f"no TX start after falling INT, transitions {edges}"
    start = starts[0]
    bits = [next(bit for c, bit in reversed(edges) if c <= start + (i + 0.5) * 520.83)
            for i in range(10)]
    return bits == [0, 1, 0, 0, 0, 0, 1, 0, 0, 1], f"INT cancelled RX; sampled TX frame {bits}"


def sc_uart_text(hexf):
    mid = 'break c 30000\nrun\nU1.tx = "XENEND"'
    events, _ = run_gpsim(hexf, 140000, ["txreg"], uart_peer(), mid)
    reply = bytes(v for _, v in series(events, "txreg"))
    return reply == b"XENEND!", f"echo after partial and complete delimiter: {reply!r}"


def sc_uart(hexf):
    extra = uart_peer()
    # send "Hi!" into RC7 at 0.3 s (after the greeting), run on to 0.6 s
    mid = "break c 1500000\nrun\nU1.tx = \"Hi!\""
    ev, out = run_gpsim(hexf, 3_000_000, ["txreg", "spbrg", "txsta", "rcsta"], extra, mid)
    spbrg = [v for _, v in series(ev, "spbrg")]
    txsta = [v for _, v in series(ev, "txsta")]
    rcsta = [v for _, v in series(ev, "rcsta")]
    tx = "".join(chr(v) for _, v in series(ev, "txreg"))
    times = [c for c, _ in series(ev, "txreg")]
    gaps = [(b - a) for a, b in zip(times, times[1:20])]
    bit = 20_000_000 / 4 / 9615                          # cycles per bit at the real 9615 baud
    pace_ok = len(gaps) > 2 and min(gaps[1:]) >= 9 * bit  # UART1_Write waited for TXIF
    ok = spbrg[-1:] == [129] and txsta and (txsta[-1] & 0x24) == 0x24 and rcsta[-1:] == [0x90] \
        and tx == "EasyPIC UART ready\r\nHi!" and pace_ok
    return ok, (f"SPBRG={spbrg} (9600 @20MHz: 129) TXSTA&0x24 ok={bool(txsta) and (txsta[-1]&0x24)==0x24} "
                f"RCSTA={[hex(x) for x in rcsta]} TX={tx!r} (greeting + echo of injected 'Hi!') "
                f"min byte spacing={min(gaps[1:]) if len(gaps)>1 else 0} cyc = {min(gaps[1:])/bit if len(gaps)>1 else 0:.2f} bit times")

def sc_pwm(hexf):
    registers = ["pr2", "t2con", "ccpr1l", "ccpr2l", "ccp1con", "ccp2con"]
    events, _ = run_gpsim(hexf, 15000, registers)
    final = {reg: [v for _, v in series(events, reg)][-1:] for reg in registers}
    # 20 MHz / (4 * 4 * 250) = 5 kHz, compares 250 and 750 of 1000 ticks.
    expected = dict(zip(registers, ([249], [5], [62], [187], [0x2c], [0x2c])))
    return final == expected, f"5 kHz, RC2 25% and RC1 75%: {final}"


def sc_motor_hbridge(hexf):
    ev, _ = run_gpsim(hexf, 40_000_000, ["portd", "trisd", "ccpr1l", "ccp1con", "t2con", "pr2", "trisc"])
    pr2 = [v for _, v in series(ev, "pr2")]
    t2 = [v for _, v in series(ev, "t2con")]
    ccp = [v for _, v in series(ev, "ccp1con")]
    duty = changes(series(ev, "ccpr1l"))
    duties = [v for _, v in duty]
    rd = changes([(c, v & 3) for c, v in series(ev, "portd")])
    want = [0, 49, 99, 149, 199, 250]           # 0,20,40,60,80,100 % at PR2=249
    ramp_ok = duties[:6] == want
    # after ramp: brake keeps 250 with IN1=IN2=0, then reverse 60 % -> 149 with IN2=1
    rev_ok = 149 in duties[6:] and any(v == 2 for _, v in rd)
    fwd_ok = any(v == 1 for _, v in rd)
    ok = pr2[-1:] == [249] and t2 and (t2[-1] & 0x07) == 0x05 and ccp and (ccp[-1] & 0x0F) == 0x0C \
        and ramp_ok and rev_ok and fwd_ok
    return ok, (f"PR2={pr2} T2CON={[hex(x) for x in t2]} CCP1CON={[hex(x) for x in ccp][:3]} "
                f"CCPR1L sequence={duties[:9]} (ramp want {want}) RD1:RD0 states={[v for _, v in rd][:8]}")

def sc_motor_single(hexf):
    ev, _ = run_gpsim(hexf, 3_000_000, ["ccpr1l", "ccp1con", "t2con", "pr2", "adcon1"], analog_source(2.5))
    pr2 = [v for _, v in series(ev, "pr2")]
    t2 = [v for _, v in series(ev, "t2con")]
    ad1 = [v for _, v in series(ev, "adcon1")]
    duty = [v for _, v in changes(series(ev, "ccpr1l"))]
    # 2.5 V -> raw 511 -> (511*25)>>8 = 49 % -> duty 124 -> (124*156)>>6 = 302 -> CCPR1L 75
    ok = pr2[-1:] == [155] and t2 and (t2[-1] & 0x07) == 0x06 and ad1[:1] == [0x8E] and duty[-1:] == [75]
    return ok, (f"PR2={pr2} (2 kHz: 155) T2CON={[hex(x) for x in t2]} (prescale 16, on) "
                f"CCPR1L={duty} (pot 2.5 V -> 49 % -> 75)")

def analog_source(volts, pin="porta0"):
    """gpsim 'pullup' module used as an ideal voltage source (1 k) on an analog pin."""
    return "\n".join([f'module library "{MODULE_LIBRARY}"', "module load pullup VSRC",
                      f"VSRC.voltage = {volts}", "VSRC.resistance = 1000", "node nan",
                      f"attach nan {pin} VSRC.pin"])

def sc_adc_lcd(hexf):
    res, ok = [], True
    for volts, lo, hi in ((2.5, 510, 513), (1.0, 203, 207), (4.0, 816, 820)):
        ev, _ = run_gpsim(hexf, 4_000_000, ["portb", "adcon0", "adcon1"], analog_source(volts))
        lcd, _ = decode_lcd(ev)
        ad1 = [v for _, v in series(ev, "adcon1")]
        m1 = re.search(r"ADC0: +(\d+)", lcd.row(1)); m2 = re.search(r"mV  : +(\d+)", lcd.row(2))
        raw = int(m1.group(1)) if m1 else -1; mv = int(m2.group(1)) if m2 else -1
        ok &= ad1[:1] == [0x8E] and lo <= raw <= hi and abs(mv - volts * 1000) <= 10
        res.append(f"{volts} V -> LCD {raw} / {mv} mV")
    return ok, "ADCON1=0x8e (right-justified, Fosc/32, AN0 only); " + "; ".join(res)

def sc_button(hexf):
    # RB0 pulled low (pressed) from 1.0 s to 1.2 s, then released.
    extra = "\n".join(["stimulus asynchronous_stimulus", "initial_state 1", "start_cycle 0",
                       "{ 5000000, 0, 6000000, 1 }", "name btn", "end", "node nb", "attach nb portb0 btn"])
    ev, _ = run_gpsim(hexf, 9_000_000, ["portb", "option_reg"], extra)
    rb1 = changes([(c, (v >> 1) & 1) for c, v in series(ev, "portb")])
    toggles = [c for c, v in rb1 if v == 1]
    ok = len(toggles) == 1 and 5_000_000 + 20 * CYC_PER_MS <= toggles[0] <= 5_000_000 + 22 * CYC_PER_MS
    return ok, f"RB1 rising edges at cycles {toggles} (want exactly one, ~20 ms after the press at 5,000,000)"

def sc_adc_threshold(hexf):
    observations = []
    for voltage in (1.0, 4.0):
        events, _ = run_gpsim(hexf, 125_000, ["portb"], analog_source(voltage))
        observations.append(bool(series(events, "portb")[-1][1] & 2))
    return observations == [False, True], f"RB1 at AN0 = 1 V and 4 V: {observations}"


def sc_button_bounce(hexf):
    extra = "\n".join(["stimulus asynchronous_stimulus", "initial_state 0", "start_cycle 0",
                       "{ 10000, 1, 50000, 0, 65000, 1, 210000, 0 }", "name contact",
                       "end", "node nb", "attach nb portb0 contact"])
    events, _ = run_gpsim(hexf, 250_000, ["portb"], extra)
    edges = changes([(cycle, (v >> 1) & 1) for cycle, v in series(events, "portb")])
    rising = [cycle for cycle, state in edges if state]
    return (len(rising) == 1 and 165000 <= rising[0] < 175000 and edges[-1][1] == 0,
            f"LED rise cycles {rising}, last contact bounce at cycle 65000")


def sc_resources(hexf):
    events, _ = run_gpsim(hexf, 1_600_000, ["pr2", "ccpr1l", "sspcon", "sspbuf"])
    packets = series(events, "sspbuf")
    transfers = [c for c, value in packets if value == 0xA5]
    period_ok, _ = intervals_ok(transfers, 100 * CYC_PER_MS)
    ok = (len(transfers) >= 3 and period_ok and series(events, "pr2")[-1][1] == 249
          and series(events, "ccpr1l")[-1][1] == 125
          and series(events, "sspcon")[-1][1] == 0x20)
    return ok, f"5 kHz PWM at half duty; SPI A5 transfer cycles {transfers}"


SCENARIOS = {
    "resources": sc_resources,
    "adc": sc_adc_threshold,
    "uart": sc_uart_text,
    "conversions": sc_conversions,
    "ctype": sc_ctype,
    "string": sc_string,
    "stdlib": sc_stdlib,
    "trigonometry": sc_trigonometry,
    "time": sc_time,
    "keypad": sc_keypad,
    "sound": sc_sound,
    "soft_i2c": sc_soft_i2c,
    "soft_spi": sc_soft_spi,
    "onewire": sc_onewire,
    "manchester": sc_manchester,
    "ps2": sc_ps2,
    "rs485": sc_rs485,
    "flash": sc_flash,
    "expander": sc_expander,
    "glcd": sc_glcd,
    "t6963c": sc_t6963c,
    "s1d13700": sc_s1d13700,
    "spi_lcd": sc_spi_lcd,
    "spi_lcd8": sc_spi_lcd8,
    "spi_glcd": sc_spi_glcd,
    "spi_t6963c": sc_spi_t6963c,
    "touch_panel": sc_touch_panel,
    "canspi": sc_canspi,
    "mmc": sc_mmc,
    "memory_manager": sc_memory_manager,
    "printout": sc_printout,
    "spi_active": sc_spi_active,
    "builtins": sc_builtins,
    "i2c": sc_i2c,
    "eeprom": sc_eeprom,
    "rc522": sc_rc522,
    "r307": sc_r307,
    "hcsr04": sc_hcsr04,
    "servo": sc_servo,
    "servo_aligned": lambda hexf: sc_servo(hexf, phase_cycles=0),
    "dfplayer": sc_dfplayer,
    "at24c": sc_at24c,
    "link": sc_link,
    "link_tx": sc_link_tx,
    "math": sc_math,
    "sprint": sc_sprint,
    "soft_uart": sc_soft_uart,
    "button": sc_button_bounce,
    "blink_rb1": lambda h: sc_blink(h),
    "blink_rb1_dot": lambda h: sc_blink(h),
    "led_chase": lambda h: sc_sequence(h, "portb", [1, 2, 4, 8, 16, 32, 64, 128, 1, 2], 1000, 52_000_000),
    "led_bounce": lambda h: sc_sequence(h, "portb", [1, 2, 4, 8, 16, 32, 64, 128, 64, 32, 16, 8, 4, 2, 1, 2],
                                        1000, 82_000_000),
    "led_chase_portc": lambda h: sc_sequence(h, "portc", [1, 2, 4, 8, 16, 32, 64, 128, 1, 2], 1000, 52_000_000),
    "lcd_hello": sc_lcd_hello,
    "mikroc_style": sc_mikroc_style,
    "uart_echo": sc_uart,
    "pwm": sc_pwm,
    "motor_hbridge": sc_motor_hbridge,
    "motor_single": sc_motor_single,
    "adc_lcd": sc_adc_lcd,
    "button_led": sc_button,
}

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("builddir"); ap.add_argument("-o", "--report"); ap.add_argument("--only")
    a = ap.parse_args()
    root = pathlib.Path(a.builddir)
    results = []
    for name, fn in SCENARIOS.items():
        if a.only and name != a.only:
            continue
        hexf = root / name / f"{name}.hex"
        if not hexf.exists():
            results.append((name, None, "no HEX (build failed or not built)", None)); continue
        cw = config_word(hexf)
        try:
            ok, msg = fn(hexf)
        except Exception as e:  # report, don't hide
            ok, msg = False, f"harness error: {e!r}"
        results.append((name, ok, msg, cw))
        print(f"{'PASS' if ok else 'FAIL'}  {name:16s} cfg={cw and hex(cw)}  {msg}", flush=True)
    if a.report:
        L = ["| example | result | config word | evidence |", "|---|---|---|---|"]
        for n, ok, msg, cw in results:
            L.append(f"| {n} | {'PASS' if ok else ('NOT RUN' if ok is None else 'FAIL')} | "
                     f"{hex(cw) if cw is not None else '-'} | {msg.replace('|', '/')} |")
        pathlib.Path(a.report).write_text("\n".join(L) + "\n")
    return 0 if all(r[1] for r in results) else 1

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        MODULE_LIBRARY = module_library(directory)
        sys.exit(main())
