#include "executor.hpp"

#include "../utils/debug.h"

static inline std::wstring Utf8ToWide(const std::string& utf8str) {
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8str.c_str(), (int)utf8str.size(), NULL, 0);
    std::wstring wstr;
    wstr.resize(len + 1);
    MultiByteToWideChar(CP_UTF8, 0, utf8str.c_str(), (int)utf8str.size(), wstr.data(), len);
    return wstr;
}

static inline std::string WideToUtf8(const std::wstring& widestr) {
    int len = WideCharToMultiByte(CP_UTF8, 0, widestr.c_str(), (int)widestr.size(), NULL, 0, NULL, NULL);
    std::string str;
    str.resize(len + 1);
    WideCharToMultiByte(CP_UTF8, 0, widestr.c_str(), (int)widestr.size(), str.data(), len, NULL, NULL);
    return str;
}

namespace Executor {

Executor::Executor(const std::string& fileName) {
    this->fileName = Utf8ToWide(fileName);

    this->loader = std::make_shared<Loader::Loader>(this->fileName);
    loader->doLoad();
    DbgLog("EntryPoint: %p\n", loader->getEntryPoint());
    
    this->patcher = std::make_shared<Patcher::Patcher>(*this->loader);
    patcher->doPatch();

    Handler::InitSyscallHandler();
    Handler::SetPatchContext(patcher.get());
}
    
void StartElfMainThread(PVOID Args) {
    Executor* e = (Executor*)Args;
    e->startThread();
}

class Stack {
public:
    SIZE_T StackSize;
    PVOID Space;
    PBYTE StackBase;
    uint64_t* Rsp;

    Stack(size_t size): StackSize(size) {
        Space = VirtualAlloc(
            nullptr,
            StackSize,
            MEM_RESERVE | MEM_COMMIT,
            PAGE_READWRITE
        );
        StackBase = (PBYTE)Space + StackSize - 256;
        Rsp = (uint64_t*)StackBase;
    }
    ~Stack() {
        VirtualFree(
            Space,
            0,
            MEM_RELEASE
        );
    }

    void push(uint64_t val) {
        --Rsp;
        *Rsp = val;
    }
    uint64_t pop() {
        uint64_t val = *Rsp;
        ++Rsp;
        return val;
    }
    uint64_t top() {
        return *Rsp;
    }
};

#include "auxv.h"

#define PUSHAUX(Key, Val) \
    do { \
        s.push((uint64_t)Val); \
        s.push((uint64_t)Key); \
    } while(0)

void Executor::buildAuxV(Stack& s, PVOID pRandom16) {
    PBYTE pPhr = (PBYTE)loader->base + loader->header.e_phoff;

    PUSHAUX(AT_NULL,   0);
    PUSHAUX(AT_PHDR,   pPhr);
    PUSHAUX(AT_PHENT,  sizeof(Elf64_Phdr));
    PUSHAUX(AT_PHNUM,  loader->header.e_phnum);
    PUSHAUX(AT_PAGESZ, 0x1000);
    PUSHAUX(AT_BASE,   0);
    PUSHAUX(AT_ENTRY,  loader->getEntryPoint());
    PUSHAUX(AT_UID,    0);
    PUSHAUX(AT_EUID,   0);
    PUSHAUX(AT_GID,    0);
    PUSHAUX(AT_EGID,   0);
    PUSHAUX(AT_SECURE, 0);
    PUSHAUX(AT_RANDOM, pRandom16);
    PUSHAUX(AT_EXECFN, argv[0].c_str());
}

void Executor::startThread() {
    Stack s{8 * 1024 * 1024};

    s.push(0xabcdabcd);
    s.push(0xdcbadcba);

    // AuxV
    buildAuxV(s, s.Rsp);

    // Envp
    s.push(0);
    if (envp.size()) {
        int l = (int)envp.size() - 1;
        for (int i = l; i >= 0; --i) {
            s.push((uint64_t)envp[i].c_str());
        }
    }
    
    // Argv
    s.push(0);
    if (argv.size()) {
        int l = (int)argv.size() - 1;
        for (int i = l; i >= 0; --i) {
            s.push((uint64_t)argv[i].c_str());
        }
    }

    // Argc
    s.push(argv.size());

    asm volatile(
        "mov %1, %%rsp\n"
        "xor %%rbp, %%rbp\n"
        "jmp *%0\n"
        :
        : "r"(loader->getEntryPoint()), "r"(s.Rsp)
        : "memory"
    );
}

DWORD Executor::exec() {
    HANDLE hThread = CreateThread(
        nullptr,
        0,
        (LPTHREAD_START_ROUTINE)&StartElfMainThread,
        this,
        0,
        nullptr
    );
    WaitForSingleObject(hThread, INFINITE);

    DWORD ExitCode = 0;
    GetExitCodeThread(hThread, &ExitCode);
    CloseHandle(hThread);

    return ExitCode;
}

};