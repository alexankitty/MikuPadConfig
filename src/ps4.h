// Future Tone's controller art in the game's AET / sprite managers; docs/RE/keyconfig.md#ps4-controller-in-mikupadconfig.
#pragma once

namespace ps4 {

void enter();
void leave();
bool wanted();
void poll();
bool loading();
bool ready();
void drop(const char* why);
void frame();

}  // namespace ps4
