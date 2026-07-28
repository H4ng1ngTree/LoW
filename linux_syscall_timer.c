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

#include "win32.h"

#define _TRANSERR(Err) RtlWin32ErrorToPosix(Err)

time_t sys_time(time_t* tloc) {
    unsigned long long SystemTime = 0;
    GetSystemTimeAsFileTime((LPFILETIME)&SystemTime);
    time_t t = (time_t)((SystemTime - 116444736000000000LL) / 10000000);
    if (tloc) {
        *tloc = t;
    }
    return t;
}

#endif