/* Four-wire resistive panel with a MikroE-style two-drive transistor board.
 * SPDX-License-Identifier: MIT */
#ifndef EASYPIC_TOUCH_PANEL_H
#define EASYPIC_TOUCH_PANEL_H
#include "detail/driver_state.h"
#if defined(DriveA) || defined(DriveB) || defined(DriveA_Direction) || defined(DriveB_Direction)
#if !defined(DriveA) || !defined(DriveB) || !defined(DriveA_Direction) || !defined(DriveB_Direction)
#error "EasyPIC touch panel: define DriveA, DriveB and both directions"
#endif
#else
#define DriveA EP_PORTC.F0
#define DriveB EP_PORTC.F1
#define DriveA_Direction EP_TRISC.F0
#define DriveB_Direction EP_TRISC.F1
#endif
#ifndef EP_TP_SAMPLE
#define EP_TP_SAMPLE ADC_Get_Sample
#endif
#define EP_TP_PINS EP_PIN_CLAIM(DriveA,ep_tp_drive_a); EP_PIN_CLAIM(DriveB,ep_tp_drive_b)
typedef struct {
    unsigned int width, height, threshold, left, right, bottom, top;
    unsigned char x_channel, y_channel;
} ep_tp_state_t;
EP_DECLARE_STATE(ep_tp_state_t, ep_tp_state);
static void ep_tp_reserve(void) { EP_RESERVE_STATE(ep_tp_state,16); }
#define EP_TP_CALL(expr, ...) EP_CHECKED((ep_tp_reserve(),(expr)), __VA_ARGS__)

static void ep_tp_input(unsigned char ch) {
    if (ch < 5u) EP_TRISA.value |= (unsigned char)(1u << (ch == 4u ? 5u : ch));
    else {
        EP_TRISE.F4 = 0;
        EP_TRISE.value |= (unsigned char)(1u << (ch - 5u));
    }
}
/* Init has internal depth 1. VDD/VSS references, right-justified 10-bit ADC. */
static void ep_tp_init(unsigned int w,unsigned int h,unsigned char x,unsigned char y) {
    ep_tp_state.width = ep_tp_state.height = 0;
    if (!w || !h || x >= 8u || y >= 8u || x == y) return;
    ep_tp_state.width = w; ep_tp_state.height = h;
    ep_tp_state.x_channel = x; ep_tp_state.y_channel = y;
    ep_tp_state.left = ep_tp_state.bottom = 0;
    ep_tp_state.right = ep_tp_state.top = 1023;
    ep_tp_state.threshold = 975;
    DriveA = 0; DriveB = 0; DriveA_Direction = 0; DriveB_Direction = 0;
    ep_tp_input(x); ep_tp_input(y); ADC_Init_Advanced(0);
}
/* Both drives low source TOP while LEFT has a passive pulldown. With the
 * sheet untouched LEFT decays through the board's 47k/100nF network. */
