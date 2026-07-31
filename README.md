# LoW

LoW is an experimental Windows-side Linux ELF runner inspired by the WSL1 model. It loads a 64-bit Linux ELF executable into a Windows process, redirects guest `syscall` instructions, and implements a subset of Linux syscalls on top of Win32/NT APIs.

> Status: early-stage research / learning project. The current code focuses on static x86-64 ELF loading and a small syscall surface, not on full Linux distribution compatibility.

## What problem is this trying to solve?

A normal Linux binary expects three things from its environment:

1. an ELF loader that maps its segments into memory;
2. a Linux process startup stack, including `argc`, `argv`, `envp`, and `auxv`;
3. a Linux kernel syscall ABI behind instructions such as `syscall`.

Windows provides a different executable format, process model, filesystem API, memory API, and syscall ABI. LoW experiments with the WSL1-style idea: instead of running a real Linux kernel or VM, translate enough Linux process behavior and syscalls so simple Linux programs can run directly inside a Windows process.

A tiny example:

```c
write(1, "hi\\n", 3);
exit_group(0);
```

On Linux, `write` and `exit_group` enter the kernel through `syscall`. In LoW, those `syscall` instructions are patched and routed to C/C++ handlers that call Windows APIs such as `WriteFile` and `ExitProcess`.

## How it works

### 1. ELF loader

`loader/` maps the Linux ELF file manually:

- reads the ELF header and program headers;
- allocates one Windows virtual memory region for `PT_LOAD` segments;
- copies segment bytes from the ELF file;
- applies currently supported relocations such as `R_X86_64_RELATIVE` and `DT_RELR`;
- converts ELF segment permissions to Windows page protections.

Small mental model with three program headers:

| Segment | ELF virtual address | Flags | LoW action |
| --- | ---: | --- | --- |
| text | `0x400000` | `R-X` | copy bytes, mark executable |
| data | `0x401000` | `RW-` | copy bytes, mark read/write |
| bss | `0x402000` | `RW-` | allocate zero-filled memory |

If Windows gives the image a runtime base of `0x10000000`, LoW keeps a `delta` and translates guest addresses with:

```text
runtime_address = guest_virtual_address + delta
```

### 2. Syscall patching

`patcher/` scans executable ELF segments for the x86-64 syscall instruction bytes:

```text
0F 05    ; syscall
```

and replaces each occurrence with:

```text
CC 90    ; int3; nop
```

That makes Windows raise a breakpoint exception when guest code tries to enter the Linux kernel.

Tiny example:

```text
before: mov rax, 1; syscall; ret
patch:  mov rax, 1; int3; nop; ret
```

Now LoW can intercept the event before the guest continues.

### 3. VEH syscall dispatcher

`syscall_hander/` registers a vectored exception handler. When the breakpoint address is one of LoW's patch points, the handler:

1. reads the Linux syscall number from `RAX`;
2. reads Linux syscall arguments from `RDI`, `RSI`, `RDX`, `R10`, `R8`, and `R9`;
3. calls the corresponding `sys_*` wrapper;
4. writes the return value back to `RAX`;
5. advances `RIP` past the patched instruction.

Tiny register example for Linux x86-64 `write(1, buf, 3)`:

| Register | Value | Meaning |
| --- | ---: | --- |
| `RAX` | `1` | `SYS_write` |
| `RDI` | `1` | stdout fd |
| `RSI` | `buf` | buffer pointer |
| `RDX` | `3` | byte count |

LoW dispatches that to `sys_write(1, buf, 3)`.

### 4. Linux syscall shims

`linux_syscall/` contains Linux-like syscall implementations backed by Windows APIs. The currently registered dispatcher table includes:

- file / console: `read`, `readv`, `write`, `writev`, `open`, `close`, `lseek`, `ioctl`, `dup2`;
- memory: `mmap`, `mprotect`, `munmap`, `brk`;
- process / thread basics: `exit`, `exit_group`, `set_tid_address`;
- architecture control: `arch_prctl` / FS base handling;
- time: `clock_gettime`.

Some additional syscall-like helpers exist in source files, but only the registered table is currently reachable from the main dispatcher.

### 5. Executor and startup stack

`executor/` creates a Windows thread, builds a Linux-style initial stack, and jumps to the ELF entry point. The stack contains:

```text
argc
argv[0], argv[1], ..., NULL
envp[0], envp[1], ..., NULL
auxv key/value pairs
```

Tiny example for running `hello arg1`:

```text
argc = 2
argv = ["hello", "arg1", NULL]
envp = ["PATH=C:/WINDOWS/system32", NULL]
auxv = [AT_PHDR, AT_PHNUM, AT_PAGESZ, AT_ENTRY, ...]
```

## Repository layout

```text
.
├── executor/          # Creates the guest thread and Linux-style startup stack
├── linux_syscall/     # Linux syscall shims implemented with Windows APIs
├── loader/            # ELF64 program loading and relocation handling
├── patcher/           # Rewrites syscall instructions to breakpoint traps
├── syscall_hander/    # Breakpoint VEH and syscall dispatch table
├── utils/             # Debug helpers, Win32/NT internal declarations, errors
├── CMakeLists.txt
└── main.cpp           # CLI entry point
```

Note: the directory name is currently `syscall_hander` in the repository.

## Build

LoW currently targets 64-bit Windows with MinGW-w64/GCC.

Requirements:

- Windows x64;
- CMake 3.20 or newer;
- MinGW-w64 GCC/G++;
- a 64-bit Linux ELF test binary.

Example:

```powershell
cmake -S . -B build-mingw -G "MinGW Makefiles" `
  -DCMAKE_C_COMPILER=C:/mingw64/bin/gcc.exe `
  -DCMAKE_CXX_COMPILER=C:/mingw64/bin/g++.exe

cmake --build build-mingw
```

The project intentionally rejects MSVC builds for now because the code uses GCC-style inline assembly and MinGW-oriented assumptions.

## Run

Basic usage:

```powershell
.\build-mingw\LoW.exe path\to\linux-program
```

Enable syscall debug logging:

```powershell
.\build-mingw\LoW.exe -d - path\to\linux-program arg1 arg2
```

When using `-d`, the `-` separator tells LoW that the following argument is the ELF file and the remaining arguments are guest `argv` entries.

## Current limitations

This project is not a complete WSL1 clone yet. Important limitations include:

- x86-64 ELF only;
- static / simple ELF cases are the best fit at this stage;
- no full dynamic loader or Linux userspace distribution support;
- partial syscall table only;
- Linux path, permission, signal, process, network, and terminal semantics are incomplete;
- syscall interception relies on byte patching executable segments and VEH breakpoint handling;
- behavior may depend on Windows and MinGW runtime details.

## Learning roadmap

If you are studying how a WSL1-like compatibility layer works, a good order is:

1. Read `loader/loader.cpp` to understand ELF program headers and address translation.
2. Read `patcher/patcher.cpp` to see how `syscall` becomes a breakpoint trap.
3. Read `syscall_hander/handler.cpp` to understand Linux x86-64 syscall registers and dispatch.
4. Read `linux_syscall/file.c` and `linux_syscall/memory.c` to compare Linux APIs with Windows APIs.
5. Read `executor/executor.cpp` to understand process entry, `argv`, `envp`, and `auxv`.

## Contributing ideas

Useful next steps for contributors:

- add small ELF test programs and expected output;
- document which Linux binaries are known to run;
- expand the registered syscall table gradually;
- improve path translation between Linux-style paths and Windows paths;
- add clearer error reporting for unsupported ELF features and syscalls;
- add CI or a local smoke-test script for MinGW builds.
