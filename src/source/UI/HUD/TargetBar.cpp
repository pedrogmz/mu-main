#include "stdafx.h"
#include "UI/HUD/TargetBar.h"

#include "Core/Utilities/StringUtils.h"
#include "Data/GameData/MonsterData/MonsterDatabase.h"
#include "Engine/Object/w_CharacterInfo.h"
#include "GameLogic/Monsters/MonsterSetupApply.h"
#include "UI/Combat/MonsterHealthBar.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "World/GameMaps/MonsterSpawnWorld.h"

namespace
{
constexpr float MillisecondsPerSecond = 1000.0f;
constexpr float FullPercent = 100.0f;

bool IsBoss(int monsterNumber)
{
    const Data::Monsters::MonsterDefinition* entry = g_MonsterDatabase.Find(monsterNumber);
    if (entry == nullptr)
        return false;
    return GameLogic::Monsters::Setup::SetupWithField(
               *entry, [](const Data::Monsters::MonsterSetup& setup) { return setup.boss.has_value(); },
               World::Monsters::GetSpawnWorld())
        .boss.value_or(false);
}
} // namespace

namespace UI::Hud
{
void TargetBar::BindModel(Rml::DataModelConstructor& c, TargetBarRmlModel& model)
{
    c.Bind("name", &model.name);
    c.Bind("boss", &model.boss);
    c.Bind("percent", &model.percent);
    c.Bind("health", &model.health);
    c.Bind("trail", &model.trail);
}

bool TargetBar::ReplacesOriginal() const
{
    return UI::RmlBridge::ThemeHasTargetBar() && m_View.Document() != nullptr;
}

void TargetBar::Sync(const CHARACTER* monster)
{
    const float seconds = SecondsSinceLastSync();
    if (monster == nullptr || !UI::RmlBridge::ThemeHasTargetBar())
    {
        Hide();
        return;
    }

    m_View.Ensure();
    if (m_View.Document() == nullptr)
        return;

    const float health = UI::Combat::HealthBar::ShownHealth(monster->HealthStatus);
    ShowTarget(*monster, health);

    auto& binder = m_View.Binder();
    SyncField(binder, &TargetBarRmlModel::percent, "percent", UI::Combat::HealthBar::ShownPercent(health));
    SyncField(binder, &TargetBarRmlModel::health, "health", health * FullPercent);
    SyncField(binder, &TargetBarRmlModel::trail, "trail", m_Trail.Update(health, seconds) * FullPercent);
    UI::RmlBridge::SyncDocumentVisibilityBehind(m_View.Document(), true);
}

// What changes only with the monster: its name, whether it is a boss, and a trail that starts over.
void TargetBar::ShowTarget(const CHARACTER& monster, float health)
{
    auto& binder = m_View.Binder();
    if (m_Name != monster.ID)
    {
        m_Name = monster.ID;
        SyncField(binder, &TargetBarRmlModel::name, "name", Rml::String(StringUtils::WideToNarrow(m_Name.c_str())));
    }

    const int number = static_cast<int>(monster.MonsterIndex);
    if (m_Key == monster.Key && m_MonsterNumber == number)
        return;
    m_Key = monster.Key;
    m_MonsterNumber = number;
    m_Trail.Reset(health);
    SyncField(binder, &TargetBarRmlModel::boss, "boss", IsBoss(number));
}

float TargetBar::SecondsSinceLastSync()
{
    const std::uint32_t now = ::timeGetTime();
    const std::uint32_t elapsed = now - m_LastSyncMs;
    m_LastSyncMs = now;
    return static_cast<float>(elapsed) / MillisecondsPerSecond;
}

void TargetBar::Hide()
{
    m_Key = NoTarget;
    UI::RmlBridge::SyncDocumentVisibility(m_View.Document(), false);
}

void TargetBar::Release()
{
    m_View.Release();
}
} // namespace UI::Hud
