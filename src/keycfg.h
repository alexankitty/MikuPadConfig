// docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
#pragma once

namespace keycfg {

// Version-checked thunk patches; false (screen off, logged) on another exe.
bool install();
// Once per presented frame.
void frame();

}  // namespace keycfg
