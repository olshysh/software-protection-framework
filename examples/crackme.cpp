// -----------------------------------------------------------------------------
//  Basic Software Protection Framework - educational / research code.
//  A small part of a larger software-protection project. Self-contained demo:
//  no networking, no external payload. Provided as-is for study.
//  (c) 2026 olshysh - MIT License.
// -----------------------------------------------------------------------------

#include <iostream>
#include <string>
#include <cstring>
#include <windows.h>

// --- Compile-time XOR string obfuscation -------------------------------------
// Strings wrapped in OBFUSCATE(...) are XOR-encrypted by the compiler and only
// decrypted into a static buffer at runtime, so they never appear in plaintext
// inside the binary.
template <size_t N>
struct ObfuscatedString {
    char data[N];
    constexpr ObfuscatedString(const char* str) : data{0} {
        for (size_t i = 0; i < N - 1; ++i) data[i] = str[i] ^ 0x5A;
        data[N - 1] = '\0';
    }
    void decrypt(char* out) const {
        for (size_t i = 0; i < N - 1; ++i) out[i] = data[i] ^ 0x5A;
        out[N - 1] = '\0';
    }
};

#define OBFUSCATE(str) []() -> const char* {           \
    constexpr ObfuscatedString<sizeof(str)> obs(str);  \
    static char decrypted[sizeof(str)];                \
    obs.decrypt(decrypted);                            \
    return decrypted;                                  \
}()

// --- Secret, set at compile time ---------------------------------------------
// Set the password here, or pass -DSECRET_PASSWORD="..." to the compiler.
// OBFUSCATE encrypts it at build time; the plaintext is never stored directly.
#ifndef SECRET_PASSWORD
#define SECRET_PASSWORD "X-SERIAL-2026-Z"
#endif

// --- Dynamically resolved API ------------------------------------------------
// MessageBoxA is resolved at runtime from an obfuscated name instead of sitting
// in the import table.
typedef int (WINAPI* pMessageBoxA)(HWND, LPCSTR, LPCSTR, UINT);

static void Notify(const char* text, const char* caption, UINT icon) {
    std::cout << "[" << caption << "] " << text << "\n";
#ifndef NO_GUI
    HMODULE hUser32 = LoadLibraryA(OBFUSCATE("user32.dll"));
    if (hUser32) {
        pMessageBoxA myMessageBoxA =
            (pMessageBoxA)GetProcAddress(hUser32, OBFUSCATE("MessageBoxA"));
        if (myMessageBoxA) myMessageBoxA(NULL, text, caption, icon);
    }
#else
    (void)icon;
#endif
}

// --- Obfuscated control-flow validation --------------------------------------
// The check is driven by an opaque state machine instead of a straight-line
// if/return, to make the logic harder to follow in a decompiler.
__attribute__((noinline)) bool ValidateLicense_Protected(const std::string& key) {
    char expected[64] = {0};
    const char* secret = OBFUSCATE(SECRET_PASSWORD);
    size_t expected_len = 0;
    for (; secret[expected_len] && expected_len < sizeof(expected) - 1; ++expected_len)
        expected[expected_len] = secret[expected_len];

    unsigned int state = 0x11;
    bool ok = false;

    while (state != 0xFF) {
        switch (state) {
            case 0x11: // length gate
                state = (key.length() == expected_len) ? 0x22 : 0x99;
                break;

            case 0x22: { // constant-time-ish comparison
                unsigned int diff = 0;
                for (size_t i = 0; i < expected_len; ++i)
                    diff |= (unsigned char)(key[i] ^ expected[i]);
                state = (diff == 0) ? 0x33 : 0x99;
                break;
            }

            case 0x33: // success
                ok = true;
                Notify(OBFUSCATE("Activation SUCCESS!"),
                       OBFUSCATE("Validation"), MB_ICONINFORMATION);
                state = 0xFF;
                break;

            case 0x99: // failure
                Notify(OBFUSCATE("Error: invalid key."),
                       OBFUSCATE("Validation"), MB_ICONERROR);
                state = 0xFF;
                break;

            default:
                state = 0xFF;
                break;
        }
    }

    SecureZeroMemory(expected, sizeof(expected)); // don't leave the key in memory
    return ok;
}

int main() {
    std::string serialKey;
    std::cout << OBFUSCATE("Enter serial key: ");
    std::cin >> serialKey;
    return ValidateLicense_Protected(serialKey) ? 0 : 1;
}
