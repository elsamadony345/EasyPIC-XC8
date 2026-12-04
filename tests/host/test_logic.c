/* Host unit tests for EasyPIC-XC8 logic that does not depend on hardware timing.
 * Build/run:  make -C tests/host   (uses gcc and the mock <xc.h>)                */
#define _XTAL_FREQ 20000000UL
#define MOTOR_USE_MOTOR2
#define SOFT_UART_TX           PORTDbits.RD7
#define SOFT_UART_TX_Direction TRISDbits.TRISD7
#define SOFT_UART_RX RD6_bit
#define SOFT_UART_RX_Direction TRISD6_bit
#ifdef EP_TEST_AT24C_ONLY
#define AT24C_KBIT 32
static unsigned char ee_mem[4096], ee_phase, ee_error, ee_busy, ee_written, ee_ack_count;
static unsigned char ee_transactions, ee_page_writes, ee_absent, ee_fail_read, ee_fail_data;
static unsigned int ee_address, ee_page;
static unsigned char ee_start(void) { ee_error = ee_phase = 0; ++ee_transactions; return 0; }
static unsigned char ee_wr(unsigned char v) {
    switch (ee_phase) {
    case 0:
        if ((v & 0xfe) != 0xa0 || ee_absent) return 1;
        if (ee_busy) { --ee_busy; return 1; }
        ee_phase = (v & 1) ? 4 : 1; return 0;
    case 1: ee_address = (unsigned int)v << 8; ee_phase = 2; return 0;
    case 2: ee_address |= v; ee_page = ee_address & ~31u; ee_phase = 3; return 0;
    case 3:
        if (ee_fail_data) return 1;
        ee_mem[ee_address] = v; ee_address = ee_page | ((ee_address + 1u) & 31u);
        ee_written = 1; return 0;
    default: return 1;
    }
}
static unsigned char ee_rd(unsigned char ack) {
    if (ee_phase != 4 || ee_fail_read) ee_error = 1;
    ee_ack_count += ack;
    return ee_mem[ee_address++];
}
static void ee_stop(void) {
    if (ee_written) { ++ee_page_writes; ee_busy = 2; ee_written = 0; }
    ee_phase = 0;
}
#define EP_AT24_START() ee_start()
#define EP_AT24_STOP() ee_stop()
#define EP_AT24_RESTART() ((void)(ee_phase = 0))
#define EP_AT24_WR(v) ee_wr(v)
#define EP_AT24_RD(a) ee_rd(a)
#define EP_AT24_ERROR() ee_error
#endif
#ifdef EP_TEST_DFPLAYER_ONLY
#define DF_QSIZE 16
#endif
#ifdef EP_TEST_SERVO_ONLY
#define SERVO_COUNT 2
#endif
#ifdef EP_TEST_HCSR04_ONLY
#define SONAR_COUNT 4
static unsigned int distances[4];
static unsigned char sampled[4];
static unsigned int sonar_sample(unsigned char s) { ++sampled[s]; return distances[s]; }
#define EP_SONAR_MEASURE(s) sonar_sample(s)
#endif
#ifdef EP_TEST_R307_ONLY
#define FP_TRIES 3
static unsigned char fp_rx[24], fp_rx_used, fp_rx_pos;
static void sensor_write(unsigned char value);
#define EP_FP_WRITE(v) sensor_write((unsigned char)(v))
#define EP_FP_READY() (fp_rx_pos < fp_rx_used)
#define EP_FP_READ() fp_rx[fp_rx_pos++]
#endif
#ifdef EP_TEST_RC522_ONLY
static unsigned char reader_byte(unsigned char value);
#define EP_SPI_CLOCK(b) do { EP_SSPBUF.value = reader_byte(b); } while (0)
#endif
#ifdef EP_TEST_TOUCH_PANEL_ONLY
static unsigned int ep_test_touch_adc(unsigned char channel);
#define EP_TP_SAMPLE ep_test_touch_adc
#endif
#ifdef EP_TEST_CANSPI_ONLY
static unsigned char can_phase;
static unsigned char can_spi_byte(unsigned char value);
#define EP_CAN_BEGIN() do { CanSpi_CS=0; can_phase=0; } while(0)
#define EP_SPI_CLOCK(b) do { EP_SSPBUF.value=can_spi_byte(b); } while(0)
#endif
#ifdef EP_TEST_MMC_ONLY
static unsigned char sd_card_byte(unsigned char value);
#define EP_SPI_CLOCK(b) do { EP_SSPBUF.value=sd_card_byte(b); } while(0)
#endif
static void ep_test_delay_us(void);
#define EP_MOCK_DELAY_US_HOOK() ep_test_delay_us()
#include <math.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#ifdef EP_TEST_FLASH_ONLY
#define EASYPIC_FLASH_FIRST_WORD 0x1ff8u
#define EASYPIC_FLASH_END_WORD 0x2000u
static void ep_test_flash_cycle(void);
#define EP_MOCK_NOP() ep_test_flash_cycle()
#endif
#if defined(EP_TEST_EXPANDER_ONLY) || defined(EP_TEST_SPI_LCD_ONLY) || defined(EP_TEST_SPI_LCD8_ONLY) || defined(EP_TEST_SPI_GLCD_ONLY) || defined(EP_TEST_SPI_T6963C_ONLY)
static unsigned char ep_test_exp_spi(unsigned char byte);
#define EP_SPI_CLOCK(byte) do { EP_SSPBUF.value = ep_test_exp_spi(byte); } while (0)
#endif
#include "EasyPIC.h"

