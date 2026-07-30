cmake_minimum_required(VERSION 3.20)

project(LoW LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "LoW requires Windows.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "LoW requires a 64-bit build.")
endif()

if(MSVC)
    message(FATAL_ERROR "LoW currently targets MinGW-w64/GCC. Configure with: cmake -S . -B build-mingw -G \"MinGW Makefiles\" -DCMAKE_C_COMPILER=C:/mingw64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/mingw64/bin/g++.exe")
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

file(GLOB LINUX_SYSCALL_IMPL CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/linux_syscall/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/utils/*.c"
)
list(REMOVE_ITEM LINUX_SYSCALL_IMPL
    "${CMAKE_CURRENT_SOURCE_DIR}/linux_syscall/main.c"
)

file(GLOB LOW_IMPL CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/executor/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/loader/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/patcher/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/syscall_hander/*.cpp"
)

set(LOW_INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/executor"
    "${CMAKE_CURRENT_SOURCE_DIR}/linux_syscall"
    "${CMAKE_CURRENT_SOURCE_DIR}/loader"
    "${CMAKE_CURRENT_SOURCE_DIR}/patcher"
    "${CMAKE_CURRENT_SOURCE_DIR}/syscall_hander"
    "${CMAKE_CURRENT_SOURCE_DIR}/utils"
)

set(LOW_LIBS
    dbghelp
    advapi32
    ws2_32
    ntdll
)

function(low_configure_target target_name)
    target_include_directories(${target_name} PRIVATE ${LOW_INCLUDE_DIRS})

    target_compile_definitions(${target_name} PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _CRT_SECURE_NO_WARNINGS
        $<$<CONFIG:Debug>:_DEBUG>
    )

    target_link_libraries(${target_name} PRIVATE ${LOW_LIBS})

    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -Wno-unused-parameter
            -Wno-unused-function
            -Wno-sign-compare
            -Wno-cast-function-type
            -Wno-unknown-pragmas
        )
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test.txt")
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/test.txt"
                "$<TARGET_FILE_DIR:${target_name}>/test.txt"
        )
    endif()
endfunction()

add_executable(LoW
    "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp"
    ${LOW_IMPL}
    ${LINUX_SYSCALL_IMPL}
)
low_configure_target(LoW)

add_executable(LinuxSyscallTest
    "${CMAKE_CURRENT_SOURCE_DIR}/linux_syscall/main.c"
    ${LINUX_SYSCALL_IMPL}
)
low_configure_target(LinuxSyscallTest)
