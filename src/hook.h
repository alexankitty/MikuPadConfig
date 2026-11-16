// Prologue trampoline and thunk patches; docs/RE/keyconfig.md#mikupadconfig.
#pragma once
#include <cstddef>
#include <cstdint>

namespace hook {

bool committed(uintptr_t addr);
bool bytes_equal(uintptr_t addr, const uint8_t* want, size_t n);
// `target` (first bytes `prologue`, position independent, at least 12) starts with
// `mov rax, hook; jmp rax`; the original runs through the returned trampoline (0: refused).
uintptr_t install(uintptr_t target, const uint8_t* prologue, size_t n, uintptr_t hook);
// A standalone thunk of `n` (>= 12) bytes equal to `want` replaced by `mov rax, hook; jmp rax`.
bool patch_thunk(uintptr_t target, const uint8_t* want, size_t n, uintptr_t hook);

}  // namespace hook
