// -----------------------------------------------------------------------------
//  Basic Software Protection Framework - educational / research code.
//  A small part of a larger software-protection project. Self-contained demo:
//  no networking, no external payload. Provided as-is for study.
//  (c) 2026 olshysh - MIT License.
// -----------------------------------------------------------------------------

#include <windows.h>
#include <iostream>
#include <cstdint>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <intrin.h>

std::string DecryptString(const std::vector<uint8_t>& encrypted_bytes) {
    std::string decrypted = "";
    for (uint8_t b : encrypted_bytes) {
        decrypted += (char)(b ^ 0x55);
    }
    return decrypted;
}

const std::vector<uint8_t> s_kernel32 = {0x3E, 0x30, 0x27, 0x3B, 0x30, 0x39, 0x66, 0x67, 0x7B, 0x31, 0x39, 0x39}; 
const std::vector<uint8_t> s_ntdll = {0x3E, 0x24, 0x34, 0x3C, 0x3C, 0x7E, 0x34, 0x3C, 0x3C}; 
const std::vector<uint8_t> s_IsDebuggerPresent = {0x1C, 0x26, 0x11, 0x30, 0x37, 0x20, 0x32, 0x32, 0x30, 0x27, 0x05, 0x27, 0x30, 0x26, 0x30, 0x3B, 0x21}; 
const std::vector<uint8_t> s_GetThreadContext = {0x12, 0x30, 0x21, 0x01, 0x3D, 0x27, 0x30, 0x34, 0x31, 0x16, 0x3A, 0x3B, 0x21, 0x30, 0x2D, 0x21}; 
const std::vector<uint8_t> s_NtQueryInfo = {0x1E, 0x24, 0x05, 0x25, 0x35, 0x22, 0x29, 0x19, 0x36, 0x36, 0x3F, 0x3D, 0x31, 0x24, 0x39, 0x35, 0x3F, 0x3E, 0x00, 0x27, 0x3F, 0x33, 0x35, 0x23, 0x23}; 

bool CheckPEB_BeingDebugged() {
#ifdef _WIN64
    return ((uint8_t*)__readgsqword(0x60))[2] != 0; 
#else
    return ((uint8_t*)__readfsdword(0x30))[2] != 0;
#endif
}

bool HiddenIsDebuggerPresent() {
    typedef BOOL (WINAPI *PIS_DEBUGGER_PRESENT)();
    HMODULE hKernel32 = GetModuleHandleA(DecryptString(s_kernel32).c_str());
    if (hKernel32) {
        PIS_DEBUGGER_PRESENT myFunc = (PIS_DEBUGGER_PRESENT)GetProcAddress(hKernel32, DecryptString(s_IsDebuggerPresent).c_str());
        if (myFunc) return myFunc();
    }
    return false;
}

bool CheckHardwareBreakpointsDynamically() {
    typedef BOOL (WINAPI *PGET_THREAD_CONTEXT)(HANDLE, LPCONTEXT);
    HMODULE hKernel32 = GetModuleHandleA(DecryptString(s_kernel32).c_str());
    if (hKernel32) {
        PGET_THREAD_CONTEXT myGetThreadContext = (PGET_THREAD_CONTEXT)GetProcAddress(hKernel32, DecryptString(s_GetThreadContext).c_str());
        if (myGetThreadContext) {
            CONTEXT ctx = { 0 };
            ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (myGetThreadContext(GetCurrentThread(), &ctx)) {
                return (ctx.Dr0 != 0 || ctx.Dr1 != 0 || ctx.Dr2 != 0 || ctx.Dr3 != 0);
            }
        }
    }
    return false;
}

bool CheckNtQueryInformationProcess() {
    typedef NTSTATUS(NTAPI* pfnNtQueryInformationProcess)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    HMODULE hNtdll = GetModuleHandleA(DecryptString(s_ntdll).c_str());
    if (!hNtdll) hNtdll = LoadLibraryA(DecryptString(s_ntdll).c_str());
    if (hNtdll) {
        pfnNtQueryInformationProcess NtQueryInfoProcess = (pfnNtQueryInformationProcess)GetProcAddress(hNtdll, DecryptString(s_NtQueryInfo).c_str());
        if (NtQueryInfoProcess) {
            DWORD_PTR debugPort = 0; DWORD debugFlags = 0;
            if (NtQueryInfoProcess(GetCurrentProcess(), 7, &debugPort, sizeof(debugPort), NULL) == 0 && debugPort != 0) return true;
            if (NtQueryInfoProcess(GetCurrentProcess(), 31, &debugFlags, sizeof(debugFlags), NULL) == 0 && debugFlags == 0) return true;
        }
    }
    return false;
}

