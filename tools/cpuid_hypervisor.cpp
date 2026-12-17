#include <iostream>
#include <intrin.h>
#include <iomanip>
#include <bitset>
#include <windows.h>

int main() {
    SetConsoleOutputCP(CP_UTF8);    
    // Масив для збереження значень регістрів: 
    // cpuInfo[0] = EAX, cpuInfo[1] = EBX, cpuInfo[2] = ECX, cpuInfo[3] = EDX
    int cpuInfo[4] = {0};
    
    // Виклик процесорної інструкції CPUID з аргументом 1
    __cpuid(cpuInfo, 1);
    
    std::cout << "=== Результати виклику CPUID (EAX=1) ===\n\n";
    
    // Вивід у шістнадцятковому форматі (Hex)
    std::cout << std::hex << std::uppercase << std::setfill('0');
    std::cout << "EAX (Версія, Модель, Степпінг): 0x" << std::setw(8) << cpuInfo[0] << "\n";
    std::cout << "EBX (Додаткова інформація)    : 0x" << std::setw(8) << cpuInfo[1] << "\n";
    std::cout << "ECX (Прапорці можливостей 1)  : 0x" << std::setw(8) << cpuInfo[2] << "\n";
    std::cout << "EDX (Прапорці можливостей 2)  : 0x" << std::setw(8) << cpuInfo[3] << "\n";
    
    std::cout << "\n----------------------------------------\n\n";
    
    // Вивід регістра ECX у двійковому форматі, щоб побачити кожен біт
    std::bitset<32> ecxBits(cpuInfo[2]);
    std::cout << "Регістр ECX у двійковому вигляді:\n";
    std::cout << ecxBits << "\n";

    // Перевіряємо саме 31-й біт
    bool isHypervisorPresent = ecxBits.test(31); 
    


    return 0;
}