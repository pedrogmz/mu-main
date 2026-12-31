#include "ScopedItemTint.h"

#include <utility>

namespace Render::Items
{
namespace
{
// Only the main thread draws items.
std::optional<ItemTintColor> s_itemTint;
} // namespace

const std::optional<ItemTintColor>& ItemTint()
{
    return s_itemTint;
}

ScopedItemTint::ScopedItemTint(const std::optional<ItemTintColor>& tint) : m_previous(std::exchange(s_itemTint, tint)) {}

ScopedItemTint::~ScopedItemTint()
{
    s_itemTint = m_previous;
}
} // namespace Render::Items