bool CheckSmartAntiVM() {
    int cpuInfo[4] = {0};
    __cpuid(cpuInfo, 1);
    if ((cpuInfo[2] & (1 << 31)) == 0) return false; 
    
    __cpuid(cpuInfo, 0x40000000);
    char vendor[13] = {0};
    memcpy(vendor, &cpuInfo[1], 4); memcpy(vendor + 4, &cpuInfo[2], 4); memcpy(vendor + 8, &cpuInfo[3], 4);
    vendor[12] = '\0';
    std::string vendorStr(vendor);
    
    if (vendorStr == "VMwareVMware" || vendorStr == "VBoxVBoxVBox" || vendorStr.find("KVM") != std::string::npos) {
        return true; 
    }
    return false;
}

int VM_Dispatcher_Advanced(const uint8_t* vCode);

struct FunctionCheck {
    void* address;
    uint8_t originalBytes[8];
};

std::vector<FunctionCheck> g_ProtectedFunctions;

void InitAntiTamper() {
    FunctionCheck vmCheck;
    vmCheck.address = (void*)VM_Dispatcher_Advanced;
    memcpy(vmCheck.originalBytes, vmCheck.address, 8);
    g_ProtectedFunctions.push_back(vmCheck);

    HMODULE hKernel32 = GetModuleHandleA(DecryptString(s_kernel32).c_str());
    if (hKernel32) {
        FunctionCheck apiCheck;
        apiCheck.address = (void*)GetProcAddress(hKernel32, DecryptString(s_IsDebuggerPresent).c_str());
        if (apiCheck.address) {
            memcpy(apiCheck.originalBytes, apiCheck.address, 8);
            g_ProtectedFunctions.push_back(apiCheck);
        }
    }
}

bool CheckInlineHooks() {
    for (const auto& func : g_ProtectedFunctions) {
        if (memcmp(func.address, func.originalBytes, 8) != 0) {
            return true;
        }
    }
    return false;
}

void RunSecurityChecks() {
    if (CheckPEB_BeingDebugged() || CheckHardwareBreakpointsDynamically() || 
        HiddenIsDebuggerPresent() || CheckNtQueryInformationProcess() || CheckSmartAntiVM()) {
        uint32_t* crashPtr = nullptr; *crashPtr = 0xDEADC0DE; 
    }
}

std::atomic<bool> g_WatchdogActive(false);

