// Prologue trampoline and thunk patches; docs/RE/keyconfig.md#mikupadconfig.
#pragma once
#include <cstddef>
#include <cstdint>

namespace hook {

bool committed(uintptr_t addr);
bool bytes_equal(uintptr_t addr, const uint8_t* want, size_t n);
bool shipped_or_hooked(uintptr_t addr, const uint8_t* want, size_t n);
uintptr_t install(uintptr_t target, const uint8_t* prologue, size_t n, uintptr_t hook);
bool patch_thunk(uintptr_t target, const uint8_t* want, size_t n, uintptr_t hook);

}  // namespace hook
