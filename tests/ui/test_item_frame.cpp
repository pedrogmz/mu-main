// The frame a shop draws an item's picture in.

#include <doctest.h>

#include "UI/Inventory/ItemFrame.h"

using UI::Items::FrameItem;
using UI::Items::ItemFrame;

TEST_CASE("an item fills its box's shorter side and sits in the middle [ui][items]")
{
    const ItemFrame wings = FrameItem(10.f, 20.f, 120.f, 60.f, 3, 2, 20.f);
    CHECK(wings.drawScale == doctest::Approx(1.5f));
    CHECK(wings.width == doctest::Approx(90.f));
    CHECK(wings.height == doctest::Approx(60.f));
    CHECK(wings.x == doctest::Approx(25.f));
    CHECK(wings.y == doctest::Approx(20.f));
}

TEST_CASE("a one-cell item keeps room around it [ui][items]")
{
    const ItemFrame jewel = FrameItem(0.f, 0.f, 70.f, 70.f, 1, 1, 20.f);
    CHECK(jewel.width == doctest::Approx(50.f));
    CHECK(jewel.x == doctest::Approx(10.f));
    CHECK(jewel.y == doctest::Approx(10.f));
}

TEST_CASE("an item or a box with no size is drawn at its own size [ui][items]")
{
    CHECK(FrameItem(0.f, 0.f, 70.f, 70.f, 0, 1, 20.f).drawScale == doctest::Approx(1.f));
    CHECK(FrameItem(0.f, 0.f, 0.f, 70.f, 1, 1, 20.f).drawScale == doctest::Approx(1.f));
}