static unsigned char ep_tp_pressed(void) {
    if (!ep_tp_state.width) return 0;
    DriveA = 0; DriveB = 0; Delay_ms(15);
    return EP_TP_SAMPLE(ep_tp_state.y_channel) > ep_tp_state.threshold;
}
static unsigned int ep_tp_axis(unsigned char y) {
    unsigned int sample;
    if (y) {
        DriveA = 0; DriveB = 1; Delay_ms(1);
        sample = EP_TP_SAMPLE(ep_tp_state.y_channel);
    } else {
        DriveB = 0; DriveA = 1; Delay_ms(1);
        sample = EP_TP_SAMPLE(ep_tp_state.x_channel);
    }
    DriveA = 0; DriveB = 0;
    return sample;
}
static unsigned char ep_tp_scale(unsigned int raw,unsigned int start,unsigned int end,
                                unsigned int extent,unsigned int *pixel) {
    if (start == end) return 0;
    unsigned int span, distance;
    if (start < end) {
        if (raw < start || raw > end) return 0;
        span = end - start; distance = raw - start;
    } else {
        if (raw > start || raw < end) return 0;
        span = start - end; distance = start - raw;
    }
    *pixel = (unsigned int)((unsigned long)distance * (extent - 1u) / span);
    return 1;
}
/* Coordinates and both calibration calls reach at most two internal calls. */
static unsigned char ep_tp_coordinates(unsigned int *x,unsigned int *y) {
    unsigned int px,py;
    if (!x || !y || !ep_tp_pressed()) return 1;
    if (!ep_tp_scale(ep_tp_axis(0),ep_tp_state.left,ep_tp_state.right,ep_tp_state.width,&px) ||
        !ep_tp_scale(ep_tp_axis(1),ep_tp_state.top,ep_tp_state.bottom,ep_tp_state.height,&py)) return 1;
    *x = px; *y = py;
    return 0;
}
static void ep_tp_calibrate(unsigned char upper) {
    if (!ep_tp_state.width) return;
    while (!ep_tp_pressed()) { }
    unsigned int x = ep_tp_axis(0), y = ep_tp_axis(1);
    if (upper) { ep_tp_state.right = x; ep_tp_state.top = y; }
    else { ep_tp_state.left = x; ep_tp_state.bottom = y; }
    while (ep_tp_pressed()) { }
}
static void ep_tp_get(unsigned int *l,unsigned int *r,unsigned int *b,unsigned int *t) {
    if (l && r && b && t) {
        *l=ep_tp_state.left; *r=ep_tp_state.right; *b=ep_tp_state.bottom; *t=ep_tp_state.top;
    }
}
static void ep_tp_set(unsigned int l,unsigned int r,unsigned int b,unsigned int t) {
    if (l <= 1023u && r <= 1023u && b <= 1023u && t <= 1023u && l != r && b != t) {
        ep_tp_state.left=l; ep_tp_state.right=r; ep_tp_state.bottom=b; ep_tp_state.top=t;
    }
}
#define EP_TP_CHANNEL(pin,num,ch,owner) EP_CLAIM_IF(pin,owner, \
    __builtin_choose_expr(EP_IS_INTEGER_CONSTANT(ch),(ch)==(num),0))
#define EP_TP_ANALOG(ch,owner) EP_TP_CHANNEL(pin_RA0,0,ch,owner); EP_TP_CHANNEL(pin_RA1,1,ch,owner); \
    EP_TP_CHANNEL(pin_RA2,2,ch,owner); EP_TP_CHANNEL(pin_RA3,3,ch,owner); EP_TP_CHANNEL(pin_RA5,4,ch,owner); \
    EP_TP_CHANNEL(pin_RE0,5,ch,owner); EP_TP_CHANNEL(pin_RE1,6,ch,owner); EP_TP_CHANNEL(pin_RE2,7,ch,owner)
#define TP_Init(w,h,x,y) EP_TP_CALL(ep_tp_init(w,h,x,y),EP_TP_PINS; \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(w) && EP_IS_INTEGER_CONSTANT(h), \
       (w)>0 && (h)>0,1),touch_dimensions_must_be_positive); \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(x) && EP_IS_INTEGER_CONSTANT(y), \
       (unsigned)(x)<8 && (unsigned)(y)<8 && (x)!=(y),1),touch_select_two_different_adc_channels); \
    EP_TP_ANALOG(x,ep_tp_x); EP_TP_ANALOG(y,ep_tp_y))
/* Press_Detect reaches one call. Threshold and calibration accessors have depth zero. */
#define TP_Set_ADC_Threshold(v) EP_TP_CALL((void)(ep_tp_state.threshold=(v)), \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(v),(unsigned)(v)<=1023u,1),touch_threshold_must_fit_the_10_bit_adc))
#define TP_Press_Detect() EP_TP_CALL(ep_tp_pressed(),EP_TP_PINS)
#define TP_Get_Coordinates(x,y) EP_TP_CALL(ep_tp_coordinates(x,y),EP_TP_PINS)
#define TP_Calibrate_Bottom_Left() EP_TP_CALL(ep_tp_calibrate(0),EP_TP_PINS)
#define TP_Calibrate_Upper_Right() EP_TP_CALL(ep_tp_calibrate(1),EP_TP_PINS)
#define TP_Get_Calibration_Consts(l,r,b,t) EP_TP_CALL(ep_tp_get(l,r,b,t), (void)0)
#define TP_Set_Calibration_Consts(l,r,b,t) EP_TP_CALL(ep_tp_set(l,r,b,t), (void)0)
#endif
