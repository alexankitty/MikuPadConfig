// docs/RE/keyconfig.md#mikupadconfig.
#pragma once
#include <atomic>
#include <cstdint>

namespace play {

extern std::atomic<uint64_t> CALLS;
bool install();

}  // namespace play
