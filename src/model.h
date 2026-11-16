// 1.0.6 key config +0x18 (FUN_001cb030 / FUN_001cb1a0) as MM+ PC play slots (FUN_1401db160,
// FUN_1401dbd70); docs/RE/keyconfig.md#mikupadconfig.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace model {

constexpr int PHYS = 20;
constexpr int SLOTS = 38;
constexpr int GROUPS = 17;
constexpr int FUNCTIONS = 20;
constexpr uint8_t NONE = 19;
constexpr uint8_t NO_SLOT = 0xff;

// 1.0.6 FUN_001cb030.
extern const uint8_t PAD_DEFAULT[PHYS];
// MM+ PC 0x140cbda50.
extern const uint8_t SLOT_GROUP[SLOTS];
extern const char* const PHYS_NAMES[PHYS];
extern const char* const FUNCTION_NAMES[FUNCTIONS];
// XInput FUN_1402b22c0 / FUN_1402b4060.
extern const uint16_t PHYS_ID[PHYS];
constexpr int RSTICK_DOWN = 10;
// FUN_1401dbd70's lists (0x140cce170 ..).
extern const uint64_t PAD_IDS[3];

int function_group(uint8_t f);  // -1: none
uint64_t button_mask(uint32_t b);
void assign_slots(const uint8_t pad[PHYS], uint8_t out[PHYS]);
uint32_t held_inputs(const uint64_t down[3], bool rstick_down);
uint64_t slots_held(const uint8_t slots[PHYS], uint32_t held);
// 1.0.6 FUN_002b6d00 (a bit per input) / PC FUN_140274520 (~previous & current per slot):
// the slots of inputs newly held since `prev_held`; docs/RE/keyconfig.md#mikupadconfig.
uint64_t fresh_slots(const uint8_t slots[PHYS], uint32_t held, uint32_t prev_held);
std::string describe(const uint8_t pad[PHYS]);
int phys_index(const std::string& name);
int function_index(const std::string& name);

struct Settings {
    uint8_t pad[PHYS];
    bool log_input = false;
    std::vector<std::string> rejected;
};

bool parse_config(const std::string& text, Settings& out, std::string& err);
std::string rewrite_pad(const std::string& text, const uint8_t pad[PHYS]);

}  // namespace model
