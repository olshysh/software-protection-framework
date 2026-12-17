cmake_minimum_required(VERSION 3.15)
project(software_protection_framework LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

if(NOT WIN32)
    message(FATAL_ERROR "This project targets Windows (uses windows.h, PEB, TLS callbacks).")
endif()

# Main demo: anti-RE framework + bytecode VM
add_executable(vm_protection src/vm_protection.cpp)
find_package(Threads REQUIRED)
target_link_libraries(vm_protection PRIVATE Threads::Threads)

# Keygenme with a compile-time password (APIs resolved dynamically, no import lib)
add_executable(crackme examples/crackme.cpp)

# Anti-VM building blocks
add_executable(cpuid_hypervisor tools/cpuid_hypervisor.cpp)
add_executable(cpuid_vendor     tools/cpuid_vendor.c)
