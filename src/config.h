// docs/RE/keyconfig.md#mikupadconfig.
#pragma once
#include <atomic>
#include <cstdint>
#include <string>

#include "model.h"

namespace config {

// MM+ PC FUN_1401db160 slots; docs/RE/keyconfig.md#mikupadconfig.
extern std::atomic<uint8_t> SLOTS[model::PHYS];
extern std::atomic<bool> LOG_INPUT;

void open_log();
void log(const char* fmt, ...);
void reload(bool force);
void current(uint8_t out[model::PHYS]);
bool loaded();
void store(const uint8_t pad[model::PHYS]);
bool read_mod_file(const wchar_t* name, std::string& out);

}  // namespace config
