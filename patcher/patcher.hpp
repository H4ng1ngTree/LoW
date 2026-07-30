#ifndef PATCHER_HPP
#define PATCHER_HPP

#include "../loader/loader.hpp"

#include <unordered_map>
#include <cstring>
#include <stdint.h>

namespace Patcher {

struct PatchPoint {
    uint64_t address = 0;
    uint64_t length = 0;
    unsigned char origin[8];

    PatchPoint() {
        std::memset(origin, 0, sizeof(origin));
    }
    
    PatchPoint(void* origin, size_t length) {
        this->address = (uint64_t)origin;
        this->length = length;

        std::memset(this->origin, 0, sizeof(this->origin));
        std::memcpy(this->origin, origin, length);
    }
};

class Patcher {
private:
    void processOneSegment(void* Base, size_t Size);
public:
    Loader::Loader& loader;
    std::unordered_map<uint64_t, PatchPoint> patchPoints;
    bool patched = false;

    Patcher(Loader::Loader& loader): loader(loader) {}
    ~Patcher() {
        recover();
    }

    void recover();
    void doPatch();
    bool isPatchPoint(void* address) const;
};

};

#endif