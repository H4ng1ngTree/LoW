#ifndef EXECUTOR_HPP
#define EXECUTOR_HPP

#include <vector>
#include <string>
#include <memory>

#include "../loader/loader.hpp"
#include "../patcher/patcher.hpp"
#include "../syscall_hander/handler.hpp"

namespace Executor {

struct Stack;

class Executor {
private:
    void buildAuxV(Stack& s, PVOID pRandom16);
public:
    std::wstring fileName;
    std::shared_ptr<Loader::Loader> loader;
    std::shared_ptr<Patcher::Patcher> patcher;
    
    std::vector<std::string> argv;
    std::vector<std::string> envp;

    Executor(const std::string& fileName);
    DWORD exec();
    void startThread();
};

};

#endif