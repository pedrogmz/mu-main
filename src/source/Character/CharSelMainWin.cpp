//*****************************************************************************
// File: CharSelMainWin.cpp
//*****************************************************************************

#include "stdafx.h"
#include "CharSelMainWin.h"
#include "Core/Input/Input.h"
#include "UI/Core/SceneUICoordinator.h"
#include "UI/Windows/SysMenuWin.h"
#include "Character/CharMakeWin.h"
#include "Character/CharacterManager.h"
#include "Character/ClassKeys.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Guild/GuildTypes.h"
#include "Engine/Object/ZzzOpenData.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Network/Server/ServerListManager.h"
#include "I18N/All.h"
#include "Core/Globals/_enum.h"

#include <algorithm>
#include <utility>

#include "Scenes/CharacterStage.h"
#include "Scenes/SceneCommon.h"

#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/RmlBridge/RmlClickSounds.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "Core/Utilities/StringUtils.h"
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>

extern unsigned int WindowWidth, WindowHeight;

namespace
{
    constexpr int kCharacterSlotCount = MAX_CHARACTERS_PER_ACCOUNT;
    constexpr int kWindowAlpha = 143;

    template <typename Predicate>
    bool AnyCharacter(Predicate&& predicate)
    {
        return std::any_of(
            CharactersClient,
            CharactersClient + kCharacterSlotCount,
            std::forward<Predicate>(predicate));
    }

    bool HasAccountBlockedCharacter()
    {
        return AnyCharacter([](const CHARACTER& character)
        {
            return character.Object.Live != 0
                && (character.CtlCode & CTLCODE_10ACCOUNT_BLOCKITEM);
        });
    }

    bool HasEmptyCharacterSlot()
    {
        return AnyCharacter([](const CHARACTER& character)
        {
            return character.Object.Live == 0;
        });
    }

    bool HasLiveCharacter()
    {
        return AnyCharacter([](const CHARACTER& character)
        {
            return character.Object.Live != 0;
        });
    }

    CHARACTER* GetSelectedCharacter()
    {
        if (SelectedHero < 0 || SelectedHero >= kCharacterSlotCount)
            return nullptr;
        return &CharactersClient[SelectedHero];
    }

    // The three windows a modal open over CHARACTER_SCENE can be -- see this window's own header
    // comment for why this window's own Update() must check this.
    bool IsCharacterSceneModalOpen()
    {
        return g_CharMakeWin.IsVisible() || g_MsgWin.IsVisible() || g_SysMenuWin.IsVisible();
    }
}

CCharSelMainWin g_CharSelMainWin;

namespace
{
// The legacy theme lays the bar out like the original (char_sel_main.rcss's scene-bar-scale rem and
// anchor line); the other themes in `dp` from the window's bottom edge.
UI::CharacterSelection::Layout ThemedLayout()
{
    const int screenWidth = static_cast<int>(WindowWidth);
    const int screenHeight = static_cast<int>(WindowHeight);
    if (UI::RmlBridge::ThemeUsesNativeTextSize())
        return UI::CharacterSelection::CalculateLayout(screenWidth, screenHeight);
    return UI::CharacterSelection::CalculateFixedAnchorLayout(screenWidth, screenHeight,
                                                              UI::Scaling::CompanionRatio(screenWidth, screenHeight));
}
} // namespace

CCharSelMainWin::CCharSelMainWin()
{
}

CCharSelMainWin::~CCharSelMainWin()
{
    Release();
}

