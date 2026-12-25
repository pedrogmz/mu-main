#include <doctest.h>

#include "UI/Combat/HealthTrail.h"
#include "UI/Combat/MonsterHealthBar.h"

TEST_CASE("selected monster health eligibility [ui][health_bar]")
{
    CHECK(UI::Combat::HealthBar::ShouldRenderSelected(1.0f));
    CHECK(UI::Combat::HealthBar::ShouldRenderSelected(0.25f));
    CHECK(UI::Combat::HealthBar::ShouldRenderSelected(-1.0f));
    CHECK_FALSE(UI::Combat::HealthBar::ShouldRenderSelected(0.0f));
}

TEST_CASE("the shown health of a monster is full until the server tells it [ui][health_bar]")
{
    using namespace UI::Combat::HealthBar;
    CHECK(ShownHealth(-1.0f) == 1.0f);
    CHECK(ShownHealth(0.0f) == 0.0f);
    CHECK(ShownHealth(0.4f) == 0.4f);

    CHECK(ShownPercent(1.0f) == 100);
    CHECK(ShownPercent(180.0f / 250.0f) == 72);
    CHECK(ShownPercent(1.0f / 250.0f) == 1);
    CHECK(ShownPercent(0.0f) == 0);
}

TEST_CASE("the health trail waits after a hit, then shrinks to the health left [ui][health_bar]")
{
    UI::Combat::HealthTrail trail;
    trail.Reset(1.0f);
    CHECK(trail.Update(0.5f, 0.1f) == 1.0f);
    CHECK(trail.Update(0.5f, 0.3f) == 1.0f);
    const float shrinking = trail.Update(0.5f, 0.2f);
    CHECK(shrinking < 1.0f);
    CHECK(shrinking > 0.5f);
    // Another hit on the way down does not stop it.
    CHECK(trail.Update(0.4f, 0.2f) < shrinking);
    CHECK(trail.Update(0.4f, 10.0f) == 0.4f);
    // Healing takes it along at once.
    CHECK(trail.Update(0.9f, 0.01f) == 0.9f);
}
