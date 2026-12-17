# Basic Software Protection Framework & Bytecode VM

A small, self-contained software-protection demo for Windows, written in C/C++.
It gathers the common techniques used to harden a binary against static and
dynamic analysis into one place, and hides a license check inside a tiny custom
virtual machine. It was built as a small part of a larger software-protection
project and is shared here for study.

## Techniques implemented

**Anti-debugging**
- `PEB.BeingDebugged` read directly from the PEB (`gs:[0x60]` / `fs:[0x30]`).
- Hardware-breakpoint detection via the debug registers (`Dr0–Dr3`) read
  through `GetThreadContext`.
- Hidden `IsDebuggerPresent` call resolved at runtime.
- `NtQueryInformationProcess` with `ProcessDebugPort` (7) and
  `ProcessDebugFlags` (31).

**Anti-VM / sandbox**
- `CPUID` hypervisor-present bit (leaf 1, ECX bit 31).
- Hypervisor vendor-string check (leaf `0x40000000`): VMware, VirtualBox, KVM.

**Anti-tampering**
- A background integrity watchdog that detects inline hooks by comparing
  protected functions against a snapshot of their original bytes.

**Static-analysis hardening**
- Compile-time XOR string obfuscation, so sensitive strings never appear in the
  binary in plaintext.
- Dynamic API resolution (`GetModuleHandle` + `GetProcAddress` on obfuscated
  names) instead of a visible import table.
- A TLS callback that runs the protection checks *before* `main()`.

**Code virtualization**
- A small register-based virtual machine with its own instruction set
  (`MOV/ADD/XOR/CMP/JNZ/RET`) and a computed-goto dispatcher.
- The license bytecode is stored encrypted and decrypted at runtime with the
  user key, so the validation logic never exists as plain bytecode in the file.

## Repository layout

```
src/        vm_protection.cpp     the framework + bytecode VM (main demo)
examples/   crackme.cpp           keygenme with a compile-time password
tools/      cpuid_hypervisor.cpp  anti-VM building block (CPUID leaf 1)
            cpuid_vendor.c        CPUID vendor-string reader (C)
```

## Setting the password (compile-time)

`examples/crackme.cpp` keeps its expected key in a macro and obfuscates it at
build time, so the plaintext is never stored directly. Set it either by editing
the define:

```cpp
#define SECRET_PASSWORD "my-key-here"
```

or by passing it to the compiler:

```sh
clang++ -std=c++17 -O2 -DSECRET_PASSWORD='"my-key-here"' examples/crackme.cpp -o crackme.exe
```

## Building

Builds with **clang++** or **MinGW-w64 (g++)** on Windows (the sources use a few
GCC-style attributes, so GCC/Clang is the intended toolchain).

With CMake:

```sh
cmake -S . -B build
cmake --build build
```

Or directly:

```sh
clang++ -std=c++17 -O2 src/vm_protection.cpp -o vm_protection.exe
clang++ -std=c++17 -O2 examples/crackme.cpp  -o crackme.exe
```

## Usage

Run `vm_protection.exe` (or `crackme.exe`) and enter a key. The key is used to
decrypt and run the protected check; launching the program under a debugger or
inside a detected VM trips the protection.

## Disclaimer

Educational and defensive research only. The project protects *itself* (a
crackme-style license check); it has no payload, no networking, and nothing that
targets third-party software. Use it to learn how protectors work and how to
analyse them.

— olshysh
