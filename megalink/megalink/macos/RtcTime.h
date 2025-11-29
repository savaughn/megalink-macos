// RtcTime.h
#ifndef RTCTIME_H
#define RTCTIME_H

// RtcTime struct and function prototypes
#include <stdint.h>
#include <time.h>

struct RtcTime {
	uint8_t yar;
	uint8_t mon;
	uint8_t dom;
	uint8_t hur;
	uint8_t min;
	uint8_t sec;
};

struct RtcTime RtcTime_from_bytes(const uint8_t* data);
struct RtcTime RtcTime_from_tm(const struct tm* dt);
void RtcTime_getVals(const struct RtcTime* rtc, uint8_t* vals);
void RtcTime_print(const struct RtcTime* rtc);

#endif // RTCTIME_H
