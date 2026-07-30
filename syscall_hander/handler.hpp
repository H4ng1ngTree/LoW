#ifndef HANDLER_HPP
#define HANDLER_HPP

#include <stdint.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

namespace Patcher {
class Patcher;
};

namespace Handler {

void InitSyscallHandler();
void SetPatchContext(Patcher::Patcher* patcher);
long VEHSyscallHandler(PEXCEPTION_POINTERS ExceptionInfo);

typedef int(*PfnPreSyscallCallback)(PCONTEXT Context, void* Args);
typedef void(*PfnPostSyscallCallback)(PCONTEXT Context, int Nr, void* Args);

struct SyscallHandlerCallback {
    void* args;
    PfnPreSyscallCallback preCallback;
    PfnPostSyscallCallback postCallback;
};

void AddSyscallHandlerCallback(bool first, SyscallHandlerCallback* callback);

const char* SyscallNumberToString(int nr);

};

#endif