void WatchdogRoutine() {
    while (g_WatchdogActive.load()) {
        RunSecurityChecks();
        
        if (CheckInlineHooks()) {
            uint32_t* crashPtr = nullptr; 
            *crashPtr = 0xDEADC0DE; 
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

extern "C" void NTAPI TlsCallback(PVOID DllHandle, DWORD Reason, PVOID Reserved) {
    if (Reason == DLL_PROCESS_ATTACH || Reason == DLL_THREAD_ATTACH) RunSecurityChecks();
}
#ifdef __GNUC__
extern "C" { PIMAGE_TLS_CALLBACK __crt_xl_tls_callback__ __attribute__((section(".CRT$XLB"))) = (PIMAGE_TLS_CALLBACK)TlsCallback; }
#endif

const uint8_t encryptedVMCode[17] = {0x42, 0x31, 0x12, 0x33, 0x34, 0x35, 0x2C, 0x36, 0x32, 0x39, 0x30, 0x31, 0x0E, 0x33, 0x35, 0xA5, 0x58};

int VM_Dispatcher_Advanced(const uint8_t* vCode) {
    uint32_t vRegs[8] = {0}; uint32_t vFlags = 0; const uint8_t* vIP = vCode; int result = 0;
    static const void* dispatch_table[256]; static bool table_initialized = false;
    
    if (!table_initialized) {
        for (int i = 0; i < 256; ++i) dispatch_table[i] = &&loc_INVALID;
        dispatch_table[0x1A] = &&loc_vMOV_IMM; dispatch_table[0x3C] = &&loc_vADD;
        dispatch_table[0x4D] = &&loc_vXOR; dispatch_table[0x5E] = &&loc_vCMP;
        dispatch_table[0x6F] = &&loc_vJNZ; dispatch_table[0xFF] = &&loc_vRET;
        table_initialized = true;
    }

    #define NEXT_INSTRUCTION() do { uint8_t next_op = *vIP++; goto *dispatch_table[next_op]; } while(0)
    NEXT_INSTRUCTION();

    loc_vMOV_IMM: { uint8_t reg = *vIP++; uint32_t imm = vIP[0] | (vIP[1] << 8) | (vIP[2] << 16) | (vIP[3] << 24); vIP += 4; vRegs[reg & 7] = imm; NEXT_INSTRUCTION(); }
    loc_vADD: { uint8_t reg_dst = *vIP++; uint8_t reg_src = *vIP++; vRegs[reg_dst & 7] += vRegs[reg_src & 7]; NEXT_INSTRUCTION(); }
    loc_vXOR: { uint8_t reg_dst = *vIP++; uint8_t reg_src = *vIP++; vRegs[reg_dst & 7] ^= vRegs[reg_src & 7]; NEXT_INSTRUCTION(); }
    loc_vCMP: { uint8_t reg_a = *vIP++; uint8_t reg_b = *vIP++; vFlags = (vRegs[reg_a & 7] == vRegs[reg_b & 7]) ? 1 : 0; NEXT_INSTRUCTION(); }
    loc_vJNZ: { uint32_t offset = vIP[0] | (vIP[1] << 8) | (vIP[2] << 16) | (vIP[3] << 24); vIP += 4; if (vFlags == 0) vIP = vCode + offset; NEXT_INSTRUCTION(); }
    loc_vRET: { uint8_t reg = *vIP++; result = vRegs[reg & 7]; return result; }
    loc_INVALID: { uint32_t* crashPtr = nullptr; *crashPtr = 0xDEADC0DE; return -1; }
}

bool ValidateLicense(const std::string& user_key) {
    const size_t bytecode_size = sizeof(encryptedVMCode);
    uint8_t runtime_buffer[bytecode_size];
    for (size_t i = 0; i < bytecode_size; ++i) runtime_buffer[i] = encryptedVMCode[i] ^ user_key[i % user_key.length()];
    int vm_result = VM_Dispatcher_Advanced(runtime_buffer);
    SecureZeroMemory(runtime_buffer, bytecode_size);
    return (vm_result == 0x2A); 
}

int main() {
    InitAntiTamper();

    g_WatchdogActive.store(true);
    std::thread watchdog(WatchdogRoutine);

    const std::vector<uint8_t> msg_enter_key = {0x10, 0x3B, 0x21, 0x30, 0x27, 0x75, 0x34, 0x36, 0x36, 0x30, 0x26, 0x26, 0x75, 0x3E, 0x30, 0x2C, 0x6F, 0x75}; 
    const std::vector<uint8_t> msg_success = {0x03, 0x30, 0x27, 0x3C, 0x33, 0x3C, 0x36, 0x34, 0x21, 0x3C, 0x3A, 0x3B, 0x75, 0x25, 0x34, 0x26, 0x26, 0x30, 0x31, 0x7B, 0x75, 0x14, 0x36, 0x36, 0x30, 0x26, 0x26, 0x75, 0x32, 0x27, 0x34, 0x3B, 0x21, 0x30, 0x31, 0x7B}; 
    const std::vector<uint8_t> msg_fail = {0x03, 0x30, 0x27, 0x3C, 0x33, 0x3C, 0x36, 0x34, 0x21, 0x3C, 0x3A, 0x3B, 0x75, 0x33, 0x34, 0x3C, 0x39, 0x30, 0x31, 0x7B}; 

    std::string key;
    std::cout << DecryptString(msg_enter_key);
    std::cin >> key;

    if (ValidateLicense(key)) std::cout << DecryptString(msg_success) << "\n";
    else std::cout << DecryptString(msg_fail) << "\n";

    g_WatchdogActive.store(false);
    if (watchdog.joinable()) watchdog.join();

    return 0;
}