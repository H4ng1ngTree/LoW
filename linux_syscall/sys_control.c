#include "linux_syscall.h"
#include "../utils/error.h"

#include <stdint.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

uint64_t LoWReadFsBase(void) {
    uint64_t value;
    __asm__ volatile(
        ".byte 0xf3, 0x48, 0x0f, 0xae, 0xc0"
        : "=a"(value)
        :
        : "memory"
    );
    return value;
}

void LoWWriteFsBase(uint64_t value) {
    __asm__ volatile(
        ".byte 0xf3, 0x48, 0x0f, 0xae, 0xd0"
        :
        : "a"(value)
        : "memory"
    );
}

static uint64_t gLinuxFsBase;

void LoWSetLinuxFsBase(uint64_t value) {
    gLinuxFsBase = value;
}

uint64_t LoWGetLinuxFsBase(void) {
    return gLinuxFsBase;
}

int sys_arch_prctl(int op, void* addr) {
    switch (op) {
    case ARCH_SET_FS:
        // Just record
        LoWSetLinuxFsBase((uint64_t)addr);
        return 0;
    case ARCH_GET_FS:
        if (!addr) {
            return -RtlWin32ErrorToPosix(ERROR_INVALID_PARAMETER);
        }
        *(uint64_t*)addr = LoWGetLinuxFsBase();
        return 0;
    default:
        break;
    }
    return -RtlWin32ErrorToPosix(ERROR_INVALID_PARAMETER);
}

static int* gTidPtr;

int sys_set_tid_address(int *tidptr) {
    gTidPtr = tidptr;
    return (int)GetCurrentThreadId();
}