#ifdef EP_TEST_KEYPAD_ONLY
static unsigned char closed_columns[4], release_after;
#endif
#ifdef EP_TEST_SOFT_I2C_ONLY
static unsigned char stretch_ticks, hold_data, target_ack, scl_was_high, clock_edges;
#endif
#ifdef EP_TEST_SOFT_SPI_ONLY
static unsigned char wire_byte, clk_edges;
#endif
#ifdef EP_TEST_ONEWIRE_ONLY
static unsigned char slave_present, slave_byte, slots_read, read_active, sampled;
#endif
#ifdef EP_TEST_MANCHESTER_ONLY
static unsigned char wave_mode;
static unsigned long waveform_start;
#endif
#ifdef EP_TEST_FLASH_ONLY
static uint16_t flash_page[8];
static unsigned char flash_writes;
static void ep_test_flash_cycle(void) {
    unsigned index = EP_EEADR.value & 7u;
    if (EP_EECON1.F7 && EP_EECON1.F0) {
        EP_EEDATA.value = (unsigned char)flash_page[index];
        EP_EEDATH.value = (unsigned char)(flash_page[index] >> 8);
        EP_EECON1.F0 = 0;
    }
    if (EP_EECON1.F7 && EP_EECON1.F2 && EP_EECON1.F1 && EP_EECON2 == 0xaa && !EP_INTCON.F7) {
        flash_page[index] = (uint16_t)((EP_EEDATH.value << 8) | EP_EEDATA.value);
        ++flash_writes;
        EP_EECON1.F1 = 0;
    }
}
#endif
#if defined(EP_TEST_EXPANDER_ONLY) || defined(EP_TEST_SPI_LCD_ONLY) || defined(EP_TEST_SPI_LCD8_ONLY) || defined(EP_TEST_SPI_GLCD_ONLY) || defined(EP_TEST_SPI_T6963C_ONLY)
static unsigned char exp_bytes[64], exp_count;
static unsigned char exp_regs[32], exp_index, exp_op, exp_reg, exp_bad_cs;
static unsigned char ep_test_exp_spi(unsigned char byte) {
    exp_bytes[exp_count++ & 63u] = byte;
    if (SPExpanderCS) exp_bad_cs = 1;
    if (exp_index == 0) exp_op = byte;
    else if (exp_index == 1) exp_reg = byte & 31u;
    else if (exp_op & 1u) byte = exp_regs[exp_reg];
    else exp_regs[exp_reg] = byte;
    if (++exp_index == 3) exp_index = 0;
    return byte;
}
#endif
#ifdef EP_TEST_GLCD_ONLY
static char *ks_resource(unsigned long offset, unsigned int wanted, unsigned int *actual) {
    static char image[] = {1,2};
    *actual = (offset < 2 && wanted) ? 1u : 0u;
    return *actual ? &image[offset] : 0;
}
static unsigned char ks_ram[2][8][64], ks_x[2], ks_page[2], ks_latch[2], ks_high;
#endif
#ifdef EP_TEST_T6963C_ONLY
static unsigned char tc_ram[128],tc_recent,tc_previous,tc_read;
static unsigned int tc_ptr,tc_state[4];
#endif
#ifdef EP_TEST_S1D13700_ONLY
static unsigned char s1_mem[128], s1_cmd, s1_index, s1_addr_low;
static unsigned int s1_ptr;
#endif
#ifdef EP_TEST_TOUCH_PANEL_ONLY
static unsigned int tp_test_x,tp_test_y,tp_presence,tp_wait_release;
static unsigned int ep_test_touch_adc(unsigned char ch) {
    if (DriveA) return ch == 0 ? tp_test_x : 0;
    if (DriveB) return ch == 1 ? tp_test_y : 0;
    if (tp_wait_release) { --tp_wait_release; return 1023; }
    return tp_presence;
}
#endif
#ifdef EP_TEST_CANSPI_ONLY
static unsigned char can_regs[128],can_addr,can_op,can_mask;
static unsigned char can_spi_byte(unsigned char v) {
    unsigned char index=can_phase++;
    if (!index) can_op=v;
    else if (index==1) can_addr=v;
    else if (can_op==3) return can_regs[can_addr++];
    else if (can_op==2) can_regs[can_addr++]=v;
    else if (index==2) can_mask=v;
    else {
        can_regs[can_addr]=(can_regs[can_addr]&~can_mask) | (v&can_mask);
        if (can_addr==0x0f) can_regs[0x0e]=can_regs[0x0f];
    }
    return 0;
}
#endif
#ifdef EP_TEST_MMC_ONLY
/* Byte-level SD card model; a command response begins after its CRC. */
static unsigned char sd_frame[6],sd_count,sd_reply[530],sd_card[512],sd_is_sdhc=1,sd_reject;
static unsigned int sd_head,sd_tail,sd_write_pos;
static unsigned long sd_last_addr;
static unsigned char sd_card_byte(unsigned char v) {
    if (Mmc_Chip_Select) { sd_count=0; sd_head=sd_tail=0; return 255; }
    if (sd_head<sd_tail) return sd_reply[sd_head++];
    if (sd_write_pos) {
        if (sd_write_pos==1) { if(v==0xfe) ++sd_write_pos; return 255; }
        if (sd_write_pos<=513) sd_card[sd_write_pos-2]=v;
        if (++sd_write_pos==516) { sd_write_pos=0; sd_head=0; sd_tail=3; sd_reply[0]=sd_reject?11:5; sd_reply[1]=0; sd_reply[2]=255; }
        return 255;
    }
    if (!sd_count && (v&0xc0)!=0x40) return 255;
    sd_frame[sd_count++]=v;
    if (sd_count<6) return 255;
    sd_count=0; sd_head=0;sd_tail=1;sd_reply[0]=0;
    unsigned char cmd=sd_frame[0]&63;
    unsigned long arg=((unsigned long)sd_frame[1]<<24)|((unsigned long)sd_frame[2]<<16)|((unsigned long)sd_frame[3]<<8)|sd_frame[4];
    if (cmd==0 || cmd==55) sd_reply[0]=1;
    else if (cmd==8) {
        sd_reply[0]=sd_is_sdhc?1:5;
        if (sd_is_sdhc) { sd_reply[1]=sd_reply[2]=0;sd_reply[3]=1;sd_reply[4]=0xaa;sd_tail=5; }
    } else if (cmd==58) {sd_reply[1]=sd_is_sdhc?0xc0:0x80;sd_reply[2]=0xff;sd_reply[3]=sd_reply[4]=0;sd_tail=5;}
    else if (cmd==17 || cmd==10 || cmd==9) {
        sd_last_addr=arg;sd_reply[sd_tail++]=0xfe;
        unsigned int n=cmd==17?512:16;
        for (unsigned int i=0;i<n;i++) sd_reply[sd_tail++]=sd_card[i];
        sd_reply[sd_tail++]=0xff; sd_reply[sd_tail++]=0xff;
    } else if (cmd==24) {sd_write_pos=1;sd_last_addr=arg;}
    return 255;
}
#endif
#ifdef EP_TEST_PRINTOUT_ONLY
static char printed[64]; static unsigned char print_used;
static void print_sink(char c) { if (print_used+1u<sizeof printed) printed[print_used++]=c; }
#endif
#ifdef EP_TEST_SPI_ACTIVE_ONLY
static unsigned char active_byte;
static unsigned char alternate_read(unsigned char b) {return b^0xa5;}
static void alternate_write(unsigned char b) {active_byte=b;}
#endif
static unsigned char cancel_once;
static void ep_test_delay_us(void) {
#ifdef EP_TEST_KEYPAD_ONLY
    EP_PORTD.value = 0xf0u;
    for (unsigned row = 0; row < 4; ++row) {
        if (!(EP_TRISD.value & (1u << row)))
            EP_PORTD.value &= (unsigned char)~(closed_columns[row] << 4);
    }
    if (release_after && !--release_after) memset(closed_columns, 0, sizeof closed_columns);
#endif
#ifdef EP_TEST_SOFT_I2C_ONLY
    Soft_I2C_Scl = Soft_I2C_Scl_Direction && !stretch_ticks;
    if (Soft_I2C_Scl && !scl_was_high) ++clock_edges;
    scl_was_high = Soft_I2C_Scl;
    Soft_I2C_Sda = Soft_I2C_Sda_Direction && !hold_data && !(target_ack && clock_edges == 9);
    if (stretch_ticks && !--stretch_ticks) Soft_I2C_Break();
#endif
#ifdef EP_TEST_SOFT_SPI_ONLY
    if (SoftSpi_CLK) {
        wire_byte = (unsigned char)((wire_byte << 1) | (SoftSpi_SDO != 0));
        ++clk_edges;
        SoftSpi_SDI = !SoftSpi_SDO;
    }
#endif
#ifdef EP_TEST_ONEWIRE_ONLY
    if (!EP_TRISD.F0) sampled = 0;
    else if (read_active && !sampled) {
        EP_PORTD.F0 = (slave_byte >> slots_read) & 1u;
        ++slots_read; sampled = 1;
    } else if (!read_active) EP_PORTD.F0 = !slave_present;
#endif
#ifdef EP_TEST_MANCHESTER_ONLY
    if (wave_mode == 2) { Man_Break(); wave_mode = 0; }
    if (wave_mode == 1 || wave_mode == 3) {
        unsigned long us = (mock_cycles - waveform_start) / 5u;
        if (wave_mode == 3) us %= 23000;
        if (us < 200 || us >= 20200) MANRXPIN = 1;
        else if (us < 3200) MANRXPIN = 0;
        else if (us < 4200) MANRXPIN = 1;
        else {
            unsigned half = (unsigned)(us - 4200) / 1000u;
            unsigned bit = (0xa6u >> (7u - half / 2u)) & 1u;
            MANRXPIN = (half & 1u) ? bit : !bit;
        }
    }
#endif
#ifdef EP_TEST_GLCD_ONLY
    if (GLCD_EN && !ks_high) {
        for (unsigned s=0; s<2; ++s) if (s ? GLCD_CS2 : GLCD_CS1) {
            unsigned char d=EP_PORTD.value;
            if (GLCD_RS) {
                if (GLCD_RW) {
                    EP_PORTD.value=ks_latch[s]; ks_latch[s]=ks_ram[s][ks_page[s]][ks_x[s]];
                } else ks_ram[s][ks_page[s]][ks_x[s]]=d;
                ks_x[s]=(ks_x[s]+1u)&63u;
            } else if ((d & 0xf8u)==0xb8u) ks_page[s]=d&7u;
            else if ((d & 0xc0u)==0x40u) ks_x[s]=d&63u;
        }
    }
    ks_high = GLCD_EN;
#endif
#ifdef EP_TEST_T6963C_ONLY
    if (!T6963C_ctrlrd) EP_PORTD.value=T6963C_ctrlcd ? 3u : tc_read;
    if (!T6963C_ctrlwr && T6963C_ctrlrst) {
        unsigned char d=EP_PORTD.value;
        if (!T6963C_ctrlcd) { tc_previous=tc_recent; tc_recent=d; }
        else if (d==0x24) tc_ptr=tc_previous | ((unsigned)tc_recent<<8);
        else if (d>=0x40 && d<=0x43) tc_state[d-0x40]=tc_previous | ((unsigned)tc_recent<<8);
        else if (tc_ptr<sizeof tc_ram) {
            if (d==0xc0) tc_ram[tc_ptr++]=tc_recent;
            else if (d==0xc5) tc_read=tc_ram[tc_ptr];
            else if ((d & 0xf8u)==0xf8u) tc_ram[tc_ptr]|=(unsigned char)(1u<<(d&7u));
            else if ((d & 0xf8u)==0xf0u) tc_ram[tc_ptr]&=(unsigned char)~(1u<<(d&7u));
        }
    }
#endif
#ifdef EP_TEST_S1D13700_ONLY
    if (!S1D13700_CS && S1D13700_RES) {
        if (!S1D13700_WR) {
            unsigned char b=EP_PORTD.value;
            if (S1D13700_A0) { s1_cmd=b; s1_index=0; }
            else if (s1_cmd==0x42 && s1_ptr<sizeof s1_mem) s1_mem[s1_ptr++]=b;
            else if (s1_cmd==0x46) {
                if (s1_index++) s1_ptr=s1_addr_low|((unsigned)b<<8); else s1_addr_low=b;
            }
        } else if (!S1D13700_RD && s1_cmd==0x43 && s1_ptr<sizeof s1_mem) EP_PORTD.value=s1_mem[s1_ptr++];
    }
#endif
    if (cancel_once) { Soft_UART_Break(); cancel_once = 0; }
}
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define STR(fn, val, expect, size) do { char b[size]; memset(b, 'X', sizeof b); fn(val, b); \
    CHECK(strcmp(b, expect) == 0, #fn "(%ld) = \"%s\", want \"%s\"", (long)(val), b, expect); } while (0)

#ifdef EP_TEST_RC522_ONLY
static unsigned char reader_regs[64], reader_fifo[8], reader_size, reader_position;
static unsigned char reader_address, reader_data_phase, reader_fault, reader_bad_cs;
static unsigned char reader_byte(unsigned char value) {
    if (RC522_CS) reader_bad_cs = 1;
    reader_data_phase ^= 1u;
    if (reader_data_phase) {
        reader_address = value;
        return 0;
    }
    unsigned char reg = (reader_address >> 1) & 63u;
    if (reader_address & 0x80u) {
        if (reg == 9) return reader_fifo[reader_position++];
        return reg == 10 ? reader_size : reader_regs[reg];
    }
    reader_regs[reg] = value;
    if (reg == 10 && (value & 0x80)) reader_position = reader_size = 0;
    if (reg == 9 && reader_size < sizeof reader_fifo) reader_fifo[reader_size++] = value;
    if (reg == 13 && (value & 0x80)) {
        reader_regs[4] = reader_fault == 1 ? 1 : 0x30;
        reader_regs[6] = reader_fault == 2 ? 8 : 0;
        reader_regs[12] = reader_fault == 5 ? 1 : 0;
        if (reader_fifo[0] == 0x26 && reader_size == 1 && value == 0x87) {
            reader_fifo[0] = 4; reader_fifo[1] = 0; reader_size = 2;
        } else if (reader_fifo[0] == 0x93 && reader_fifo[1] == 0x20 && reader_size == 2) {
            reader_fifo[0] = reader_fault == 4 ? 0x88 : 1;
            reader_fifo[1] = 2; reader_fifo[2] = 3; reader_fifo[3] = 4;
            reader_fifo[4] = reader_fifo[0] ^ 2 ^ 3 ^ 4 ^ (reader_fault == 3);
            reader_size = 5;
        } else reader_regs[6] = 1;
    }
    return 0;
}
#endif

#ifdef EP_TEST_R307_ONLY
static unsigned char sensor_frame[20], sensor_used, sensor_fault, sensor_bad;
static unsigned char instructions[40], instruction_count, touches;
static void sensor_write(unsigned char value) {
    unsigned int sum;
    unsigned char i, op, n = 1, data[5] = {0};
    sensor_frame[sensor_used++] = value;
    if (sensor_used < 9 || sensor_used != 9 + sensor_frame[8]) return;
    sum = 0;
    for (i = 6; i < sensor_used - 2; ++i) sum += sensor_frame[i];
    if (memcmp(sensor_frame, "\xef\x01\xff\xff\xff\xff\x01\x00", 8)
        || sensor_frame[i] != (sum >> 8) || sensor_frame[i + 1] != (sum & 255u)) sensor_bad = 1;
    op = sensor_frame[9]; instructions[instruction_count++] = op;
    sensor_used = 0;
    switch (op) {
    case 1: if (sensor_fault == 5 || (sensor_fault == 6 && ++touches == 2)) data[0] = 2; break;
    case 4: data[1] = 1; data[2] = 7; data[3] = 2; data[4] = 42; n = 5; break;
    case 0x1d: data[1] = 1; data[2] = 3; n = 3; break;
    }
    fp_rx_pos = fp_rx_used = 0;
    if (sensor_fault == 4) return;
    if (sensor_fault == 1) n = 1;
    memcpy(fp_rx, sensor_frame, 6);
    if (sensor_fault == 3) fp_rx[5] ^= 1;
    fp_rx[6] = 7; fp_rx[7] = 0; fp_rx[8] = n + 2;
    sum = 7 + n + 2;
    for (i = 0; i < n; ++i) { fp_rx[9+i] = data[i]; sum += data[i]; }
    fp_rx[9+n] = (unsigned char)(sum >> 8);
    fp_rx[10+n] = (unsigned char)(sum ^ (sensor_fault == 2));
    fp_rx_used = 11 + n - (sensor_fault == 7);
}
#endif

#ifdef EP_TEST_LINK_ONLY
static void link_bytes(const unsigned char *bytes, unsigned char count) {
    for (unsigned char i=0; i<count; ++i) {
        EP_RCREG.value = bytes[i];
        EP_PIR1.F5 = 1;
        Link_RxIsr();
        EP_PIR1.F5 = 0;
    }
}
#endif

int main(void) {
#ifdef EP_TEST_LINK_ONLY
    unsigned char type=1, arg=2;
    const unsigned char good[] = {0xaa, 0x41, 0x12, 0x06};
    const unsigned char overlap[] = {0xaa, 0xaa, 0x41, 0x12, 0x06};
    const unsigned char marker_data[] = {0xaa, 0xaa, 0xaa, 0x55, 0xaa, 0xfe, 1, 0xaa};
    Link_Init();
    CHECK(EP_PIE1.F5 && EP_INTCON.F6 && !EP_INTCON.F7 && EP_SPBRG.value == 129, "receiver and IRQ setup");
    link_bytes(good,2);
    CHECK(!Link_Poll(&type,&arg) && type==1 && arg==2, "partial frame preserves outputs");
    link_bytes(good+2,2);
    CHECK(Link_Poll(&type,&arg) && type==0x41 && arg==0x12 && !Link_Poll(&type,&arg), "finish partial frame");
    link_bytes(overlap,5);
    CHECK(Link_Poll(&type,&arg) && type==0x41 && arg==0x12, "checksum failure retains embedded start");
    link_bytes(marker_data,8);
    CHECK(Link_Poll(&type,&arg) && type==0xaa && arg==0xaa &&
          Link_Poll(&type,&arg) && type==0xfe && arg==1, "marker allowed in every field");
    link_bytes(good,3); (void)Link_Poll(&type,&arg);
    EP_RCSTA.F2=1; link_bytes(good+3,1); EP_RCSTA.F2=0;
    CHECK(!Link_Poll(&type,&arg), "framing error abandons partial frame");
    for(unsigned int i=0; i<5; ++i) link_bytes(good,4);
    CHECK(!Link_Poll(&type,&arg), "overflow discards ambiguous backlog");
    EP_RCSTA.F1=1; link_bytes(good,1); EP_RCSTA.F1=0;
    CHECK(!Link_Poll(&type,&arg) && EP_RCSTA.F4, "overrun restarts receiver");
    link_bytes(good,4);
    CHECK(Link_Poll(&type,&arg) && arg==0x12, "recovery accepts next complete message");
#elif defined(EP_TEST_AT24C_ONLY)
    unsigned char data[44], got[44];
    for (unsigned char i=0; i<sizeof data; ++i) data[i] = 17+i;
    AT24C_Init();
    CHECK(AT24C_Write(31, data, sizeof data) && ee_page_writes == 3 && !ee_busy &&
          !memcmp(ee_mem+31, data, sizeof data), "split three pages, ACK-poll including final write");
    CHECK(AT24C_Read(31, got, sizeof got) && !memcmp(got, data, sizeof data) &&
          ee_ack_count == 43 && !ee_phase, "sequential read with ACK and final NACK");
    CHECK(AT24C_Write(4095, data, 1) && !AT24C_Write(4095, data, 2), "last byte and invalid span");
    ee_transactions = 0;
    CHECK(AT24C_Read(5, 0, 0) && !AT24C_Read(5, 0, 1) && !AT24C_Write(65530u,data,20) &&
          !ee_transactions, "empty and invalid operations avoid bus access");
    ee_absent = 1;
    CHECK(!AT24C_Ready() && ee_transactions == 21 && !ee_phase, "bounded absent-device polling");
    ee_absent = 0; ee_fail_data = 1;
    CHECK(!AT24C_Write(7,data,1) && !ee_phase, "NACK during data releases the bus");
    ee_fail_read = 1; got[0] = 0x77;
    CHECK(!AT24C_Read(7,got,1) && got[0] == 0x77 && !ee_phase, "failed read preserves unread output");
#elif defined(EP_TEST_DFPLAYER_ONLY)
    unsigned char frame[10], expected[] = {0x7e,0xff,6,0x12,0,1,2,0xfe,0xe6,0xef};
    EP_PIR1.F4 = 1;
    DF_Init(31);
    CHECK(EP_SPBRG.value == 129 && !ep_df_state.count && ep_df_state.queue[3] == 6 &&
          ep_df_state.queue[6] == 30, "9600, capped volume and boot flush");
    DF_PlayMp3Folder(258); DF_PlayTrack(5);
    CHECK(ep_df_state.count == 10, "drop whole command when space is short");
    EP_PIR1.F4 = 0; DF_Task();
    CHECK(ep_df_state.count == 10, "busy UART never blocks or consumes a byte");
    EP_PIR1.F4 = 1;
    for (unsigned int i=0; i<10; ++i) { DF_Task(); frame[i] = EP_TXREG.value; }
    CHECK(!memcmp(frame, expected, 10), "folder frame, full-width number and checksum across wrap");
    DF_PlayTrack(513);
    for (unsigned int i=0; i<10; ++i) { DF_Task(); frame[i] = EP_TXREG.value; }
    CHECK(frame[3] == 3 && frame[5] == 2 && frame[6] == 1, "copy-order playback");
#elif defined(EP_TEST_SERVO_ONLY)
    EP_INTCON.F7 = 0;
    Servo_Init();
    CHECK(EP_T1CON.value == 1 && EP_PIE1.F0 && EP_INTCON.F6 && !EP_INTCON.F7 &&
          ep_servo_state.pulse[0] == 7500 && ep_servo_state.pulse[1] == 7500, "Timer1 and neutral start");
    Servo_Set_us(0, 0); Servo_Set_us(1, 65000); Servo_Set_us(2, 1111);
    CHECK(ep_servo_state.pulse[0] == 2500 && ep_servo_state.pulse[1] == 12500 && !EP_INTCON.F7,
          "clamp both endpoints and ignore invalid channel");
    EP_PIE1.F0 = 0;
    Servo_Set_us(0, 1000);
    EP_PIR1.F0 = 1; SERVO_ISR();
    CHECK(!EP_PIE1.F0 && ep_servo_state.stage == 0 && EP_PIR1.F0, "restore interrupt mask");
    EP_PIE1.F0 = 1; SERVO_ISR();
    CHECK(EP_PORTB.F0 && !EP_PORTB.F1 && SERVO_FRAME_START && !EP_PIR1.F0 &&
          EP_TMR1H.value == 0xec && EP_TMR1L.value == 0x78, "first pulse and preload");
    Servo_Set_us(0, 2200);
    EP_PIR1.F0 = 1; SERVO_ISR();
    CHECK(!EP_PORTB.F0 && !SERVO_FRAME_START && ep_servo_state.rest == 45000, "pulse snapshot survives update");
    EP_PIR1.F0 = 1; SERVO_ISR();
    CHECK(EP_PORTB.F1 && !EP_PORTB.F0, "second channel gets its own slot");
    EP_PIR1.F0 = 1; SERVO_ISR();
    CHECK(!EP_PORTB.F1 && ep_servo_state.stage == 0, "frame complete");
#elif defined(EP_TEST_HCSR04_ONLY)
    EP_OPTION_REG.value = 0xff;
    Sonar_Init();
    CHECK(EP_OPTION_REG.value == 0xc3 && EP_TRISD.value == 0xaa, "Timer0 options and four pin pairs");
    distances[0] = 300; distances[1] = SONAR_NONE; distances[2] = 800; distances[3] = 50;
    Sonar_Calibrate();
    CHECK(sampled[0] == 5 && sampled[3] == 5 && Sonar_FloorMM(0) == 300 &&
          Sonar_FloorMM(1) == SONAR_FALLBACK_MM && Sonar_FloorMM(2) == 800, "calibration and missing echo");
    distances[0] = 270; distances[2] = 785;
    for (int i = 0; i < 4; ++i) Sonar_Update();
    CHECK(!Sonar_Present(0) && sampled[0] == 6 && sampled[3] == 6, "one sensor per update");
    for (int i = 0; i < 4; ++i) Sonar_Update();
    CHECK(Sonar_Present(0) && !Sonar_Present(2), "two near readings and strict margin");
    distances[0] = SONAR_NONE;
    for (int i = 0; i < 8; ++i) Sonar_Update();
    CHECK(Sonar_Present(0), "two missing echoes retain presence");
    for (int i = 0; i < 4; ++i) Sonar_Update();
    CHECK(!Sonar_Present(0) && Sonar_ReadMM(4) == SONAR_NONE &&
          Sonar_FloorMM(4) == SONAR_NONE && !Sonar_Present(4), "third clear reading and invalid channel");
#elif defined(EP_TEST_R307_ONLY)
    unsigned int id = 0, count = 0;
    CHECK(fp_init() == FP_OK && EP_SPBRG.value == 21 && instructions[0] == 0x13, "57600 and password");
    CHECK(fp_identify(&id) == FP_OK && id == 263 && fp_score == 554, "search ID and score");
    CHECK(fp_count(&count) == FP_OK && count == 259, "full-width template count");
    sensor_fault = 1; id = 601; count = 900;
    CHECK(fp_search_lib(1, &id) == FP_BAD_REPLY && id == 601 && fp_score == 554, "short search");
    CHECK(fp_count(&count) == FP_BAD_REPLY && count == 900, "short count");
    sensor_fault = 2; CHECK(fp_gen_img() == FP_BAD_REPLY, "corrupt checksum");
    sensor_fault = 3; CHECK(fp_gen_img() == FP_BAD_REPLY, "foreign address");
    sensor_fault = 4; CHECK(fp_gen_img() == FP_TIMEOUT, "missing ACK");
    sensor_fault = 7; CHECK(fp_gen_img() == FP_TIMEOUT, "timeout partway through ACK");
    sensor_fault = 5; CHECK(fp_capture(1) == FP_NO_FINGER && fp_wait_remove() == FP_OK, "absent finger");
    sensor_fault = 6; instruction_count = touches = 0;
    CHECK(fp_enroll(321) == FP_OK && instruction_count == 7 &&
          memcmp(instructions, "\x01\x02\x01\x01\x02\x05\x06", 7) == 0 &&
          sensor_frame[11] == 1 && sensor_frame[12] == 65, "two-touch enrollment and 16-bit slot");
    CHECK(fp_delete(FP_LIB_SIZE) == FP_BAD_ID && fp_enroll(FP_LIB_SIZE) == FP_BAD_ID &&
          instruction_count == 7, "bad slot causes no transfer");
    CHECK(fp_delete(300) == FP_OK && sensor_frame[9] == 12 && sensor_frame[10] == 1 &&
          sensor_frame[11] == 44 && sensor_frame[13] == 1 && !sensor_bad, "delete one and wire checksums");
#elif defined(EP_TEST_RC522_ONLY)
    unsigned char uid[4] = {0}, atqa[2], n = 1, req = 0x26;
    reader_regs[0x37] = 0x92;
    CHECK(RFID_Init() == 0x92 && (EP_SSPCON.value & 15) == 2 && !reader_bad_cs,
          "reader version, CS and Fosc/64 clock");
    CHECK(RFID_GetCard(uid) && memcmp(uid, "\1\2\3\4", 4) == 0, "first complete UID");
    CHECK(!RFID_GetCard(uid), "held UID suppressed");
    reader_fault = 1;
    CHECK(!RFID_GetCard(uid) && !RFID_GetCard(uid) && !RFID_GetCard(uid), "three misses release UID");
    reader_fault = 0; CHECK(RFID_GetCard(uid), "UID accepted after removal");
    CHECK(RC522_Transceive(&req, 1, atqa, &n, 7) == RC522_STATUS_ERROR && n == 1,
          "reply exceeding the supplied capacity rejected");
    reader_fault = 2; CHECK(RC522_Request(atqa) == RC522_STATUS_ERROR, "collision rejected");
    reader_fault = 3; CHECK(RC522_Anticoll(uid) == RC522_STATUS_ERROR, "corrupt BCC rejected");
    reader_fault = 4; CHECK(RC522_Anticoll(uid) == RC522_STATUS_LONG_UID, "cascade tag reported");
    reader_fault = 5; CHECK(RC522_Anticoll(uid) == RC522_STATUS_ERROR, "partial last byte rejected");
#elif defined(EP_TEST_I2C_ONLY)
    /* I2C: SSPADD at compile time */
    CHECK(EP_I2C_SSPADD(100000) == 49 && EP_I2C_OK(100000), "I2C 100 kHz -> SSPADD 49");
    CHECK(EP_I2C_SSPADD(400000) == 11 && EP_I2C_OK(400000), "I2C 400 kHz -> SSPADD 11");
    CHECK(!EP_I2C_OK(5000) && !EP_I2C_OK(2000000), "I2C out of range");
    I2C1_Init(100000);
    CHECK(EP_SSPADD.value == 49 && EP_SSPCON.value == 0x28 && EP_SSPSTAT.value == 0x80, "I2C1_Init regs");
    EP_SSPCON2.value = 0x01;               /* mock: SEN never clears -> timeout, no hang */
    CHECK(I2C1_Start() == 1 && I2C1_Error() == 1, "I2C start times out instead of hanging");
    EP_SSPCON2.value = 0; EP_SSPSTAT.value = 0;
    (void)I2C1_Start();                    /* mock SEN never clears by itself, so only check it was set */
    CHECK(EP_SSPCON2.F0 == 1, "I2C1_Start sets SEN on an idle bus");
    EP_SSPBUF.value=0x33;
    CHECK(I2C1_Wr(0x55) && EP_SSPBUF.value==0x33, "timed-out I2C transaction cannot send another byte");
    I2C1_Repeated_Start(); I2C1_Stop();
    CHECK(!EP_SSPCON2.F1 && !EP_SSPCON2.F2 && I2C1_Rd(0)==255 && !EP_SSPCON2.F3,
          "busy bus prevents dependent START, STOP and receive strobes");

#elif defined(EP_TEST_KEYPAD_ONLY)
    Keypad_Init();
    CHECK(EP_TRISD.value == 0xff && !Keypad_Key_Press(), "idle rows released");
    for (unsigned index = 0; index < 16u; ++index) {
        closed_columns[index / 4] = (unsigned char)(1u << (index % 4));
        CHECK(Keypad_Key_Press() == index + 1 && EP_TRISD.value == 0xff, "key %u", index + 1);
        closed_columns[index / 4] = 0;
    }
    closed_columns[1] = 4; closed_columns[2] = 2; release_after = 13;
    CHECK(Keypad_Key_Click() == 7 && !release_after && !Keypad_Key_Press(), "multi-key click and release");
#elif defined(EP_TEST_SOFT_I2C_ONLY)
    Soft_I2C_Init(); Soft_I2C_Start();
    CHECK(!Soft_I2C_Scl_Direction && !Soft_I2C_Sda_Direction, "software I2C START");
    CHECK(Soft_I2C_Write(0xa5) == 1, "floating target NACK");
    clock_edges = 0; scl_was_high = 0; target_ack = 1;
    CHECK(Soft_I2C_Write(0x5a) == 0 && clock_edges == 9, "target ACK on ninth clock");
    target_ack = 0;
    Soft_I2C_Start();
    CHECK(Soft_I2C_Read(1) == 255 && Soft_I2C_Read(0) == 255, "software I2C data");
    Soft_I2C_Stop();
    CHECK(Soft_I2C_Scl_Direction && Soft_I2C_Sda_Direction, "both lines released after STOP");
    stretch_ticks = 3; Soft_I2C_Start();
    CHECK(ep_si_abort && !stretch_ticks && Soft_I2C_Scl_Direction && Soft_I2C_Sda_Direction,
          "ISR break releases stretched clock");
    Soft_I2C_Init(); Soft_I2C_Start();
    hold_data = 1;
    CHECK(Soft_I2C_Write(0x80) == 1 && ep_si_abort, "arbitration loss when SDA held low");
#elif defined(EP_TEST_SOFT_SPI_ONLY)
    Soft_SPI_Init();
    CHECK(!SoftSpi_CLK && !SoftSpi_CLK_Direction && !SoftSpi_SDO_Direction && SoftSpi_SDI_Direction,
          "software SPI idle and directions");
    CHECK(Soft_SPI_Read(0xa6) == 0x59 && wire_byte == 0xa6 && clk_edges == 8, "full-duplex SPI");
    Soft_SPI_Write(0x81);
    CHECK(wire_byte == 0x81 && clk_edges == 16 && !SoftSpi_CLK, "SPI write and idle");
#elif defined(EP_TEST_ONEWIRE_ONLY)
    EP_TRISD.value = 0xffu; EP_INTCON.F7 = 1;
    slave_present = 1;
    CHECK(!Ow_Reset(&EP_PORTD, 0) && EP_INTCON.F7 && EP_TRISD.F0, "1-Wire presence and GIE");
    slave_present = 0;
    CHECK(Ow_Reset(&EP_PORTD, 0) && EP_INTCON.F7, "missing 1-Wire device");
    EP_INTCON.F7 = 0;
    Ow_Write(&EP_PORTD, 0, 0x35);
    CHECK(!EP_INTCON.F7 && EP_TRISD.F0, "1-Wire write preserves disabled interrupts");
    slave_byte = 0xa6; slots_read = 0; read_active = 1;
    CHECK(Ow_Read(&EP_PORTD, 0) == 0xa6 && slots_read == 8 && !EP_INTCON.F7,
          "1-Wire read bit order and disabled GIE");
#elif defined(EP_TEST_MANCHESTER_ONLY)
    unsigned char err;
    Man_Send_Init(); Man_Send(0xa6);
    CHECK(!MANTXPIN_Direction && MANTXPIN, "Manchester transmitter idle");
    waveform_start = mock_cycles; MANRXPIN = 1; wave_mode = 1;
    CHECK(Man_Receive_Init() == 0 && Man_Receive(&err) == 0xa6 && !err, "Manchester byte");
    waveform_start = mock_cycles; MANRXPIN = 1;
    unsigned char half = Man_Synchro();
    CHECK(half >= 94 && half <= 105 && Man_Receive(&err) == 0xa6, "Manchester sync");
    waveform_start = mock_cycles; MANRXPIN = 1; wave_mode = 3;
    CHECK(!Man_Receive_Init() && Man_Receive(&err) == 0xa6 && Man_Receive(&err) == 0xa6 && !err,
          "consecutive Manchester frames ending in zero");
    wave_mode = 2; MANRXPIN = 1;
    CHECK(Man_Receive(&err) == 0 && err == 255, "Manchester ISR cancellation");
#elif defined(EP_TEST_PS2_ONLY)
    unsigned char key = 0, special = 0, down = 0;
    Ps2_Config(); PS2_Data = PS2_Clock = 1;
    CHECK(!Ps2_Key_Read(&key,&special,&down), "idle PS/2 input");
    #define EP_KEY(code) ep_ps2_decode((code), &key, &special, &down)
    CHECK(EP_KEY(0x12) && special && down && key == 21 && EP_KEY(0x1c) && key == 'A', "left Shift");
    CHECK(!EP_KEY(0xf0) && EP_KEY(0x12) && !down && EP_KEY(0x1c) && key == 'a', "break prefix");
    CHECK(EP_KEY(0x58) && EP_KEY(0x58) && EP_KEY(0x1c) && key == 'A', "Caps Lock typematic");
    CHECK(!EP_KEY(0xe0) && EP_KEY(0x75) && special && key == 32, "extended arrow");
    CHECK(EP_KEY(0x77) && EP_KEY(0x70) && key == '0' && !special, "numeric keypad");
    static const unsigned char pause[] = {0xe1,0x14,0x77,0xe1,0xf0,0x14,0xf0,0x77};
    for (unsigned i=0; i<7; ++i) CHECK(!EP_KEY(pause[i]), "Pause sequence prefix");
    CHECK(EP_KEY(pause[7]) && key==24 && special && down, "Pause");
    #undef EP_KEY
#elif defined(EP_TEST_RS485_ONLY)
    unsigned char out[7] = {0};
    RS485Slave_Init(7);
    CHECK(!RS485_rxtx_pin && !RS485_rxtx_pin_direction, "RS485 receive direction");
    EP_PIR1.F5 = 1;
    #define EP_FEED(v) do { EP_RCREG.value = (v); RS485Slave_Receive(out); } while (0)
    EP_FEED(0x96); EP_FEED(8); EP_FEED(0); EP_FEED(ep_rs_crc(ep_rs_crc(0,8),0)); EP_FEED(0xa9);
    CHECK(!out[4] && !out[5], "ignore another slave address");
    EP_FEED(0x96); EP_FEED(50); EP_FEED(1); EP_FEED(0x7d); EP_FEED(0xb6);
    EP_FEED(ep_rs_crc(ep_rs_crc(ep_rs_crc(0,50),1),0x96)); EP_FEED(0xa9);
    CHECK(out[4] == 255 && out[3] == 1 && out[0] == 0x96, "broadcast and escaped data");
    out[4] = 0;
    EP_FEED(0x96); EP_FEED(7); EP_FEED(0); EP_FEED(0); EP_FEED(0xa9);
    CHECK(out[5] == 255 && !out[4], "bad CRC");
    EP_FEED(0x96); EP_FEED(2); EP_FEED(0x96); EP_FEED(7); EP_FEED(0);
    EP_FEED(ep_rs_crc(ep_rs_crc(0,7),0)); EP_FEED(0xa9);
    CHECK(out[4] == 255 && !out[3], "resync and zero-length frame");
    #undef EP_FEED
#elif defined(EP_TEST_FLASH_ONLY)
    uint16_t words[] = {0xffff,0x1234,0x56,0x2048};
    EP_INTCON.F7 = 1;
    FLASH_Write(0x1ff8u,words);
    CHECK(flash_writes == 4 && !EP_EECON1.F2 && EP_INTCON.F7, "flash four loads and relock");
    CHECK(FLASH_Read(0x1ff8u)==0x3fff && FLASH_Read(0x1ff9u)==0x1234 &&
          FLASH_Read(0x1ffau)==0x56 && FLASH_Read(0x1ffbu)==0x2048, "14-bit flash readback");
    volatile uint16_t bad = 0x1ff9u;
    FLASH_Write(bad,words); bad = 0; FLASH_Write(bad,words);
    CHECK(flash_writes == 4, "runtime alignment and region guards");
    EP_INTCON.F7 = 0; FLASH_Write(0x1ffcu, words);
    CHECK(!EP_INTCON.F7 && flash_writes == 8, "preserve disabled interrupts");
#elif defined(EP_TEST_EXPANDER_ONLY)
    Expander_Init(3);
    CHECK(exp_regs[0x0a] == 0x28 && SPExpanderCS && SPExpanderRST, "MCP23S17 mode and reset");
    Expander_Set_DirectionPortAB(3,0xff00); Expander_Set_PullUpsPortAB(3,0x330f);
    CHECK(exp_regs[0] == 255 && exp_regs[1] == 0 && exp_regs[12] == 0x33 && exp_regs[13] == 15,
          "direction and pull-up word byte order");
    Expander_Write_PortAB(3,0xa55a); exp_regs[0x12]=0x12; exp_regs[0x13]=0x34;
    CHECK(exp_regs[20] == 0xa5 && exp_regs[21] == 0x5a && Expander_Read_PortAB(3)==0x1234,
          "paired GPIO input and OLAT output");
    CHECK((exp_op & 0xfe) == 0x46 && !exp_bad_cs, "hardware address and active chip select");
    Expander_Init_Advanced(&EP_PORTB,1,0);
    CHECK(exp_regs[10] == 0x20, "hardware addressing disabled");
#elif defined(EP_TEST_GLCD_ONLY)
    Glcd_Init(); Glcd_Fill(0x80);
    CHECK(ks_ram[0][0][0]==0x80 && ks_ram[1][7][63]==0x80, "full KS0108 fill");
    Glcd_Fill(0); Glcd_Line(61,3,66,3,1);
    CHECK(ks_ram[0][0][61]==8 && ks_ram[1][0][2]==8, "line across controller boundary");
    Glcd_Dot(63,4,1); Glcd_Dot(63,3,2);
    CHECK(ks_ram[0][0][63]==16,"read-modify-write and XOR");
    Glcd_Set_Side(64); Glcd_Set_Page(5); Glcd_Set_X(3); Glcd_Write_Data(0xc1);
    Glcd_Set_X(3); CHECK(Glcd_Read_Data()==0xc1 && Glcd_Read_Data()==0,"dummy and auto-increment");
    Glcd_Rectangle_Round_Edges_Fill(9,9,19,19,4,1);
    CHECK((ks_ram[0][1][14]&2) && !(ks_ram[0][1][9]&2), "rounded box corner and top");
    Glcd_Circle(32,32,6,2); Glcd_Circle(32,32,6,2);
    CHECK(!ks_ram[0][3][32] && !ks_ram[0][4][38],"XOR circle reversibility");
    static const unsigned char icon[2]={1,2};
    Glcd_PartialImage(126,61,2,2,2,2,icon);
    CHECK(ks_ram[1][7][62]==32 && ks_ram[1][7][63]==64,"unaligned page crop");
    Glcd_Set_Ext_Buffer(ks_resource); Glcd_Ext_PartialImage(10,40,2,2,2,2,0);
    CHECK(ks_ram[0][5][10]==1 && ks_ram[0][5][11]==2, "short external bitmap chunks");
    Glcd_Write_Text("Hi",60,2,1);
    CHECK(ks_ram[0][2][60]==127 && ks_ram[1][2][0]==127,"font across banks");
#elif defined(EP_TEST_T6963C_ONLY)
    T6963C_init(24,16,8);
    CHECK(tc_state[0]==48 && tc_state[1]==3 && tc_state[2]==0 && tc_state[3]==3, "T6963C RAM layout");
    T6963C_grFill(0); T6963C_dot(9,2,1); CHECK(tc_ram[7]==0x40, "bit set in graphic cell");
    T6963C_dot(9,2,2); CHECK(!tc_ram[7],"inverted graphic bit");
    T6963C_setTxtPanel(1); T6963C_write_text("AB",0,1,T6963C_ROM_MODE_OR);
    CHECK(tc_ram[105]==33 && tc_ram[106]==34 && tc_state[0]==48, "offscreen text and ROM encoding");
    T6963C_displayTxtPanel(1); CHECK(tc_state[0]==102,"present second text panel");
    static const unsigned char stripe[]={0x80,0x40};
    T6963C_sprite(0,0,stripe,8,2); CHECK(tc_ram[0]==0x80 && tc_ram[3]==0x40, "row-packed sprite");
    T6963C_line(0,4,15,4,1); CHECK(tc_ram[12]==255 && tc_ram[13]==255, "continuous raster line");
#elif defined(EP_TEST_S1D13700_ONLY)
    S1D13700_Init(24,16);
    CHECK(ep_s1_state.graphics_base==6 && ep_s1_state.graphics_size==48 && ep_s1_state.layers==0x14, "Epson text and graphics layout");
    S1D13700_Write_Text("AB",1,1,S1D13700_OVERLAY_XOR);
    CHECK(s1_mem[4]=='A' && s1_mem[5]=='B', "Epson text characters");
    S1D13700_GrFill(0); S1D13700_Dot(9,2,1); CHECK(s1_mem[13]==0x40, "Epson graphics read/modify/write");
    S1D13700_Dot(9,2,2); CHECK(!s1_mem[13], "Epson XOR");
    S1D13700_Display_GrLayer(0); S1D13700_Display_Cursor(2);
    CHECK(ep_s1_state.layers==6, "independent display layers and cursor");
    S1D13700_Rectangle(0,0,8,2,1); CHECK(s1_mem[6]==255 && s1_mem[7]==0x80, "Epson rectangle");
    static const unsigned char b[]={0x80,0x40};
    S1D13700_PartialImage(2,4,2,2,8,2,b);
    CHECK(s1_mem[18]==0x20 && s1_mem[21]==0x10,"Epson unaligned image");
#elif defined(EP_TEST_SPI_LCD_ONLY)
    SPI_Lcd_Config(3);
    CHECK(ep_spi_lcd_address == 3 && !exp_bad_cs, "SPI display chip select and address");
    exp_count = 0;
    SPI_Lcd_Chr(2, 3, 'A');
    CHECK(exp_count == 36 && exp_bytes[0] == 0x46 && exp_bytes[5] == 0xc8 &&
          exp_bytes[14] == 0x28 && exp_bytes[23] == 0x4c && exp_bytes[32] == 0x1c,
          "4-bit cursor address and character nibbles");
    CHECK(exp_regs[1] == 3 && exp_regs[0x15] == 0x14, "4-bit directions and idle enable");
    mock_cycles = 0;
    SPI_Lcd_Cmd(0x03);
    CHECK(mock_cycles >= 10000u, "SPI display waits for Return Home with DB0 set");
#elif defined(EP_TEST_SPI_LCD8_ONLY)
    SPI_Lcd8_Config(3);
    CHECK(ep_spi_lcd8_address == 3 && !exp_bad_cs, "SPI display chip select and address");
    exp_count = 0;
    SPI_Lcd8_Chr(2, 3, 'A');
    CHECK(exp_count == 24 && exp_bytes[0] == 0x46 && exp_bytes[5] == 0xc2 &&
          exp_bytes[17] == 'A' && exp_bytes[20] == 0x14, "8-bit cursor address, data and enable");
    CHECK(exp_regs[0] == 0xeb && exp_regs[1] == 0, "8-bit output directions");
    mock_cycles = 0;
    SPI_Lcd8_Cmd(0x03);
    CHECK(mock_cycles >= 10000u, "SPI display waits for Return Home with DB0 set");
#elif defined(EP_TEST_SPI_GLCD_ONLY)
    SPI_Glcd_Init(3);
    CHECK(exp_regs[0] == 0xc0 && exp_regs[0x14] == 0x21, "KS0108 outputs and reset");
    SPI_Glcd_Set_Side(64);
    CHECK(exp_regs[0x14] == 0x22, "KS0108 right controller chip select");
    SPI_Glcd_Set_X(5); SPI_Glcd_Set_Page(3); SPI_Glcd_Write_Data(0xa5);
    CHECK(exp_regs[0x15] == 0xa5 && exp_regs[0x14] == 0x26 && exp_regs[1] == 0,
          "KS0108 data write uses GPIOB with enable low at rest");
    exp_regs[0x13] = 0x9c;
    CHECK(SPI_Glcd_Read_Data() == 0x9c && exp_regs[1] == 255 && !exp_bad_cs,
          "KS0108 data read reverses bus direction");
#elif defined(EP_TEST_SPI_T6963C_ONLY)
    exp_regs[0x13] = 3;
    SPI_T6963C_Config(240,128,8,0,0,1,2,3);
    CHECK(ep_st_state.txt == 3840 && ep_st_state.stride == 30 && exp_regs[0] == 0xf0, "SPI T6963C layout and control directions");
    CHECK(SPI_T6963C_waitReady(), "read both status bits over SPI");
    SPI_T6963C_writeCommand(0x98);
    CHECK(exp_regs[0x15] == 0x98 && exp_regs[0x14] == 15, "command bus idle levels");
    exp_regs[0x13] = 0;
    SPI_T6963C_writeData(0x55);
    CHECK(exp_regs[0x15] == 0x98 && !SPI_T6963C_waitReady(), "busy timeout avoids writing");
#elif defined(EP_TEST_TOUCH_PANEL_ONLY)
    unsigned int x=999,y=999,l,r,b,t;
    TP_Init(101,51,0,1); TP_Set_ADC_Threshold(900);
    CHECK(!TP_Press_Detect() && TP_Get_Coordinates(&x,&y) && x==999 && y==999,"released touch preserves outputs");
    tp_test_x=100; tp_test_y=820; tp_wait_release=1; TP_Calibrate_Bottom_Left();
    tp_test_x=900; tp_test_y=180; tp_wait_release=1; TP_Calibrate_Upper_Right();
    TP_Get_Calibration_Consts(&l,&r,&b,&t);
    CHECK(l==100 && r==900 && b==820 && t==180,"capture opposite corners and wait for release");
    tp_presence=1000; tp_test_x=500; tp_test_y=500;
    CHECK(!TP_Get_Coordinates(&x,&y) && x==50 && y==25,"calibrated midpoint");
    tp_test_y=179; CHECK(TP_Get_Coordinates(&x,&y) && x==50 && y==25,"outside range preserves both coordinates");
    TP_Set_Calibration_Consts(900,100,180,820);
    tp_test_x=100; tp_test_y=180;
    CHECK(!TP_Get_Coordinates(&x,&y) && x==100 && y==50,"inverted axes and inclusive edge");
#elif defined(EP_TEST_CANSPI_ONLY)
    unsigned char payload[8]={0x11,0x22},len,flags;
    unsigned long id;
    CANSPIInitialize(1,2,3,3,1,_CANSPI_CONFIG_DEFAULT);
    CHECK(can_regs[0x2a]==1 && can_regs[0x29]==0x90 && can_regs[0x28]==0x42 && !CANSPIGetOperationMode(),"MCP2515 normal mode and bit timing");
    CHECK(CANSPIWrite(0x321,payload,2,_CANSPI_TX_STD_FRAME) && can_regs[0x31]==0x64 &&
          can_regs[0x32]==0x20 && can_regs[0x35]==2 && can_regs[0x37]==0x22,"standard frame encoding");
    CHECK(CANSPIWrite(0x1abcde1,0,4,_CANSPI_TX_XTD_FRAME & _CANSPI_TX_RTR_FRAME) &&
          (can_regs[0x42]&8) && can_regs[0x45]==0x44,"second TX buffer for extended RTR");
    memcpy(can_regs+0x71,can_regs+0x41,5); can_regs[0x70]=8; can_regs[0x2c]=2; can_regs[0x2d]=0x80;
    CHECK(CANSPIRead(&id,payload,&len,&flags) && id==0x1abcde1 && len==4 && flags==0xe8 &&
          !can_regs[0x2c] && !can_regs[0x2d],"RTR, rollover and overflow on receive");
    can_regs[0x50]=8; CHECK(!CANSPIWrite(0x1,payload,1,255) && !CANSPIRead(&id,payload,&len,&flags),"full TX and empty RX");
    CANSPISetFilter(3,0x321,_CANSPI_CONFIG_STD_MSG); CHECK(can_regs[0x10]==0x64 && can_regs[0x11]==0x20,"filter register bank");
#elif defined(EP_TEST_MMC_ONLY)
    unsigned char buf[16]; for (unsigned i=0;i<16;++i) buf[i]=(unsigned char)i;
    CHECK(!Mmc_Init() && ep_sd_state.block_address,"SDHC SPI negotiation");
    CHECK(!Mmc_Write_Start(123) && sd_last_addr==123 && Mmc_Write_End() && Mmc_Read_Start(0),"short write stays open and blocks a second operation");
    for (unsigned int i=0;i<32;++i) Mmc_Write_Chunk(buf,16);
    CHECK(Mmc_Write_Chunk(buf,1) && !Mmc_Write_End() && sd_card[511]==15,"write exactly 512 bytes and wait through busy");
    CHECK(!Mmc_Read_Start(123) && !Mmc_Read_Chunk(buf,16) && buf[15]==15 && !Mmc_Read_End(),"chunk read and early end");
    CHECK(!Mmc_Read_Cid(buf) && !Mmc_Read_Csd(buf) && buf[3]==3,"16-byte CID and CSD");
    sd_is_sdhc=0; CHECK(!Mmc_Init() && !ep_sd_state.block_address && !Mmc_Read_Start(123) && sd_last_addr==123UL*512 && !Mmc_Read_End(),"SDSC byte addressing");
    CHECK(Mmc_Read_Start(0x800000UL),"byte-address overflow rejected");
    sd_reject=1; Mmc_Write_Start(1);for (unsigned int i=0;i<32;++i) Mmc_Write_Chunk(buf,16);
    CHECK(Mmc_Write_End() && Mmc_Chip_Select,"reject data response token");
#elif defined(EP_TEST_MEMORY_MANAGER_ONLY)
    MM_Init(); unsigned char *a=Malloc(7), *b=Malloc(8), *c=Malloc(4);
    CHECK(a && b && c && a!=b && b!=c,"three independent heap blocks");
    a[6]=0xac; c[0]=5; FreeMem(b+1,7);FreeMem(b,9);
    CHECK(MM_TotalFreeMemSize()==9 && a[6]==0xac && c[0]==5,"interior pointer and wrong size leave all blocks intact");
    FreeMem(b,8);
    CHECK(MM_TotalFreeMemSize()==17 && MM_LargestFreeMemBlock()==9 && !Malloc(10),"fragmented free total and maximum");
    FreeMem(a,7);FreeMem(c,4);FreeMem(c,4);
    CHECK(MM_LargestFreeMemBlock()==31 && MM_TotalFreeMemSize()==31,"two-sided coalescing and repeat free");
    CHECK(!Malloc(0) && !Malloc(1000) && Malloc(31) && !Malloc(1),"empty, oversized and exact-fit requests");
#elif defined(EP_TEST_PRINTOUT_ONLY)
    PrintOut(print_sink,"[%04d] %u/%ld %08lu %x %X %c %s %%",-12,42u,-12345L,9UL,26u,26u,'Z',"pic");
    CHECK(!strcmp(printed,"[-012] 42/-12345 00000009 1a 1A Z pic %"),"PrintOut callback receives formatted characters");
    print_used=0; PrintOut(print_sink,"[%4s][%3c]","AB",'Z'); printed[print_used]=0;
    CHECK(!strcmp(printed,"[  AB][  Z]"),"character and string field width");
#elif defined(EP_TEST_SPI_ACTIVE_ONLY)
    SPI_Set_Active(alternate_read,alternate_write);
    SPI_Write(SPI_Read(0xa0)); CHECK(active_byte==5,"SPI active handlers");
    SPI_Set_Active(0,0); CHECK(ep_spi_route.read==SPI1_Read && ep_spi_route.write==SPI1_Write,"restore hardware routing");
#elif defined(EP_TEST_BUILTINS_ONLY)
    uint32_t value=0x12345678;
    CHECK(Lo(value)==0x78 && Hi(value)==0x56 && Higher(value)==0x34 && Highest(value)==0x12,"PIC little-endian byte order");
    Hi(value)=0xbb; Highest(value)=0xcc;
    CHECK(LoWord(value)==0xbb78 && HiWord(value)==0xcc34 && swap(0xa3)==0x3a,"writable byte views and nibble swap");
    CHECK(Clock_kHz()==20000 && Clock_MHz()==20 && Get_Fosc_kHz()==20000,"fixed oscillator frequency");
#else
    volatile unsigned char clock_source = 0;
    CHECK(EP_IS_INTEGER_CONSTANT(_SPI_MASTER_OSC_DIV16), "SPI oscillator divisor is constant");
    CHECK(!EP_IS_INTEGER_CONSTANT(clock_source++), "runtime SPI clock is classified as dynamic");
    CHECK(clock_source == 0, "resource checks do not evaluate a volatile argument");

    /* Conversions: right-justified, mikroC widths */
    STR(ByteToStr, 0, "  0", 4);      STR(ByteToStr, 7, "  7", 4);     STR(ByteToStr, 255, "255", 4);
    STR(ShortToStr, -128, "-128", 5); STR(ShortToStr, 5, "   5", 5);   STR(ShortToStr, 127, " 127", 5);
    STR(WordToStr, 0, "    0", 6);    STR(WordToStr, 65535u, "65535", 6); STR(WordToStr, 1023, " 1023", 6);
    STR(IntToStr, -32768, "-32768", 7); STR(IntToStr, 32767, " 32767", 7); STR(IntToStr, -300, "  -300", 7);
    STR(IntToStr, 0, "     0", 7);
    STR(LongToStr, -2147483647L - 1, "-2147483648", 12); STR(LongToStr, 42L, "         42", 12);
    STR(LongWordToStr, 4294967295UL, "4294967295", 11); STR(LongWordToStr, 0UL, "         0", 11);
    { char b[8] = "   12"; CHECK(strcmp(Ltrim(b), "12") == 0, "Ltrim -> '%s'", b); }
    { char b[8] = "abc";   CHECK(strcmp(Ltrim(b), "abc") == 0, "Ltrim no-op -> '%s'", b); }
    { char b[8] = "   ";   CHECK(strcmp(Ltrim(b), "") == 0, "Ltrim all spaces -> '%s'", b); }
    CHECK(Dec2Bcd(59) == 0x59, "Dec2Bcd"); CHECK(Bcd2Dec(0x42) == 42, "Bcd2Dec");

    mock_cycles = 0;
    Lcd_Chr_Cp((char)0xA5);
    CHECK(LCD_D4 && !LCD_D5 && LCD_D6 && !LCD_D7 && !LCD_EN && LCD_RS,
          "LCD data transfer latches low nibble 5");
    CHECK(mock_cycles == 270u, "LCD byte sends two 2 us pulses and waits 50 us");
    mock_cycles = 0;
    Lcd_Cmd(0x03);
    CHECK(mock_cycles >= 10000u, "Return Home with DB0 set waits two milliseconds");
    STR(WordToStrWithZeros, 437, "00437", 6);
    STR(IntToStrWithZeros, -3276, "-03276", 7);
    STR(LongToStrWithZeros, -1L, "-0000000001", 12);
    STR(LongWordToStrWithZeros, 0UL, "0000000000", 11);
    STR(ByteToHex, 0, "00", 3); STR(ShortToHex, -1, "FF", 3);
    STR(WordToHex, 0xCAFE, "CAFE", 5); STR(IntToHex, -2, "FFFE", 5);
    STR(LongWordToHex, 0x1234AFC0UL, "1234AFC0", 9); STR(LongIntToHex, -1L, "FFFFFFFF", 9);
    { char b[] = "   "; CHECK(Rtrim(b) == b && !*b, "Rtrim all spaces"); }
    CHECK(StrToWord(" -1!") == 65535 && StrToInt(" -32768xy") == -32768, "16-bit signed parsing");
    CHECK(Dec2Bcd16(9876) == 0x9876 && Bcd2Dec16(0x9876) == 9876, "four decimal digits");
    {
        char b[14]; union { uint32_t u; float f; } v;
        CHECK(FloatToStr(-374.2f, b) == 0 && !strcmp(b,"-374.2"), "fixed float: %s", b);
        CHECK(FloatToStr(123.456789f,b) == 0 && !strcmp(b,"123.4567"), "truncation: %s", b);
        CHECK(FloatToStr(0.000001234f,b) == 0 && !strcmp(b,"1.234e-6"), "small float: %s", b);
        v.u = UINT32_C(0x7f800000); CHECK(FloatToStr(v.f,b) == 1, "positive infinity");
        v.u = UINT32_C(0xff800000); CHECK(FloatToStr(v.f,b) == 2, "negative infinity");
        v.u = UINT32_C(0x7fc00001); CHECK(FloatToStr(v.f,b) == 3, "NaN");
        v.u = 1; CHECK(!FloatToStr(v.f,b) && !strcmp(b,"1.401298e-45"), "smallest subnormal: %s", b);
        v.u = UINT32_C(0x7f7fffff); CHECK(!FloatToStr(v.f,b) && !strcmp(b,"3.402823e38"), "largest finite: %s", b);
    }
    ADC_Init_Advanced(_ADC_AN0_ONLY);
    CHECK(EP_ADCON0.F0 && (EP_ADCON1.value & 0x8F) == 0x8E, "ADC enabled, right aligned, AN0");
    ADC_Init();
    CHECK((EP_ADCON1.value & 0x0F) == _ADC_AN0_ONLY, "ADC_Init retains analog pin selection");

    {
        char out[6] = "zzzzz";
        EP_PIR1.F5 = 1;
        EP_RCREG.value = 'X';
        UART1_Read_Text(out, "Y", 4);
        CHECK(strcmp(out, "XXXX") == 0 && out[5] == 0, "UART attempts count bytes");
        UART1_Read_Text(out, "XX", 255);
        CHECK(strcmp(out, "XX") == 0, "UART unlimited read returns on marker");
        EP_PIR1.F5 = 0;
        UART1_Read_Text(out, "Y", 0);
        CHECK(!out[0], "UART zero attempts leaves an empty string");
        UART_Read_Text(out, "", 255);
        CHECK(!out[0], "empty UART marker returns without consuming input");
    }

    {
        char out[64];
        int n = sprintf(out, "%06d %u %x %04X %3c %4s %%", -42, 65535u, 0xcafeu, 10u, 'Q', "Z");
        CHECK(!strcmp(out, "-00042 65535 cafe 000A   Q    Z %") && n == (int)strlen(out),
              "integer formats, padding and return count: %s", out);
        CHECK(sprintl(out, "%ld,%lu", -2147483647L - 1L, 4294967295UL) == 22 &&
              !strcmp(out, "-2147483648,4294967295"), "long limits: %s", out);
        CHECK(sprinti(out, "%cX", 0) == 2 && !out[0] && out[1] == 'X' && !out[2], "NUL character");
        CHECK(sprinti(out, "%3q%") == 4 && !strcmp(out, "%3q%"), "literal unsupported format");
    }

    {
        volatile double input = 9.0;
        CHECK(sqrt(input) == 3.0 && ceil(-input / 2) == -4.0, "math mappings");
    }

    CHECK(isalnum('1') && isalpha('z') && iscntrl(127) && isdigit('0') && isgraph('!') && isprint(' ') && !isgraph(' '),
          "character predicates");
    CHECK(islower('a') && ispunct('!') && isspace(' ') && !ispunct(' ') && isupper('Z')
          && isxdigit('f') && !isxdigit('g') && toupper('q') == 'Q' && tolower('Q') == 'q',
          "ASCII case conversion and boundaries");

    {
        char overlap[] = "abcd";
        memmove(overlap + 1, overlap, 3);
        CHECK(!strcmp(overlap, "aabc") && strcspn(overlap, "bc") == 2, "string mappings");
    }

    {
        int a = -3;
        CHECK(max(a++, -4) == -3 && a == -2 && min(a, 75) == -2, "min/max evaluate once");
        CHECK(xtoi(" \t-1Ac!") == 0xfe54u && xtoi("+FFFF") == 65535u
              && xtoi("10000") == 0 && xtoi("xyz") == 0, "16-bit signed hex prefixes");
    }

    {
        unsigned int mismatches = 0;
        for (unsigned int angle = 0; angle < 720; ++angle) {
            double radians = angle * (3.14159265358979323846 / 180.0);
            if (sinE3(angle) != lround(1000.0 * sin(radians)) ||
                cosE3(angle) != lround(1000.0 * cos(radians))) ++mismatches;
        }
        CHECK(!mismatches && sinE3(65535u) == 259 && cosE3(65535u) == 966,
              "whole-degree trigonometry, two full periods and maximum PIC input");
    }

    {
        TimeStruct t, epoch = {0, 0, 0, 1, 3, 1, 1970};
        static const int32_t values[] = {INT32_MIN, -86401, -86400, -1, 0,
                                         1, 86399, 951782400, 1234567890, INT32_MAX};
        for (unsigned i = 0; i < sizeof values / sizeof *values; ++i) {
            Time_epochToDate(values[i], &t);
            CHECK(Time_dateToEpoch(&t) == values[i], "time round trip %ld", (long)values[i]);
        }
        Time_epochToDate(1234567890, &t);
        CHECK(t.yy == 2009 && t.mo == 2 && t.md == 13 && t.wd == 4 &&
              t.hh == 23 && t.mn == 31 && t.ss == 30, "Friday calendar fields");
        CHECK(Time_dateDiff(&t, &epoch) == -1234567890 && Time_dateDiff(&epoch, &t) == 1234567890,
              "difference signs");
        Time_epochToDate(-1, &t);
        CHECK(t.yy == 1969 && t.mo == 12 && t.md == 31 && t.wd == 2 && t.ss == 59,
              "pre-epoch second");
        t.yy = 2001; t.mo = 2; t.md = 29;
        CHECK(Time_dateToEpoch(&t) == -1, "reject nonleap February 29");
        Time_epochToDate(INT32_MAX, &t); ++t.ss;
        CHECK(Time_dateToEpoch(&t) == -1, "reject second after epoch range");
        Time_epochToDate(INT32_MIN, &t); --t.ss;
        CHECK(Time_dateToEpoch(&t) == -1, "reject second before epoch range");
    }

    {
        EP_TRISB.value = 0xffu;
        EP_PORTB.value = 0xa6u;
        Sound_Init(&EP_PORTB, 1);
        CHECK(EP_TRISB.value == 0xfdu && EP_PORTB.value == 0xa4u, "sound pin and neighbor preservation");
        unsigned long start = mock_cycles;
        Sound_Play(0, 100); Sound_Play(1000, 0);
        CHECK(mock_cycles == start, "zero pitch and duration are silent");
        Sound_Play(1000, 10);
        CHECK(mock_cycles > start && EP_PORTB.value == 0xa4u, "sound pulses end low");
    }

    /* UART: SPBRG / BRGH chosen at compile time (datasheet table 10-4 values) */
    CHECK(EP_UART_SPBRG(9600) == 129 && EP_UART_HIGH(9600), "9600 -> SPBRG 129 BRGH=1");
    CHECK(EP_UART_SPBRG(19200) == 64 && EP_UART_HIGH(19200), "19200 -> 64");
    CHECK(EP_UART_SPBRG(115200) == 10 && EP_UART_OK(115200), "115200 -> 10 (1.4%% err)");
    CHECK(EP_UART_SPBRG(2400) == 129 && !EP_UART_HIGH(2400) && EP_UART_OK(2400), "2400 -> BRGH=0 SPBRG 129");
    CHECK(!EP_UART_OK(1200), "1200 below the 1221 baud minimum at 20 MHz");
    CHECK(EP_UART_OK(57600) && EP_UART_OK(38400) && EP_UART_OK(4800) && EP_UART_OK(2400), "common bauds ok");
    CHECK(!EP_UART_OK(300), "300 baud impossible at 20 MHz");

    /* PWM: PR2/prescaler for the chosen frequency */
    CHECK(EP_PWM_PRE(5000) == 4 && EP_PWM_PR2(5000, 4) == 249, "5 kHz -> pre 4, PR2 249");
    CHECK(EP_PWM_PRE(20000) == 1 && EP_PWM_PR2(20000, 1) == 249, "20 kHz -> pre 1, PR2 249");
    CHECK(EP_PWM_PRE(2000) == 16 && EP_PWM_PR2(2000, 16) == 155, "2 kHz -> pre 16, PR2 155 (got %lu)", EP_PWM_PR2(2000, 16));
    CHECK(EP_PWM_FREQ_OK(1221) && !EP_PWM_FREQ_OK(1220) && EP_PWM_FREQ_OK(2500000) && !EP_PWM_FREQ_OK(2500001), "range limits");
    ep_pwm_pr2 = 249;
    CHECK(ep_pwm_duty10(0) == 0, "duty 0");
    CHECK(ep_pwm_duty10(255) == 1000, "duty 255 = full period (1000)");
    CHECK(ep_pwm_duty10(128) == 500, "duty 128 ~ 50%% (%u)", ep_pwm_duty10(128));
    ep_pwm_pr2 = 255;
    CHECK(ep_pwm_duty10(255) == 1023, "PR2=255 caps at 1023");

    /* Motor: percent -> duty */
    CHECK(ep_motor_duty(0) == 0 && ep_motor_duty(100) == 255 && ep_motor_duty(150) == 255, "motor ends");
    CHECK(ep_motor_duty(50) == 127, "motor 50%% -> 127 (%u)", ep_motor_duty(50));
    /* Exercise the underlying CCP routines in this motor-owner translation unit. */
    ep_pwm_pr2 = 249;
    (PWM1_Set_Duty)(1);
    (PWM2_Set_Duty)(2);
    (PWM1_Stop)();
    (PWM2_Stop)();
    CHECK(EP_CCP1CON.value == 0x30 && EP_CCP2CON.value == 0x30, "stop keeps the two low duty bits");
    (PWM1_Start)();
    (PWM2_Start)();
    CHECK(EP_CCP1CON.value == 0x3c && EP_CCP2CON.value == 0x3c, "restart restores exact duty");
    /* Motor state machine with mocked pins */
    ep_pwm_pr2 = 249;
    Motor1_Forward(60);  CHECK(PORTDbits.RD0 == 1 && PORTDbits.RD1 == 0 && ep_m1_dir == 1, "fwd pins");
    mock_cycles = 0;
    Motor1_Reverse(60);  CHECK(PORTDbits.RD0 == 0 && PORTDbits.RD1 == 1 && ep_m1_dir == -1, "rev pins");
    CHECK(mock_cycles >= 20UL * 5000UL, "reverse waited %lu cycles (want >= 20 ms)", mock_cycles);
    mock_cycles = 0; Motor1_Reverse(80); CHECK(mock_cycles == 0, "same direction: no wait");
    Motor1_Brake();      CHECK(PORTDbits.RD0 == 0 && PORTDbits.RD1 == 0 && EP_CCPR1L.value == 250, "brake: IN low, EN full");
    Motor1_Set(0);       CHECK(EP_CCPR1L.value == 0 && ep_m1_dir == 0, "set 0 = stop");
    Motor2_Set(-30);     CHECK(PORTDbits.RD2 == 0 && PORTDbits.RD3 == 1, "motor2 reverse pins");

    /* Button(): active-low pin held */
    PORTB = 0xFE; CHECK(Button(&PORTB, 0, 10, 0) == 255, "button pressed");
    PORTB = 0xFF; CHECK(Button(&PORTB, 0, 10, 0) == 0, "button released");
    PORTB = 0x08; CHECK(Button(&PORTB, 3, 1, 1) == 255, "active-high button");

    mock_cycles = 0;
    CHECK(Button(&PORTB, 3, 0, 1) == 255 && mock_cycles == 0, "zero debounce samples immediately");
    CHECK(Button(&PORTB, 3, 20, 0) == 0 && mock_cycles == 0, "inactive button returns immediately");
    CHECK(Button(&PORTB, 3, 7, 1) == 255 && mock_cycles == 35000, "stable active pin waits seven ms");

    Motor1_Set(-100);
    Motor2_Set(-100);
    CHECK(ep_m1_dir == -1 && ep_m2_dir == -1, "both signed motor commands drive reverse");
    Motor_Init();
    CHECK(ep_m1_dir == 0 && ep_m2_dir == 0 && EP_CCPR1L.value == 0 && EP_CCPR2L.value == 0,
          "reinitializing both channels resets direction and compare values");

    /* EEPROM: address/data registers, unlock sequence, WREN off again, GIE restored */
    EP_EECON1.value = 0; EP_INTCON.value = 0x80; EP_EEDATA.value = 0x5A;
    CHECK(EEPROM_Read(0x21) == 0x5A && EP_EEADR.value == 0x21 && EP_EECON1.F7 == 0 && EP_EECON1.F0 == 1, "EEPROM_Read");
    EP_EECON1.value = 0;
    EEPROM_Write(0x30, 0xC3);
    CHECK(EP_EEADR.value == 0x30 && EP_EEDATA.value == 0xC3 && EP_EECON2 == 0xAA, "EEPROM_Write regs + unlock");
    CHECK(EP_EECON1.F1 == 1 && EP_EECON1.F2 == 0 && EP_INTCON.F7 == 1, "WR set, WREN cleared, GIE restored");
    EP_EECON1.value = 0;

    /* SPI: mode 0 by default, DIV16 advanced */
    SPI1_Init();
    CHECK(EP_SSPCON.value == 0x20 && EP_SSPSTAT.value == 0x40, "SPI1_Init = mode 0, Fosc/4 (%02X %02X)", EP_SSPCON.value, EP_SSPSTAT.value);
    CHECK(EP_TRISC.F3 == 0 && EP_TRISC.F5 == 0 && EP_TRISC.F4 == 1, "SPI pins");
    SPI1_Init_Advanced(_SPI_MASTER_OSC_DIV16, _SPI_DATA_SAMPLE_END, _SPI_CLK_IDLE_HIGH, _SPI_IDLE_2_ACTIVE);
    CHECK(EP_SSPCON.value == 0x31 && EP_SSPSTAT.value == 0x80, "SPI advanced (%02X %02X)", EP_SSPCON.value, EP_SSPSTAT.value);
    EP_SSPSTAT.F0 = 1;                     /* mock: transfer already complete */
    CHECK(SPI1_Read(0x37) == 0x37, "SPI1_Read returns SSPBUF");

    {
        char err;
        SOFT_UART_RX = 1;
        cancel_once = 1;
        EP_INTCON.F7 = 1;
        (void)Soft_UART_Read(&err);
        CHECK((unsigned char)err == 255u && EP_INTCON.F7, "software UART user abort while waiting");
        SOFT_UART_RX = 0;
        (void)Soft_UART_Read(&err);
        CHECK(err == 1 && EP_INTCON.F7, "next read reports framing instead of a stale abort");
    }

    /* Soft UART: frame timing and final idle level */
    CHECK(EP_SUART_CYCLES == 520 && EP_SUART_OK(9600) && !EP_SUART_OK(19200), "9600 baud = 520 cycles/bit");
    Soft_UART_Init(9600);
    CHECK(PORTDbits.RD7 == 1 && TRISDbits.TRISD7 == 0, "soft TX idle high, output");
    mock_cycles = 0; EP_INTCON.value = 0x80;
    Soft_UART_Write('U');
    CHECK(mock_cycles == 10UL * EP_SUART_BIT_DELAY, "10 bit times (%lu)", mock_cycles);
    CHECK(PORTDbits.RD7 == 1 && EP_INTCON.F7 == 1, "stop bit high, GIE restored");

#endif
    printf("%d/%d checks passed\n", checks - fails, checks);
    return fails ? 1 : 0;
}
