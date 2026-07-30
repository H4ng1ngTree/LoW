#include "handler.hpp"
#include "syscall_wrapper.h"
#include "syscall_number.h"
#include "../linux_syscall/linux_syscall.h"
#include "../patcher/patcher.hpp"
#include "../utils/debug.h"
#include "../utils/error.h"

#define SYSCALL_TABLE(Name) SyscallTable[SYS_##Name] = &sys_##Name##_wrap;

namespace Handler {

static Patcher::Patcher* PatchContext;
static uint64_t HostFsBase;
static bool HostFsBaseCaptured;

static void CaptureHostFsBaseIfNeed() {
    if (!HostFsBaseCaptured) {
        HostFsBase = LoWReadFsBase();
        HostFsBaseCaptured = true;
        DbgLog("HostFsBase = %p\n", (void*)HostFsBase);
    }
}

void SetPatchContext(Patcher::Patcher* patcher) {
    PatchContext = patcher;
}

SYSCALL_WRAP3(read, int, char*, size_t)
SYSCALL_WRAP3(readv, int, const struct iovec*, int)
SYSCALL_WRAP3(write, int, char*, size_t)
SYSCALL_WRAP3(writev, int, const struct iovec*, int)
SYSCALL_WRAP3(open, const char*, int, int)
SYSCALL_WRAP1(close, int)
SYSCALL_WRAP3(lseek, int, off_t, int)
SYSCALL_WRAP6(mmap, void*, size_t, int, int, int, off_t)
SYSCALL_WRAP3(mprotect, void*, size_t, int)
SYSCALL_WRAP2(munmap, void*, size_t)
SYSCALL_WRAP1(brk, void*)
SYSCALL_WRAP3(ioctl, int, unsigned long, void*)
SYSCALL_WRAP2(dup2, int, int)
SYSCALL_WRAP1(exit, int)
SYSCALL_WRAP2(arch_prctl, int, void*)
SYSCALL_WRAP1(set_tid_address, int*)
SYSCALL_WRAP2(clock_gettime, int, linux_timespec*)
SYSCALL_WRAP1(exit_group, int)

typedef int64_t(*PfnSyscallWrap)(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6);
PfnSyscallWrap SyscallTable[1024];

int64_t SyscallDispatcher(int Nr, uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) {
    PfnSyscallWrap f = SyscallTable[Nr];
    if (f) {
        return f(arg1, arg2, arg3, arg4, arg5, arg6);
    } else {
        printf("Unhandle syscall, NR = %d\n", Nr);

        ListEntry* trace = GetCurrentStackTrace();
        PrintStackTrace(trace);
        FreeStackTrace(trace);
        ExitProcess(0);
    }
    
    return -RtlWin32ErrorToPosix(ERROR_NOT_SUPPORTED);
}

#define _STR(x) #x
#define SYSCALL_TOSTR(Name) case SYS_##Name: return _STR(SYS_##Name);

const char* SyscallNumberToString(int nr) {
    switch (nr) {
        SYSCALL_TOSTR(read)
        SYSCALL_TOSTR(readv)
        SYSCALL_TOSTR(write)
        SYSCALL_TOSTR(writev)
        SYSCALL_TOSTR(open)
        SYSCALL_TOSTR(close)

        SYSCALL_TOSTR(lseek)
        SYSCALL_TOSTR(mmap)
        SYSCALL_TOSTR(mprotect)
        SYSCALL_TOSTR(munmap)
        SYSCALL_TOSTR(brk)
        SYSCALL_TOSTR(ioctl)

        SYSCALL_TOSTR(dup2)

        SYSCALL_TOSTR(exit)

        SYSCALL_TOSTR(arch_prctl)
        
        SYSCALL_TOSTR(set_tid_address)
        SYSCALL_TOSTR(clock_gettime)
        SYSCALL_TOSTR(exit_group)
        default:    break;
    }

    return "Unknown";
}

struct SyscallHandlerCallbackList {
    ListEntry link;
    SyscallHandlerCallback callback;
};

ListEntry CallbackList;

void AddSyscallHandlerCallback(bool first, SyscallHandlerCallback* callback) {
    SyscallHandlerCallbackList* shcl = new SyscallHandlerCallbackList;
    ListEntry_Init(&shcl->link);
    shcl->callback = *callback;

    if (first) {
        ListEntry_HeadInsert(&CallbackList, &shcl->link);
    } else {
        ListEntry_TailInsert(&CallbackList, &shcl->link);
    }
}

void CalloutPreCallback(PCONTEXT Context) {
    SyscallHandlerCallbackList* p = (SyscallHandlerCallbackList*)CallbackList.next;
    while ((ListEntry*)p != &CallbackList) {
        PfnPreSyscallCallback f = p->callback.preCallback;
        if (f) {
            f(Context, p->callback.args);
        }

        p = (SyscallHandlerCallbackList*)p->link.next;
    }
}

void CalloutPostCallback(PCONTEXT Context, int Nr) {
    SyscallHandlerCallbackList* p = (SyscallHandlerCallbackList*)CallbackList.next;
    while ((ListEntry*)p != &CallbackList) {
        PfnPostSyscallCallback f = p->callback.postCallback;
        if (f) {
            f(Context, Nr, p->callback.args);
        }

        p = (SyscallHandlerCallbackList*)p->link.next;
    }
}

LONG VEHSyscallHandler(::PEXCEPTION_POINTERS ExceptionInfo) {
    PCONTEXT Context = ExceptionInfo->ContextRecord;
    PEXCEPTION_RECORD Exception = ExceptionInfo->ExceptionRecord;
    if (Exception->ExceptionCode == EXCEPTION_BREAKPOINT) {
        if (PatchContext->isPatchPoint(Exception->ExceptionAddress)) {
            CaptureHostFsBaseIfNeed();

            uint64_t CurrnetFs = LoWReadFsBase();
            uint64_t linuxFs = LoWGetLinuxFsBase();

            // Before first arch_prctl, CurrnetFs is host FS; later it is usually guest FS.
            if (linuxFs && CurrnetFs != HostFsBase) {
                LoWSetLinuxFsBase(CurrnetFs);
            }

            // Set Windows fs
            LoWWriteFsBase(HostFsBase);

            CalloutPreCallback(Context);

            int nr = (int)Context->Rax;
            int64_t result = SyscallDispatcher(
                nr,
                Context->Rdi,
                Context->Rsi,
                Context->Rdx,
                Context->R10,
                Context->R8,
                Context->R9
            );
            Context->Rax = result;
            Context->Rip = (DWORD64)Exception->ExceptionAddress + 2;

            CalloutPostCallback(Context, nr);

            // Set linux fs
            linuxFs = LoWGetLinuxFsBase();
            if (linuxFs) {
                DbgLog("Set Linux fs: %p\n", linuxFs);
                LoWWriteFsBase(linuxFs);
            }

            return EXCEPTION_CONTINUE_EXECUTION;
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static inline void InitSyscallTable() {
    SYSCALL_TABLE(read)
    SYSCALL_TABLE(readv)
    SYSCALL_TABLE(write)
    SYSCALL_TABLE(writev)
    SYSCALL_TABLE(open)
    SYSCALL_TABLE(close)

    SYSCALL_TABLE(lseek)
    SYSCALL_TABLE(mmap)
    SYSCALL_TABLE(mprotect)
    SYSCALL_TABLE(munmap)
    SYSCALL_TABLE(brk)
    SYSCALL_TABLE(ioctl)

    SYSCALL_TABLE(dup2)
    
    SYSCALL_TABLE(exit)

    SYSCALL_TABLE(arch_prctl)

    SYSCALL_TABLE(set_tid_address)
    SYSCALL_TABLE(clock_gettime)
    SYSCALL_TABLE(exit_group)
}

void InitSyscallHandler() {
    static bool inited;
    if (!inited) {
        DbgInit();
        ListEntry_Init(&CallbackList);
        InitSyscallTable();
        AddVectoredExceptionHandler(1, &VEHSyscallHandler);

        inited = true;
    }
}

};
