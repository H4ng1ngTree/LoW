#include "loader.hpp"
#include "../utils/debug.h"

#include <stdexcept>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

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

#define TOSTR_CASE(X) case X: return #X;

static inline const char* PhdrTypeToName(uint32_t type) {
    switch (type) {
    TOSTR_CASE(PT_NULL)
    TOSTR_CASE(PT_LOAD)
    TOSTR_CASE(PT_DYNAMIC)
    TOSTR_CASE(PT_INTERP)
    TOSTR_CASE(PT_NOTE)
    TOSTR_CASE(PT_SHLIB)
    TOSTR_CASE(PT_PHDR)
    TOSTR_CASE(PT_TLS)
    TOSTR_CASE(PT_GNU_STACK)
    TOSTR_CASE(PT_GNU_RELRO)
    TOSTR_CASE(PT_GNU_PROPERTY)
    default: break;
    }
    return "UNKNOWN";
}

static inline char* PhdrFlagsToStr(Elf64_Word flags, char* buf) {
    buf[0] = 0;
    if (flags & PF_R) strcat(buf, "R");
    if (flags & PF_W) strcat(buf, "W");
    if (flags & PF_X) strcat(buf, "X");
    return buf;
}

static inline DWORD ElfProgramFlagsToPageProtect(Elf64_Word flags) {
    switch (flags) {
        case PF_R:              return PAGE_READONLY;
        case PF_X:              return PAGE_EXECUTE_READ;
        case PF_R | PF_W:       return PAGE_READWRITE;
        case PF_R | PF_X:       return PAGE_EXECUTE_READ;
        case PF_R | PF_W | PF_X:return PAGE_EXECUTE_READWRITE;
        default:                break;
    }
    return PAGE_EXECUTE_READWRITE;
}

static inline HANDLE Dup(HANDLE h) {
    HANDLE result = NULL;
    DuplicateHandle(
        GetCurrentProcess(),
        h,
        GetCurrentProcess(),
        &result,
        0,
        FALSE,
        DUPLICATE_SAME_ACCESS
    );
    return result;
}