void CCharSelMainWin::Create()
{
    Release();

    // WindowWidth/WindowHeight (ZzzOpenglUtil.cpp), not
    // CInput::Instance().GetScreenWidth()/GetScreenHeight() -- see LoginWin.cpp's
    // LoginUIScaleRatio() for why: a real, screenshot-confirmed bug traced back to CInput's own
    // copy of the screen size not reliably matching WindowWidth/WindowHeight (the exact values
    // RmlUiRuntime::OnResize() uses), fixed there and proactively fixed here too -- both the
    // layout dimensions and the ratio need the authoritative real window size, not just the ratio.
    const auto layout = ThemedLayout();

    m_asprBack[CSMW_SPR_DECO].Create(
        UI::CharacterSelection::NativeDecorationWidth,
        UI::CharacterSelection::NativeDecorationHeight,
        BITMAP_LOG_IN + 2);
    m_asprBack[CSMW_SPR_INFO].Create(
        layout.information.width, UI::CharacterSelection::NativeInformationHeight);
    m_asprBack[CSMW_SPR_INFO].SetColor(0, 0, 0);
    m_asprBack[CSMW_SPR_INFO].SetAlpha(kWindowAlpha);

    m_ptPos.x = m_ptPos.y = 0;
    m_Size.cx = m_Size.cy = 0;

    // Builds once; resizing only refreshes the native bookkeeping layout.
    // Before ApplyLayout() below: it pushes the computed rects into the document's elements, and
    // does nothing while there is no document.
    m_RmlView.Ensure();

    CSceneUICoordinator::Instance().GetNewStyleMng().AddUIObj(mu::ui::window::INTERFACE_CHAR_SEL_MAIN, this);

    ApplyLayout(layout);
    m_bAccountBlockItem = HasAccountBlockedCharacter();

    Show(false);
}

void CCharSelMainWin::BindRmlModel(Rml::DataModelConstructor& c, CharSelMainRmlModel& model)
{
    model.slots.resize(kCharacterSlotCount);

    auto slot = c.RegisterStruct<SlotEntry>();
    slot.RegisterMember("empty", &SlotEntry::empty);
    slot.RegisterMember("selected", &SlotEntry::selected);
    slot.RegisterMember("portrait", &SlotEntry::portrait);
    slot.RegisterMember("name", &SlotEntry::name);
    slot.RegisterMember("level", &SlotEntry::level);
    slot.RegisterMember("detail", &SlotEntry::detail);
    c.RegisterArray<std::vector<SlotEntry>>();

    c.Bind("slots", &model.slots);
    c.Bind("creating", &model.creating);
    c.Bind("turn_hidden", &model.turnHidden);
    c.Bind("list_title", &model.listTitle);
    c.Bind("enter_label", &model.enterLabel);
    c.Bind("create_label", &model.createLabel);
    c.Bind("menu_label", &model.menuLabel);
    c.Bind("connect_label", &model.connectLabel);
    c.Bind("delete_label", &model.deleteLabel);
    c.Bind("create_disabled", &model.createDisabled);
    c.Bind("connect_disabled", &model.connectDisabled);
    c.Bind("delete_disabled", &model.deleteDisabled);
    c.Bind("account_block_hidden", &model.accountBlockHidden);
    c.Bind("account_block_line1", &model.accountBlockLine1);
    c.Bind("account_block_line2", &model.accountBlockLine2);

    c.BindEventCallback("charsel_create_click",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { RmlClickCreate(); });
    c.BindEventCallback("charsel_menu_click",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { RmlClickMenu(); });
    c.BindEventCallback("charsel_connect_click",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { RmlClickConnect(); });
    c.BindEventCallback("charsel_delete_click",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { RmlClickDelete(); });
    c.BindEventCallback("charsel_select_slot",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            if (arguments.size() == 1)
                RmlSelectSlot(arguments[0].Get<int>(-1));
        });
    c.BindEventCallback("charsel_enter_slot",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            if (arguments.size() == 1)
                RmlEnterWithSlot(arguments[0].Get<int>(-1));
        });
    c.BindEventCallback("charsel_turn",
        [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            if (arguments.size() == 1)
                Scenes::CharacterStage::Turn(arguments[0].Get<int>(0));
        });
}

void CCharSelMainWin::RmlSelectSlot(int slot)
{
    if (slot < 0 || slot >= kCharacterSlotCount)
        return;

    if (CharactersClient[slot].Object.Live)
    {
        SelectedHero = slot;
        UpdateDisplay();
    }
    else
        RmlClickCreate();
}

