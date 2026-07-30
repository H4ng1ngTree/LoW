#include "debug.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include <windows.h>
#include <dbghelp.h>

static HANDLE SelfHandle;

#ifdef _DEBUG
int PrintDbgLog = 1;
#else
int PrintDbgLog = 0;
#endif

int DbgLogImpl(const char* fmt, ...) {
    if (!PrintDbgLog) {
        return 0;
    }

    va_list ap;
    va_start(ap, fmt);
    int r = vprintf(fmt, ap);
    va_end(ap);
    return r;
}

FunctionInfo* FunctionInfo_New(void* addr, const char* fname, const char* mname, int offset) {
    FunctionInfo* fi = (FunctionInfo*)calloc(1, sizeof(FunctionInfo));
    ListEntry_Init(&fi->link);
    fi->funcName = strdup(fname ? fname : "(null)");
    fi->moduleName = strdup(mname ? mname : "(null)");
    fi->address = addr;
    fi->offset = offset;
    return fi;
}
void FunctionInfo_Del(FunctionInfo* pThis) {
    ListEntry_Remove(&pThis->link);
    free(pThis->funcName);
    free(pThis->moduleName);
    free(pThis);
}

ListEntry* GetStackTrace(PCONTEXT Context) {
    ListEntry* table = (ListEntry*)calloc(1, sizeof(ListEntry));
    ListEntry_Init(table);

    STACKFRAME64 frame = {0};
    DWORD machineType = IMAGE_FILE_MACHINE_AMD64;

    frame.AddrPC.Offset    = Context->Rip;
    frame.AddrPC.Mode      = AddrModeFlat;
    frame.AddrFrame.Offset = Context->Rbp;
    frame.AddrFrame.Mode   = AddrModeFlat;
    frame.AddrStack.Offset = Context->Rsp;
    frame.AddrStack.Mode   = AddrModeFlat;

    for (int i = 0; i < 2048; ++i) {
        WINBOOL ret = StackWalk64(
            machineType, 
            SelfHandle, 
            GetCurrentThread(), 
            &frame,
            Context,
            NULL, 
            SymFunctionTableAccess64, 
            SymGetModuleBase64, 
            NULL
        );

        if (!ret) {
            break;
        }

        if (frame.AddrPC.Offset == 0) {
            break;
        }

        // Get function name
        char* funcName = NULL;
        char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME] = {};
        PSYMBOL_INFO pSymbol = (PSYMBOL_INFO)buffer;

        pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        pSymbol->MaxNameLen = MAX_SYM_NAME;

        DWORD64 displacement = 0;
        if (SymFromAddr(SelfHandle, frame.AddrPC.Offset, &displacement, pSymbol)) {
            funcName = pSymbol->Name;
        }
        
        // Get module name
        char* moduleName = NULL;
        DWORD64 moduleBaseAddr = SymGetModuleBase64(SelfHandle, frame.AddrPC.Offset);

        IMAGEHLP_MODULE64 moduleInfo = {0};
        moduleInfo.SizeOfStruct = sizeof(IMAGEHLP_MODULE64);
        if (SymGetModuleInfo64(SelfHandle, moduleBaseAddr, &moduleInfo)) {
            moduleName = moduleInfo.ModuleName;
        }
        
        FunctionInfo* info = FunctionInfo_New((void*)(unsigned long long)frame.AddrPC.Offset, funcName, moduleName, (int)displacement);
        ListEntry_TailInsert(table, &info->link);
    }

    return table;
}

ListEntry* GetCurrentStackTrace() {
    CONTEXT ctx;
    RtlCaptureContext(&ctx);
    return GetStackTrace(&ctx);
}

void FreeStackTrace(ListEntry* StackTrace) {
    while (StackTrace->next != StackTrace) {
        FunctionInfo_Del((FunctionInfo*)StackTrace->next);
    }
    free(StackTrace);
}

void PrintStackTrace(ListEntry* StackTrace) {
    FunctionInfo* p = (FunctionInfo*)StackTrace->next;
    while ((ListEntry*)p != StackTrace) {
        printf("%p:%s!%s+0x%x\n", p->address, p->moduleName, p->funcName, p->offset);
        p = (FunctionInfo*)p->link.next;
    }
}

static void DbgBuildSymbolPath(char* buf, DWORD cch) {
    DWORD n = GetEnvironmentVariableA("_NT_SYMBOL_PATH", buf, cch);
    if (n > 0 && n < cch) {
        return;
    }

    n = GetEnvironmentVariableA("SYMBOL_PATH", buf, cch);
    if (n > 0 && n < cch) {
        return;
    }

    snprintf(buf, cch, "C:\\Symbols;srv*C:\\Symbols*https://msdl.microsoft.com/download/symbols");
}

void DbgInit() {
    static BOOL Inited;
    if (!Inited) {
        char symPath[2048];
        DbgBuildSymbolPath(symPath, sizeof(symPath));

        SelfHandle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, GetCurrentProcessId());
        if (!SelfHandle) {
            SelfHandle = GetCurrentProcess();
        }

        SymSetOptions(
            SYMOPT_UNDNAME |
            SYMOPT_DEFERRED_LOADS |
            SYMOPT_LOAD_LINES |
            SYMOPT_FAIL_CRITICAL_ERRORS |
            SYMOPT_AUTO_PUBLICS
        );

        if (!SymInitialize(SelfHandle, symPath, TRUE)) {
            DWORD gle = GetLastError();
            if (gle != ERROR_INVALID_PARAMETER) {
                printf("SymInitialize failed: %lu, path=%s\n", gle, symPath);
            }
        }

        SymRefreshModuleList(SelfHandle);
        Inited = TRUE;
    }
}

static void DbgTryLoadModule(const char* moduleName) {
    HMODULE mod = GetModuleHandleA(moduleName);
    char dllName[MAX_PATH];
    char imagePath[MAX_PATH];

    if (!mod) {
        snprintf(dllName, sizeof(dllName), "%s.dll", moduleName);
        mod = GetModuleHandleA(dllName);
    }
    if (!mod) {
        return;
    }
    if (!GetModuleFileNameA(mod, imagePath, sizeof(imagePath))) {
        return;
    }

    SymLoadModuleEx(
        SelfHandle,
        NULL,
        imagePath,
        moduleName,
        (DWORD64)(ULONG_PTR)mod,
        0,
        NULL,
        0
    );
}

void* DbgResolveSymbolFull(const char* symbolName) {
    char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME + 1];
    PSYMBOL_INFO sym = (PSYMBOL_INFO)buffer;

    DbgInit();
    memset(buffer, 0, sizeof(buffer));
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = MAX_SYM_NAME;

    if (SymFromName(SelfHandle, symbolName, sym)) {
        return (void*)(ULONG_PTR)sym->Address;
    }

    return NULL;
}

void* DbgResolveSymbol(const char* moduleName, const char* symbolName) {
    char fullName[512];
    void* result;

    DbgInit();
    DbgTryLoadModule(moduleName);

    snprintf(fullName, sizeof(fullName), "%s!%s", moduleName, symbolName);
    result = DbgResolveSymbolFull(fullName);
    if (result) {
        return result;
    }

    snprintf(fullName, sizeof(fullName), "%s.dll!%s", moduleName, symbolName);
    result = DbgResolveSymbolFull(fullName);
    if (result) {
        return result;
    }

    return DbgResolveSymbolFull(symbolName);
}
