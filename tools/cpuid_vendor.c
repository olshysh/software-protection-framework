#include <stdio.h>
#include <stdint.h>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

int main() {
    uint32_t eax, ebx, ecx, edx;

#if defined(_MSC_VER)

    int regs[4];

    __cpuid(regs, 0);

    eax = regs[0];
    ebx = regs[1];
    ecx = regs[2];
    edx = regs[3];

#else

    eax = 0;

    __asm__ volatile (
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(eax)
    );

#endif

    printf("EAX: 0x%08X\n", eax);
    printf("EBX: 0x%08X\n", ebx);
    printf("ECX: 0x%08X\n", ecx);
    printf("EDX: 0x%08X\n", edx);

    // Vendor string
    char vendor[13];

    *(uint32_t*)&vendor[0] = ebx;
    *(uint32_t*)&vendor[4] = edx;
    *(uint32_t*)&vendor[8] = ecx;

    vendor[12] = '\0';

    printf("CPU Vendor: %s\n", vendor);

    return 0;
}