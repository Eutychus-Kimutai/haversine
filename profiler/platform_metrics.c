#pragma once
#include <mach/mach_time.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/time.h>

typedef uint64_t u64;

// static u64 GetOSTimerFreq() { return 1000000; }

// static u64 ReadOSTimer(void) {
//     struct timeval Value;
//     gettimeofday(&Value, 0);
//     u64 Result = GetOSTimerFreq() * (u64)Value.tv_sec + (u64)Value.tv_usec;
//     return Result;
// }

static u64 ReadCPUTimer(void) {
    u64 r;
    __asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(r));
    return r;
}
