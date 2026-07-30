#include "executor/executor.hpp"
#include "syscall_hander/syscall_number.h"
#include "utils/debug.h"

#include <iostream>

int PreCallBack(PCONTEXT Context, void* args) {
    DbgLog(
        "Syscall: %d(%s), arg1 = 0x%llx, arg2 = 0x%llx, arg3 = 0x%llx, arg4 = 0x%llx, arg5 = 0x%llx, arg6 = 0x%llx\n",
        (int)Context->Rax,
        Handler::SyscallNumberToString((int)Context->Rax),
        Context->Rdi,
        Context->Rsi,
        Context->Rdx,
        Context->R10,
        Context->R8,
        Context->R9
    );
    return 0;
}

void PostCallback(PCONTEXT Context, int Nr, void* args) {
    DbgLog("Syscall: %d(%s), ret = 0x%llx\n", Nr, Handler::SyscallNumberToString(Nr), (int64_t)Context->Rax);
}

LONG DebugVEH(PEXCEPTION_POINTERS ExceptionInfo) {
    printf(
        "Exception code = %lx, Address = %p\n",
        ExceptionInfo->ExceptionRecord->ExceptionCode,
        ExceptionInfo->ExceptionRecord->ExceptionAddress
    );

    ListEntry* trace = GetStackTrace(ExceptionInfo->ContextRecord);
    PrintStackTrace(trace);
    FreeStackTrace(trace);
    return EXCEPTION_CONTINUE_SEARCH;
}

int main(int argc, char const *argv[])
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    
    std::string elfFile;
    std::vector<std::string> linuxArgv;

    PrintDbgLog = 0;

    if (argc == 1) {
        std::cout << "ELF File: ";
        std::getline(std::cin, elfFile);
        linuxArgv = {elfFile};
    } else if (argc == 2) {
        elfFile = argv[1];
        linuxArgv = {elfFile};
    } else {
        for (int i = 0; i < argc; ++i) {
            std::string arg = argv[i];

            if (arg == "-") {
                elfFile = argv[i + 1];
                for (int j = i + 1; j < argc; ++j) {
                    linuxArgv.push_back(argv[j]);
                }
                break;
            } else if (arg == "-d" || arg == "--debug") {
                PrintDbgLog = 1;
            }
        }
    }

    Executor::Executor executor{elfFile};

    Handler::SyscallHandlerCallback callback = {
        nullptr,
        &PreCallBack,
        &PostCallback
    };
    Handler::AddSyscallHandlerCallback(true, &callback);
    AddVectoredExceptionHandler(0, &DebugVEH);

    executor.argv = linuxArgv;
    executor.envp = {"PATH=C:/WINDOWS/system32"};

    executor.exec();

    return 0;
}