void CCharSelMainWin::RmlEnterWithSlot(int slot)
{
    if (slot != SelectedHero)
        return;

    RmlClickConnect();
}

void CCharSelMainWin::PlayButtonClick(const char* id)
{
    if (Rml::ElementDocument* document = m_RmlView.Document())
        UI::RmlBridge::PlayClickSoundOf(document->GetElementById(id));
}

void CCharSelMainWin::OnRmlReloaded()
{
    // A theme with a character stage always has a character selected.
    UpdateDisplay();
    RefreshLayout();
}

void CCharSelMainWin::RefreshLayout()
{
    ApplyLayout(ThemedLayout());
}

void CCharSelMainWin::ApplyLayout(const UI::CharacterSelection::Layout& layout)
{
    m_Size.cx = layout.window.width;
    m_Size.cy = layout.window.height;
    m_ptPos.x = layout.window.x;
    m_ptPos.y = layout.window.y;

    m_asprBack[CSMW_SPR_DECO].SetSize(layout.decoration.width, layout.decoration.height);
    m_asprBack[CSMW_SPR_DECO].SetPosition(layout.decoration.x, layout.decoration.y);
    m_asprBack[CSMW_SPR_INFO].SetSize(layout.information.width, layout.information.height);
    m_asprBack[CSMW_SPR_INFO].SetPosition(layout.information.x, layout.information.y);

    // Deliberately does NOT push anything to the RmlUi elements: #panel and
    // every child position themselves via base.rcss's anchor-*/stretch-x utility classes with a
    // fixed `dp` size (char_sel_main.rcss) instead. `layout` above (now
    // CalculateFixedAnchorLayout(), not the old resolution-proportional CalculateLayout() --
    // see that function's own comment for why the switch was necessary, not just stylistic) still
    // feeds the legacy CSprite objects, which genuinely still need real screen-pixel rects for
    // their own hit-testing/UpdateMouseEvent() bookkeeping -- but those rects are now derived
    // from the SAME fixed-dp-anchor math as the RmlUi visuals, so the two stay pixel-for-pixel
    // aligned at every resolution and UI-scale setting instead of just at the historical
    // 800x600/100% case.
}

void CCharSelMainWin::Release()
{
    for (auto& sprite : m_asprBack)
        sprite.Release();

    // See CLoginMainWin::PreRelease()'s identical comment -- each migrated window's Release() is
    // called explicitly at every scene transition, not swept automatically by any shared list, and
    // this class has no base-class knowledge of m_RmlView.Document(), so without this it can keep rendering
    // into whatever scene comes next if this window happened to be open at the moment of
    // transition.
    m_RmlView.Hide();

    // Base-class visibility reset (same fix as CServerMsgWin::Release()/CMsgWin::Release()) -- this
    // is the screen the player is on right up until the transition instant, so IsVisible() is
    // essentially guaranteed true when this Release() runs; without resetting it, anything that
    // later checks this window's own IsVisible() during MAIN_SCENE would see a stale true.
    mu::ui::window::CObject::Show(false);
}

void CCharSelMainWin::SetPosition(int nXCoord, int nYCoord)
{
    const int deltaX = nXCoord - m_ptPos.x;
    const int deltaY = nYCoord - m_ptPos.y;
    m_ptPos.x = nXCoord;
    m_ptPos.y = nYCoord;

    for (auto& sprite : m_asprBack)
        sprite.SetPosition(sprite.GetXPos() + deltaX, sprite.GetYPos() + deltaY);

    // No RmlUi push here (an earlier version had one) -- see ApplyLayout()'s comment. #panel is
    // a fixed full-screen container now (char_sel_main.rcss), not something this window's own
    // screen position moves; the RmlUi visuals are positioned independently via anchor classes.
    // No call site currently moves this panel; the legacy CSprite delta-shift stays correct
    // since it was part of CWin's public contract before this migration.
}

