#include "patcher.hpp"
#include "../utils/debug.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

namespace Patcher {

void Patcher::processOneSegment(PVOID Base, SIZE_T Size) {
    DWORD tmpProtect = 0, oldProtect = 0;
    VirtualProtect(
        Base,
        Size,
        PAGE_READWRITE,
        &tmpProtect
    );
    
    PBYTE p = (PBYTE)Base;
    for (; p < (PBYTE)Base + Size; ++p) {
        if (p[0] == 0x0F && p[1] == 0x05) {
            // syscall instruction
            PatchPoint pp{p, 2};
            this->patchPoints[(uint64_t)p] = pp;

            p[0] = 0xCC;
            p[1] = 0x90;

            DbgLog("Patch syscall on %p, 0F 05 -> CC 90\n", p);
        }
    }

    VirtualProtect(
        Base,
        Size,
        tmpProtect,
        &oldProtect
    );
}

void Patcher::doPatch() {
    if (patched) {
        return;
    }
    
    for (Elf64_Phdr& phdr: loader.programHeaderTable) {
        if (phdr.p_type == PT_LOAD && (phdr.p_flags & PF_X)) {
            PVOID Base = loader.toRuntimeAddr((void*)phdr.p_vaddr);
            processOneSegment(Base, phdr.p_memsz);
        }
    }
    
    patched = true;
}

void Patcher::recover() {
    return;
}

bool Patcher::isPatchPoint(void* address) const {
    return patchPoints.find((uint64_t)address) != patchPoints.end();
}

};