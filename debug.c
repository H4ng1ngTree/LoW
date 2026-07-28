#include "debug.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>
#include <dbghelp.h>

static HANDLE SelfHandle;

FunctionInfo* FunctionInfo_New(void* addr, const char* fname, const char* mname, int offset) {
    FunctionInfo* fi = (FunctionInfo*)calloc(1, sizeof(FunctionInfo));
    ListEntry_Init(&fi->link);
    fi->funcName = strdup(fname);
    fi->moduleName = strdup(mname);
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

void DbgInit() {
    static BOOL Inited;
    if (!Inited) {
        SelfHandle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, GetCurrentProcessId());
        SymInitialize(SelfHandle, NULL, TRUE);
        Inited = TRUE;
    }
}