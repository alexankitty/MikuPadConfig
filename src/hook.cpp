// docs/RE/keyconfig.md#mikupadconfig.
#include "hook.h"

#include <windows.h>

#include <cstring>

namespace hook {

bool committed(uintptr_t addr) {
    MEMORY_BASIC_INFORMATION mbi;
    return VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof mbi) != 0 && mbi.State == MEM_COMMIT;
}

bool bytes_equal(uintptr_t addr, const uint8_t* want, size_t n) {
    return committed(addr) && committed(addr + n - 1) && std::memcmp(reinterpret_cast<void*>(addr), want, n) == 0;
}

bool shipped_or_hooked(uintptr_t addr, const uint8_t* want, size_t n) {
    if (bytes_equal(addr, want, n)) return true;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(addr);
    return committed(addr) && (p[0] == 0xe9 || (p[0] == 0xff && p[1] == 0x25) || (p[0] == 0x48 && p[1] == 0xb8));
}

static bool write_code(uintptr_t target, const uint8_t* bytes, size_t n) {
    DWORD old = 0;
    void* p = reinterpret_cast<void*>(target);
    if (!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(p, bytes, n);
    VirtualProtect(p, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, n);
    return true;
}

static void jump(uint8_t* out, size_t n, uintptr_t to, uint8_t pad) {
    std::memset(out, pad, n);
    out[0] = 0x48;
    out[1] = 0xB8;
    std::memcpy(out + 2, &to, 8);
    out[10] = 0xFF;
    out[11] = 0xE0;
}

uintptr_t install(uintptr_t target, const uint8_t* prologue, size_t n, uintptr_t hook) {
    if (n < 12 || n > 32 || reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) != 0x140000000 ||
        !bytes_equal(target, prologue, n))
        return 0;
    auto* t = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!t) return 0;
    std::memcpy(t, prologue, n);
    const uint8_t jmp_rip[6] = {0xFF, 0x25, 0, 0, 0, 0};
    std::memcpy(t + n, jmp_rip, 6);
    uint64_t back = target + n;
    std::memcpy(t + n + 6, &back, 8);
    FlushInstructionCache(GetCurrentProcess(), t, n + 14);
    uint8_t patch[32];
    jump(patch, n, hook, 0x90);
    if (!write_code(target, patch, n)) return 0;
    return reinterpret_cast<uintptr_t>(t);
}

bool patch_thunk(uintptr_t target, const uint8_t* want, size_t n, uintptr_t hook) {
    if (n < 12 || n > 32 || !bytes_equal(target, want, n)) return false;
    uint8_t patch[32];
    jump(patch, n, hook, 0xCC);
    return write_code(target, patch, n);
}

}  // namespace hook
