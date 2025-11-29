// RtcTime.c
// Ported from RtcTime.cs

#include "RtcTime.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>



static uint8_t decToHex(int val) {
    int hex = 0;
    hex |= (val / 10) << 4;
    hex |= (val % 10);
    return (uint8_t)hex;
}

struct RtcTime RtcTime_from_bytes(const uint8_t* data) {
    struct RtcTime rtc;
    rtc.yar = data[0];
    rtc.mon = data[1];
    rtc.dom = data[2];
    rtc.hur = data[3];
    rtc.min = data[4];
    rtc.sec = data[5];
    return rtc;
}

struct RtcTime RtcTime_from_tm(const struct tm* dt) {
    struct RtcTime rtc;
    rtc.yar = decToHex(dt->tm_year + 1900 - 2000);
    rtc.mon = decToHex(dt->tm_mon + 1);
    rtc.dom = decToHex(dt->tm_mday);
    rtc.hur = decToHex(dt->tm_hour);
    rtc.min = decToHex(dt->tm_min);
    rtc.sec = decToHex(dt->tm_sec);
    return rtc;
}

void RtcTime_getVals(const struct RtcTime* rtc, uint8_t* vals) {
    vals[0] = rtc->yar;
    vals[1] = rtc->mon;
    vals[2] = rtc->dom;
    vals[3] = rtc->hur;
    vals[4] = rtc->min;
    vals[5] = rtc->sec;
}

void RtcTime_print(const struct RtcTime* rtc) {
    printf("RTC date: %02X.%02X.20%02X\n", rtc->dom, rtc->mon, rtc->yar);
    printf("RTC time: %02X:%02X:%02X\n", rtc->hur, rtc->min, rtc->sec);
}
