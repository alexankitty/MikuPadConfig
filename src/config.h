// config.toml next to the DLL (reloaded when it changes), MikuPadConfig.log;
// docs/RE/keyconfig.md#mikupadconfig.
#pragma once
#include <atomic>
#include <cstdint>

#include "model.h"

namespace config {

// Slot per physical input (model::NO_SLOT: none), read by the play hook.
extern std::atomic<uint8_t> SLOTS[model::PHYS];
extern std::atomic<bool> LOG_INPUT;

void open_log();
void log(const char* fmt, ...);
void reload(bool force);
// The map in use.
void current(uint8_t out[model::PHYS]);
// Use `pad` now and write it to config.toml's [pad] (other lines kept) on a worker thread.
void store(const uint8_t pad[model::PHYS]);

}  // namespace config