void CCharSelMainWin::Show(bool bShow)
{
    mu::ui::window::CObject::Show(bShow);

    for (auto& sprite : m_asprBack)
        sprite.Show(bShow);

    if (m_RmlView.Document())
    {
        if (bShow) { SyncRmlModel(); m_RmlView.Document()->Show(); }
        else       m_RmlView.Document()->Hide();
    }
}

void CCharSelMainWin::UpdateDisplay()
{
    if (Scenes::CharacterStage::IsActive())
        Scenes::CharacterStage::SelectAnyCharacter();

    m_bCreateEnabled = HasEmptyCharacterSlot();

    const bool hasSelection = (SelectedHero > -1);
    m_bConnectEnabled = hasSelection;
    m_bDeleteEnabled = hasSelection;

    if (!HasLiveCharacter())
    {
        g_CharMakeWin.Show(true);
    }
}

bool CCharSelMainWin::UpdateMouseEvent()
{
    if (!IsVisible())
        return true;

    if (Scenes::CharacterStage::IsActive())
        return !UI::RmlBridge::IsPointerOver(m_RmlView.Document());

    // Was CWin::CursorInWin(WA_ALL) -- ported directly (see CServerSelWin's identical pattern).
    RECT rc;
    ::SetRect(&rc, m_ptPos.x, m_ptPos.y, m_ptPos.x + m_Size.cx, m_ptPos.y + m_Size.cy);
    if (::PtInRect(&rc, CInput::Instance().GetCursorPos()))
        return false;

    return true;
}

bool CCharSelMainWin::Update()
{
    if (!IsVisible())
        return true;

    // The actual fix for a real, reported bug -- see this class's header comment. Block click
    // processing entirely while a modal overlay is open, since the legacy CWin::m_bActive gate
    // this used to rely on for the same purpose doesn't reliably deactivate on a timely basis.
    if (IsCharacterSceneModalOpen())
        return true;

    if (m_bRmlConnectClicked)
    {
        m_bRmlConnectClicked = false;
        ::StartGame();
    }
    else if (m_bRmlMenuClicked)
    {
        m_bRmlMenuClicked = false;
        g_SysMenuWin.Show(true);
    }
    else if (m_bRmlCreateClicked)
    {
        m_bRmlCreateClicked = false;
        g_CharMakeWin.Show(true);
    }
    else if (m_bRmlDeleteClicked)
    {
        m_bRmlDeleteClicked = false;
        DeleteCharacter();
    }

    return true;
}

bool CCharSelMainWin::Render()
{
    // RmlUi's #panel now owns 100% of this bar's visuals (buttons, info-bar background, deco
    // flourish, account-block message) in every theme -- see this class's header comment. The
    // legacy CSprites stay alive purely for their geometry bookkeeping (UpdateMouseEvent()'s own
    // rect), never rendered; SyncRmlModel() is the only thing this override still needs to do.
    SyncRmlModel();
    return true;
}

void CCharSelMainWin::SyncRmlModel()
{
    if (!m_RmlView.Document()) return;

    // A character list that arrives while the scene is shown leaves no character selected.
    if (Scenes::CharacterStage::IsActive() && Scenes::CharacterStage::ShownSlot() < 0 && HasLiveCharacter())
        UpdateDisplay();

    auto syncBool = [this](bool CharSelMainRmlModel::* field, const char* boundName, bool value)
    {
        if (m_RmlView.GetModel().*field != value)
        {
            m_RmlView.GetModel().*field = value;
            m_RmlView.MarkDirty(boundName);
        }
    };
    syncBool(&CharSelMainRmlModel::createDisabled, "create_disabled", !m_bCreateEnabled);
    syncBool(&CharSelMainRmlModel::connectDisabled, "connect_disabled", !m_bConnectEnabled);
    syncBool(&CharSelMainRmlModel::deleteDisabled, "delete_disabled", !m_bDeleteEnabled);
    syncBool(&CharSelMainRmlModel::accountBlockHidden, "account_block_hidden", !m_bAccountBlockItem);

    syncBool(&CharSelMainRmlModel::creating, "creating", g_CharMakeWin.IsVisible());
    syncBool(&CharSelMainRmlModel::turnHidden, "turn_hidden", Scenes::CharacterStage::ShownSlot() < 0);

    SyncRmlLabels();
    if (Scenes::CharacterStage::IsActive())
        SyncSlots();
}

