#ifndef LOADER_HPP
#define LOADER_HPP

#include "elf_defs.h"

#include <string>
#include <vector>
#include <stdint.h>

namespace Loader
{

typedef void* HANDLE;
 
class Loader
{
private:
    void openFile();
    void mapFile();
    void applyRelaRelocations();

public:
    std::wstring fileName;
    HANDLE hFile = NULL;
    HANDLE hMapping = NULL;

    Elf64_Ehdr header;
    std::vector<Elf64_Phdr> programHeaderTable;

    bool loaded = false;
    void* fileMapBase = nullptr;
    void* base = nullptr;
    long long delta = 0;

    Loader(const std::string& fileName);
    Loader(const std::wstring& fileNameW);
    Loader(HANDLE hFile);
    ~Loader();

    void doLoad();

    void* getEntryPoint() const;
    uint64_t toRuntimeAddr(uint64_t vaddr) const;
    void* toRuntimeAddr(void* vaddr) const;
};

} // namespace Loader


#endif