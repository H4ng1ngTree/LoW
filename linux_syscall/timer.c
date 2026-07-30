#include "linux_syscall.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <winternl.h>

#include "../utils/win32.h"
#include "../utils/error.h"

#define _TRANSERR(Err) RtlWin32ErrorToPosix(Err)

static void RtlFileTimeToLinuxTimespec(FILETIME ft, linux_timespec* ts) {
    ULARGE_INTEGER u;
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;

    // Windows FILETIME: 1601-01-01 起的 100ns
    // Unix time:       1970-01-01 起的秒
    uint64_t t100ns = u.QuadPart - 116444736000000000ULL;

    ts->tv_sec  = (int64_t)(t100ns / 10000000ULL);
    ts->tv_nsec = (int64_t)((t100ns % 10000000ULL) * 100ULL);
}


time_t sys_time(time_t* tloc) {
    unsigned long long SystemTime = 0;
    GetSystemTimeAsFileTime((LPFILETIME)&SystemTime);
    time_t t = (time_t)((SystemTime - 116444736000000000LL) / 10000000);
    if (tloc) {
        *tloc = t;
    }
    return t;
}

int sys_clock_gettime(int clockid, linux_timespec* tp) {
    if (!tp) {
        return -EFAULT;
    }

    switch (clockid) {
    case CLOCK_REALTIME: {
        FILETIME ft;
        GetSystemTimePreciseAsFileTime(&ft);
        RtlFileTimeToLinuxTimespec(ft, tp);
        return 0;
    }

    case CLOCK_REALTIME_COARSE: {
        FILETIME ft;
        GetSystemTimeAsFileTime(&ft);
        RtlFileTimeToLinuxTimespec(ft, tp);
        return 0;
    }

    case CLOCK_MONOTONIC:
    case CLOCK_MONOTONIC_RAW: {
        LARGE_INTEGER now, freq;
        __int128 ns;

        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&now);

        ns = (__int128)now.QuadPart * 1000000000 / freq.QuadPart;
        tp->tv_sec = (int64_t)(ns / 1000000000);
        tp->tv_nsec = (int64_t)(ns % 1000000000);
        return 0;
    }

    case CLOCK_MONOTONIC_COARSE:
    case CLOCK_BOOTTIME: {
        uint64_t ms = GetTickCount64();

        tp->tv_sec = (int64_t)(ms / 1000);
        tp->tv_nsec = (int64_t)((ms % 1000) * 1000000);
        return 0;
    }

    default:
        break;
    }

    return -EINVAL;
}

#endif