namespace Loader {

Loader::Loader(const std::string& fileName) {
    this->fileName = Utf8ToWide(fileName);
}

Loader::Loader(const std::wstring& fileNameW) {
    this->fileName = fileNameW;
}

Loader::Loader(HANDLE hFile) {
    this->hFile = Dup(hFile);
}

Loader::~Loader() {
    if (this->hFile) {
        CloseHandle(this->hFile);
    }
    
    if (this->fileMapBase) {
        UnmapViewOfFile(this->fileMapBase);
    }
    
    if (this->hMapping) {
        CloseHandle(this->hMapping);
    }

    if (this->base) {
        VirtualFree(this->base, 0, MEM_RELEASE);
    }
    
}

void Loader::openFile() {
    this->hFile = CreateFileW(
        this->fileName.c_str(),
        GENERIC_READ,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (this->hFile == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        std::string msg = std::string("Open file: ") + WideToUtf8(this->fileName) + "fail, LastError = " + std::to_string(err);
        throw std::runtime_error(msg);
    }
}

void Loader::mapFile() {
    this->hMapping = CreateFileMappingW(
        this->hFile,
        NULL,
        PAGE_READONLY,
        0, 0,
        NULL
    );
    if (this->hMapping == NULL) {
        DWORD err = GetLastError();
        std::string msg = std::string("Mapping file: ") + WideToUtf8(this->fileName) + "fail, LastError = " + std::to_string(err);
        throw std::runtime_error(msg);
    }

    this->fileMapBase = MapViewOfFile(
        this->hMapping,
        FILE_MAP_READ,
        0, 0,
        0
    );
    if (this->fileMapBase == nullptr) {
        DWORD err = GetLastError();
        std::string msg = std::string("Mapping file: ") + WideToUtf8(this->fileName) + "fail, LastError = " + std::to_string(err);
        throw std::runtime_error(msg);
    }

    DbgLog("Mapping file to: %p\n", this->fileMapBase);
}

void Loader::applyRelaRelocations() {
    Elf64_Phdr* dynamicPhdr = nullptr;

    for (auto& phdr : programHeaderTable) {
        if (phdr.p_type == PT_DYNAMIC) {
            dynamicPhdr = &phdr;
            break;
        }
    }

    if (!dynamicPhdr) {
        return;
    }

    Elf64_Dyn* dyn = (Elf64_Dyn*)toRuntimeAddr(dynamicPhdr->p_vaddr);
    size_t dynCount = dynamicPhdr->p_memsz / sizeof(Elf64_Dyn);

    // Get PT_DYNAMIC Table Metadata
    Elf64_Addr relaVaddr = 0;
    Elf64_Xword relaSize = 0;
    Elf64_Xword relaEnt = sizeof(Elf64_Rela);
    Elf64_Addr relrVaddr = 0;
    Elf64_Xword relrSize = 0;
    Elf64_Xword relrEnt = sizeof(Elf64_Relr);
    for (size_t i = 0; i < dynCount; i++) {
        if (dyn[i].d_tag == DT_NULL) {
            break;
        }

        switch (dyn[i].d_tag) {
        case DT_RELA:
            relaVaddr = dyn[i].d_un.d_ptr;
            break;

        case DT_RELASZ:
            relaSize = dyn[i].d_un.d_val;
            break;

        case DT_RELAENT:
            relaEnt = dyn[i].d_un.d_val;
            break;

        case DT_RELR:
            relrVaddr = dyn[i].d_un.d_ptr;
            break;

        case DT_RELRSZ:
            relrSize = dyn[i].d_un.d_val;
            break;

        case DT_RELRENT:
            relrEnt = dyn[i].d_un.d_val;
            break;
        }
    }

    // Apply RELA
    if (relaVaddr && relaSize) {
        if (relaEnt != sizeof(Elf64_Rela)) {
            throw std::runtime_error("bad DT_RELAENT");
        }

        Elf64_Rela* rela = (Elf64_Rela*)toRuntimeAddr(relaVaddr);
        size_t count = relaSize / relaEnt;

        DbgLog(
            "Apply RELA: vaddr=%p, runtime=%p, size=%llu, count=%llu\n",
            (void*)relaVaddr,
            rela,
            relaSize,
            count
        );

        // Apply Relocation one-by-one
        for (size_t i = 0; i < count; i++) {
            Elf64_Rela& r = rela[i];

            uint32_t type = ELF64_R_TYPE(r.r_info);
            uint32_t sym  = ELF64_R_SYM(r.r_info);

            if (type == R_X86_64_RELATIVE) {
                uint64_t* where = (uint64_t*)toRuntimeAddr(r.r_offset);
                uint64_t value = (uint64_t)((int64_t)delta + r.r_addend);

                DbgLog(
                    "RELA[%llu]: RELATIVE where=%p, addend=%llx, value=%p\n",
                    i,
                    where,
                    r.r_addend,
                    (void*)value
                );

                *where = value;
            } else {
                DbgLog(
                    "RELA[%llu]: unsupported type=%u sym=%u offset=%llx addend=%llx\n",
                    i,
                    type,
                    sym,
                    r.r_offset,
                    r.r_addend
                );
            }

            (void)sym;
        }
    }

    // Apply RELR
    if (relrVaddr && relrSize) {
        if (relrEnt != sizeof(Elf64_Relr)) {
            throw std::runtime_error("bad DT_RELRENT");
        }

        Elf64_Relr* relr = (Elf64_Relr*)toRuntimeAddr(relrVaddr);
        size_t count = relrSize / relrEnt;
        uint64_t* where = nullptr;

        DbgLog(
            "Apply RELR: vaddr=%p, runtime=%p, size=%llu, count=%llu\n",
            (void*)relrVaddr,
            relr,
            relrSize,
            count
        );

        // Apply RELR one-by-one, like Windows PE Reloc
        for (size_t i = 0; i < count; i++) {
            Elf64_Relr entry = relr[i];

            if ((entry & 1) == 0) {
                // lowest bit = 0, a direct pointer
                where = (uint64_t*)toRuntimeAddr(entry);
                DbgLog("RELR[%llu]: addr where=%p old=%p new=%p\n",
                       i,
                       where,
                       (void*)*where,
                       (void*)(*where + delta));
                *where += delta;
                ++where;
            } else {
                if (!where) {
                    throw std::runtime_error("bad DT_RELR bitmap before address");
                }

                // lowest bit != 0, entry >> 1 means 63 pointer slots, if (entry >> i) == 1, where + i need to patch

                Elf64_Relr bitmap = entry >> 1;
                for (size_t bit = 0; bit < 63; bit++) {
                    if (bitmap & ((Elf64_Relr)1 << bit)) {
                        uint64_t* p = where + bit;
                        DbgLog("RELR[%llu]: bitmap bit=%llu where=%p old=%p new=%p\n",
                               i,
                               bit,
                               p,
                               (void*)*p,
                               (void*)(*p + delta));
                        *p += delta;
                    }
                }

                where += 63;
            }
        }
    }
}

void Loader::doLoad() {
    if (this->hFile == NULL) {
        openFile();
    }

    if (this->hMapping == NULL) {
        mapFile();
    }

    // Get header
    RtlCopyMemory(&this->header, fileMapBase, sizeof(this->header));

    // Check magic
    unsigned char magic[4] = {'\x7f', 'E', 'L', 'F'};
    if (memcmp(header.e_ident, magic, 4)) {
        throw std::runtime_error("Not ELF File!");
    }

    // Get Program Header Table
    Elf64_Phdr* pht = (Elf64_Phdr*)((PBYTE)fileMapBase + header.e_phoff);
    DbgLog("e_phnum: %hu\n", header.e_phnum);
    for (size_t i = 0; i < header.e_phnum; i++) {
        Elf64_Phdr ph;
        RtlCopyMemory(&ph, pht, sizeof(ph));
        
        DbgLog("Phdr %llu: %s, offset = %llu, vaddr = %p, memsz = %llu\n", i, PhdrTypeToName(ph.p_type), ph.p_offset, (void*)ph.p_vaddr, ph.p_memsz);

        this->programHeaderTable.push_back(ph);
        ++pht;
    }

    // Calc base and size
    PBYTE ImageBase = (PBYTE)(INT_PTR)(-1);
    PBYTE Top = 0;
    for (Elf64_Phdr& phdr: programHeaderTable) {
        if (phdr.p_type == PT_LOAD) {
            ImageBase = std::min(ImageBase, (PBYTE)phdr.p_vaddr);
            Top = std::max(Top, (PBYTE)(phdr.p_vaddr + phdr.p_memsz));
        }
    }
    SIZE_T ImageSize = Top - ImageBase;
    DbgLog("ImageBase: %p, Size: %llu\n", ImageBase, ImageSize);

    // Alloc Memory
    this->base = VirtualAlloc(
        nullptr,
        ImageSize,
        MEM_RESERVE | MEM_COMMIT,
        PAGE_READWRITE
    );
    RtlZeroMemory(this->base, ImageSize);
    delta = (PBYTE)this->base - ImageBase;
    DbgLog("Runtime base = %p, delta = %llx\n", this->base, delta);
    
    // Copy
    for (Elf64_Phdr& phdr: programHeaderTable) {
        if (phdr.p_type == PT_LOAD) {
            PBYTE RuntimeBase = (PBYTE)(phdr.p_vaddr + delta);
            PBYTE Source = (PBYTE)((PBYTE)fileMapBase + phdr.p_offset);
            RtlCopyMemory(RuntimeBase, Source, phdr.p_filesz);

            DbgLog("Copy Segment: Runtime base = %p, Size = %llu\n", RuntimeBase, phdr.p_memsz);
        }
    }

    // Apply Relocation
    applyRelaRelocations();

    // Apply Protect
    for (Elf64_Phdr& phdr: programHeaderTable) {
        if (phdr.p_type == PT_LOAD) {
            PBYTE RuntimeBase = (PBYTE)(phdr.p_vaddr + delta);

            DWORD oldProtect = 0;
            VirtualProtect(
                RuntimeBase,
                phdr.p_memsz,
                ElfProgramFlagsToPageProtect(phdr.p_flags),
                &oldProtect
            );

            char buf[10];
            DbgLog("Protect: Runtime base = %p, Flag = %s\n", RuntimeBase, PhdrFlagsToStr(phdr.p_flags, buf));
            (void)buf;
        }
    }
    
    loaded = true;
}

void* Loader::getEntryPoint() const {
    if (!loaded) {
        return nullptr;
    }
    return (PVOID)(header.e_entry + delta);
}

uint64_t Loader::toRuntimeAddr(uint64_t vaddr) const {
    return vaddr + delta;
}

void* Loader::toRuntimeAddr(void* vaddr) const {
    return (void*)toRuntimeAddr((uint64_t)vaddr);
}

};
