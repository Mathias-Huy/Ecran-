#pragma once

#include <lvgl.h>

namespace dashboard_ui {

// Builds the tabview (Lumières / Discord) inside `parent`, growing to
// fill any remaining flex space. Fetches the Hue light list synchronously
// before building the first tab.
void build(lv_obj_t *parent);

} // namespace dashboard_ui
