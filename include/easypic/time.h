/* Gregorian dates and signed 32-bit Unix time. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_TIME_H
#define EASYPIC_TIME_H

#include <stdint.h>

typedef struct {
    uint8_t ss, mn, hh, md, wd, mo;
    uint16_t yy;
} TimeStruct;

/* 2000 is the only century in the signed 32-bit epoch range. */
static uint8_t ep_month_days(uint16_t year, uint8_t month) {
    if (month == 2u) return (year & 3u) ? 28u : 29u;
    return (month == 4u || month == 6u || month == 9u || month == 11u) ? 30u : 31u;
}

/* XC8 internal call depth: 1. Invalid or out-of-range input returns -1. */
static int32_t Time_dateToEpoch(const TimeStruct *date) {
    int16_t days;
    uint8_t month;
    uint32_t seconds;
    if (date->yy < 1901u || date->yy > 2038u || !date->mo || date->mo > 12u ||
        !date->md || date->md > ep_month_days(date->yy, date->mo) ||
        date->hh > 23u || date->mn > 59u || date->ss > 59u) return -1;
    days = (int16_t)(((int16_t)date->yy - 1970) * 365 +
                     (int16_t)((date->yy - 1901u) / 4u) - 17);
    for (month = 1u; month < date->mo; ++month) days += ep_month_days(date->yy, month);
    days += (int16_t)(date->md - 1u);
    seconds = (uint32_t)date->hh * 3600UL + (uint16_t)date->mn * 60u + date->ss;
    /* divmod(INT32_MIN,86400) and divmod(INT32_MAX,86400). */
    if (days < -24856 || (days == -24856 && seconds < 74752UL) ||
        days > 24855 || (days == 24855 && seconds > 11647UL)) return -1;
    return (int32_t)((uint32_t)(int32_t)days * UINT32_C(86400) + seconds);
}

/* XC8 internal call depth: 1. UTC, with Monday numbered zero. */
static void Time_epochToDate(int32_t epoch, TimeStruct *date) {
    int16_t days = (int16_t)(epoch / INT32_C(86400));
    int32_t seconds = epoch % INT32_C(86400);
    if (seconds < 0) {
        seconds += INT32_C(86400);
        --days;
    }
    date->hh = (uint8_t)(seconds / 3600);
    uint16_t within_hour = (uint16_t)(seconds % 3600);
    date->mn = (uint8_t)(within_hour / 60u);
    date->ss = (uint8_t)(within_hour % 60u);
    int16_t weekday = (int16_t)((days + 3) % 7);
    date->wd = (uint8_t)(weekday < 0 ? weekday + 7 : weekday);

    uint16_t remaining = (uint16_t)((int32_t)days + 25202L); /* since 1901-01-01 */
    uint16_t year = 1901u;
    uint16_t year_days;
    while (remaining >= (year_days = (year & 3u) ? 365u : 366u)) {
        remaining -= year_days;
        ++year;
    }
    uint8_t month = 1u, month_days;
    while (remaining >= (month_days = ep_month_days(year, month))) {
        remaining -= month_days;
        ++month;
    }
    date->yy = year;
    date->mo = month;
    date->md = (uint8_t)(remaining + 1u);
}

/* XC8 internal call depth: 2. The interval must fit in signed 32 bits. */
static int32_t Time_dateDiff(const TimeStruct *first, const TimeStruct *second) {
    uint32_t start = (uint32_t)Time_dateToEpoch(first);
    return (int32_t)((uint32_t)Time_dateToEpoch(second) - start);
}
#endif
