// Checks of the player's copies of Future Tone's aet_ps4_custom.bin / spr_ps4_custom.farc; docs/RE/keyconfig.md#ps4-controller-in-mikupadconfig.
#pragma once
#include <string>

namespace ps4art {

bool aet_ok(const std::string& file);
bool farc_ok(const std::string& file);

}  // namespace ps4art
