#ifndef WIN32_H
#define WIN32_H

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

inline static int RtlWin32ErrorToPosix(DWORD Error) {
    return Error;
}

HANDLE RtlPosixFdToHandle(int fd);

#endif

#endif