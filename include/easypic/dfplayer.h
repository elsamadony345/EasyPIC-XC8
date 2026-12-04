/* DFPlayer Mini, ten-byte UART frames. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_DFPLAYER_H
#define EASYPIC_DFPLAYER_H
#include "detail/driver_state.h"

#ifndef DF_QSIZE
#define DF_QSIZE 64
#endif
#if DF_QSIZE != 16 && DF_QSIZE != 32 && DF_QSIZE != 64
#error "EasyPIC DFPlayer: DF_QSIZE must be 16, 32 or 64"
#endif
typedef struct {
    unsigned char queue[DF_QSIZE], head, tail, count;
} ep_df_state_t;
EP_DECLARE_STATE(ep_df_state_t, ep_df_state);
static void ep_df_reserve(void) {
#if DF_QSIZE == 16
    EP_RESERVE_STATE(ep_df_state, 19);
#elif DF_QSIZE == 32
    EP_RESERVE_STATE(ep_df_state, 35);
#else
    EP_RESERVE_STATE(ep_df_state, 67);
#endif
}
#define EP_DF_RESOURCES EP_UART_RESOURCES; EP_CLAIM(uart1_protocol, ep_dfplayer)
#define EP_DF_PUBLIC(call) EP_CHECKED((ep_df_reserve(), (call)), EP_DF_RESOURCES)
static void ep_df_push(unsigned char b) {
    if (ep_df_state.count < DF_QSIZE) {
        ep_df_state.queue[ep_df_state.head] = b;
        ep_df_state.head = (ep_df_state.head + 1u) & (DF_QSIZE - 1u);
        ++ep_df_state.count;
    }
}
static void ep_df_frame(unsigned char cmd, unsigned char hi, unsigned char lo) {
    unsigned int checksum;
    if (ep_df_state.count > DF_QSIZE - 10u) return;
    checksum = (unsigned int)(0u - (0xffu + 6u + cmd + hi + lo));
    ep_df_push(0x7e); ep_df_push(0xff); ep_df_push(6); ep_df_push(cmd); ep_df_push(0);
    ep_df_push(hi); ep_df_push(lo); ep_df_push((unsigned char)(checksum >> 8));
    ep_df_push((unsigned char)checksum); ep_df_push(0xef);
}
static void ep_df_task(void) {
    if (ep_df_state.count && EP_PIR1.F4) {
        EP_TXREG.value = ep_df_state.queue[ep_df_state.tail];
        ep_df_state.tail = (ep_df_state.tail + 1u) & (DF_QSIZE - 1u);
        --ep_df_state.count;
    }
}
static void ep_df_flush(void) {
    while (ep_df_state.count) ep_df_task();
}
static void ep_df_volume(unsigned char volume) {
    ep_df_frame(6, 0, volume > 30u ? 30u : volume);
}
static void ep_df_play(unsigned char cmd, unsigned int number) {
    ep_df_frame(cmd, (unsigned char)(number >> 8), (unsigned char)number);
}
static void ep_df_init(unsigned char volume) {
    ep_df_state.head = ep_df_state.tail = ep_df_state.count = 0;
    ep_uart1_init((unsigned char)EP_UART_SPBRG(9600), EP_UART_HIGH(9600));
#ifdef DF_SIMULATION
    Delay_ms(50);
#else
    Delay_ms(1000);
#endif
    ep_df_volume(volume);
    ep_df_flush();
#ifdef DF_SIMULATION
    Delay_ms(10);
#else
    Delay_ms(100);
#endif
}
/* XC8 internal depth 3. */
#define DF_Init(volume) EP_CHECKED((ep_df_reserve(), ep_df_init(volume)), EP_DF_RESOURCES; EP_STATIC_CHECK(EP_UART_OK(9600), baud_rate_error_over_2_percent))
/* XC8 internal depth 0. */
#define DF_Push(b) EP_DF_PUBLIC(ep_df_push(b))
/* XC8 internal depth 1. */
#define DF_Frame(cmd, hi, lo) EP_DF_PUBLIC(ep_df_frame(cmd, hi, lo))
/* XC8 internal depth 0. */
#define DF_Task() EP_DF_PUBLIC(ep_df_task())
/* XC8 internal depth 1. */
#define DF_Flush() EP_DF_PUBLIC(ep_df_flush())
/* XC8 internal depth 2. */
#define DF_SetVolume(v) EP_DF_PUBLIC(ep_df_volume(v))
/* XC8 internal depth 2. Global index in card copy order. */
#define DF_PlayTrack(n) EP_DF_PUBLIC(ep_df_play(0x03, n))
/* XC8 internal depth 2. Numbered MP3 file, for example /MP3/0001.mp3. */
#define DF_PlayMp3Folder(n) EP_DF_PUBLIC(ep_df_play(0x12, n))
#endif