CCharSelMainWin::SlotEntry CCharSelMainWin::DescribeSlot(int slot)
{
    const CHARACTER& character = CharactersClient[slot];
    SlotEntry entry;
    entry.empty = character.Object.Live == 0;
    if (entry.empty)
    {
        entry.name = StringUtils::WideToNarrow(I18N::Game::CharacterStageCreate);
        entry.detail = StringUtils::WideToNarrow(I18N::Game::CharacterStageEmptySlot);
        return entry;
    }

    entry.selected = slot == SelectedHero;
    entry.portrait = UI::CharacterCreation::ClassKey(gCharacterManager.GetBaseClass(character.Class));
    entry.name = StringUtils::WideToNarrow(character.ID);
    entry.level = StringUtils::WideToNarrow(I18N::Game::Level) + " " + std::to_string(character.Level);
    entry.detail = StringUtils::WideToNarrow(gCharacterManager.GetCharacterClassText(character.Class));
    return entry;
}

void CCharSelMainWin::SyncSlots()
{
    auto& slots = m_RmlView.GetModel().slots;
    bool isDirty = false;
    for (int slot = 0; slot < kCharacterSlotCount; ++slot)
    {
        SlotEntry entry = DescribeSlot(slot);
        if (slots[slot] == entry)
            continue;
        slots[slot] = std::move(entry);
        isDirty = true;
    }
    if (isDirty)
        m_RmlView.MarkDirty("slots");
}

void CCharSelMainWin::SyncRmlLabels()
{
    auto syncLabel = [this](Rml::String CharSelMainRmlModel::* field, const char* boundName, const wchar_t* text)
    {
        const std::string utf8 = StringUtils::WideToNarrow(text);
        if (m_RmlView.GetModel().*field != utf8)
        {
            m_RmlView.GetModel().*field = utf8;
            m_RmlView.MarkDirty(boundName);
        }
    };
    syncLabel(&CharSelMainRmlModel::listTitle, "list_title", I18N::Game::CharacterStageTitle);
    syncLabel(&CharSelMainRmlModel::enterLabel, "enter_label", I18N::Game::CharacterStageEnter);
    syncLabel(&CharSelMainRmlModel::createLabel, "create_label", I18N::Game::Create);
    syncLabel(&CharSelMainRmlModel::menuLabel, "menu_label", I18N::Game::Menu);
    syncLabel(&CharSelMainRmlModel::connectLabel, "connect_label", I18N::Game::Connect);
    syncLabel(&CharSelMainRmlModel::deleteLabel, "delete_label", I18N::Game::Delete);
    syncLabel(&CharSelMainRmlModel::accountBlockLine1, "account_block_line1", I18N::Game::ThisAccountIsItemBlocked);
    syncLabel(&CharSelMainRmlModel::accountBlockLine2, "account_block_line2", I18N::Game::PleaseCheckOnHttpMuonlineWebzenComSite);
}

void CCharSelMainWin::DeleteCharacter()
{
    CHARACTER* selected = GetSelectedCharacter();
    if (selected == nullptr)
        return;

    CSceneUICoordinator& uiManager = CSceneUICoordinator::Instance();

    if (selected->GuildStatus != G_NONE)
    {
        uiManager.PopUpMsgWin(MESSAGE_DELETE_CHARACTER_GUILDWARNING);
    }
    else if (selected->CtlCode & (CTLCODE_02BLOCKITEM | CTLCODE_10ACCOUNT_BLOCKITEM))
    {
        uiManager.PopUpMsgWin(MESSAGE_DELETE_CHARACTER_ID_BLOCK);
    }
    else
    {
        uiManager.PopUpMsgWin(MESSAGE_DELETE_CHARACTER_CONFIRM);
    }
}
