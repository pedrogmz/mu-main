#pragma once

#include <RmlUi/Core/Types.h>

namespace UI::Hud
{
// The monster under the cursor (target_bar.rml). The theme places and colours it.
struct TargetBarRmlModel
{
    Rml::String name;
    bool boss = false;
    int percent = 100;     // the health left as shown, 0 to 100
    float health = 100.f;  // the bar's fill, in percent of its width
    float trail = 100.f;   // the end of the health just lost, in percent of the width
};
} // namespace UI::Hud
