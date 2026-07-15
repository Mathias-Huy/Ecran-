#pragma once

namespace health_checks {

// Cheap reachability probes, short timeout, meant to be called from a
// background task (not the LVGL thread) every few seconds.
bool hue_reachable();
bool companion_reachable();

} // namespace health_checks
