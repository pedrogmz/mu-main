#pragma once

#include <array>
#include <optional>

// The color (red, green and blue, 0 to 1) in which an item preview or an item on the ground is drawn: an item dyed by its
// Chromatic rarity (GameLogic::Items::ItemTintOf). Its glow, which would cover the color of the texture, takes the
// same color. No tint everywhere else.
namespace Render::Items
{
using ItemTintColor = std::array<float, 3>;

[[nodiscard]] const std::optional<ItemTintColor>& ItemTint();

// Items drawn while this lives are drawn in `tint`, or in their own colors without one; the previous tint comes back after.
class ScopedItemTint
{
public:
    explicit ScopedItemTint(const std::optional<ItemTintColor>& tint);
    ~ScopedItemTint();
    ScopedItemTint(const ScopedItemTint&) = delete;
    ScopedItemTint& operator=(const ScopedItemTint&) = delete;

private:
    std::optional<ItemTintColor> m_previous;
};
} // namespace Render::Items
