//*****************************************************************************
// File: CharMakeWin.cpp
//*****************************************************************************

#include "stdafx.h"
#include "CharMakeWin.h"
#include "Core/Input/Input.h"
#include "UI/Core/SceneUICoordinator.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Network/Server/WSclient.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Camera/CameraProjection.h"
#include "Engine/Object/CharacterAttachments.h"
#include "Audio/DSPlaySound.h"
#include "Engine/AI/ZzzAI.h"
#include "Scenes/CharacterStage.h"
#include "Scenes/SceneCore.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Windows/SysMenuWin.h"
#include "I18N/All.h"
#include "Core/Globals/_enum.h"

#include "App/Platform/Windows/Local.h"
#include "CharacterManager.h"
#include "CharacterCreationUnlock.h"
#include "ClassStartStats.h"
#include "ClassKeys.h"
#include "ClassStep.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cwchar>
#include <iterator>
#include <string>

#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "UI/Scaling/UITransform.h"
#include "Core/Utilities/StringUtils.h"
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/Event.h>
#include <RmlUi/Core/Property.h>

namespace
{
    constexpr std::size_t kMinCharacterNameLength = 4;

    struct CreatableClass
    {
        CLASS_TYPE classType;
        const wchar_t* const* name;
        const wchar_t* const* description;
    };

    // The classes the window offers, in the order of its job buttons.
    const CreatableClass kCreatableClasses[] = {
        {CLASS_WIZARD, &I18N::Game::DarkWizard, &I18N::Game::KingdomOfWizardsDescendantOfArka},
        {CLASS_KNIGHT, &I18N::Game::DarkKnight, &I18N::Game::KingdomOfKnightsDescendantOfLorencia},
        {CLASS_ELF, &I18N::Game::Elf, &I18N::Game::KingdomOfElvesDescendantsOfNoria},
        {CLASS_DARK, &I18N::Game::MagicGladiator, &I18N::Game::ComplexCharacterThatHasACharacteristics},
        {CLASS_DARK_LORD, &I18N::Game::DarkLord, &I18N::Game::CharismaticCharacterThatCanCommandThe},
        {CLASS_SUMMONER, &I18N::Game::Summoner, &I18N::Game::StrongMentalityAndExcellentInsightCreates},
        {CLASS_RAGEFIGHTER, &I18N::Game::RageFighter, &I18N::Game::LegitimateBearersOfTheKarutanRoyal},
        {CLASS_GROWLANCER, &I18N::Game::GrowLancer, &I18N::Game::GrowLancerDescription},
        {CLASS_RUNEWIZARD, &I18N::Game::RuneWizard, &I18N::Game::RuneWizardDescription},
        {CLASS_ILLUSIONKNIGHT, &I18N::Game::IllusionKnight, &I18N::Game::IllusionKnightDescription},
    };
    static_assert(sizeof(kCreatableClasses) / sizeof(kCreatableClasses[0]) == CCharMakeWin::kJobCount,
                  "one job button per creatable class");

    // The job button index of a creatable class; 0 for any other class.
    int GetJobIndex(CLASS_TYPE classType)
    {
        const auto it = std::find_if(std::begin(kCreatableClasses), std::end(kCreatableClasses),
                                     [classType](const CreatableClass& entry) { return entry.classType == classType; });
        return (it != std::end(kCreatableClasses)) ? static_cast<int>(std::distance(std::begin(kCreatableClasses), it))
                                                   : 0;
    }

    const CreatableClass& GetCreatableClass(CLASS_TYPE classType)
    {
        return kCreatableClasses[GetJobIndex(classType)];
    }

    // A class's name (its job button and, while selected, the description title) in the current language.
    const wchar_t* GetJobName(CLASS_TYPE classType)
    {
        return *GetCreatableClass(classType).name;
    }

    // A creatable class's description in the current language.
    const wchar_t* GetJobDescription(CLASS_TYPE classType)
    {
        return *GetCreatableClass(classType).description;
    }

    GameLogic::CharacterCreation::ClassAvailability GetClassAvailability(CLASS_TYPE classType)
    {
        return GameLogic::CharacterCreation::GetAvailability(
            classType, gCharacterManager.ChangeClientClassTypeToServerClassType(classType),
            g_CharCardEnable.unlockFlags, g_CharCardEnable.creatableClasses);
    }

    // Why a class can't be created: "Requires level 220", or "Not available" for one the server has closed.
    // A class that is locked without a known level has no other way to be unlocked that the client could name.
    std::string GetRequirementText(CLASS_TYPE classType)
    {
        const auto availability = GetClassAvailability(classType);
        if (availability.state == GameLogic::CharacterCreation::ClassState::Unavailable ||
            availability.requiredLevel <= 0)
            return StringUtils::WideToNarrow(I18N::Game::CharacterStageUnavailable);

        constexpr std::size_t kMaxTextLength = 128;
        wchar_t text[kMaxTextLength];
        mu_swprintf_s(text, I18N::Game::CharacterStageRequiresLevel, availability.requiredLevel);
        return StringUtils::WideToNarrow(text);
    }

    constexpr int kStatLineSpacing = 17;
    constexpr int kStatYOffset = 10;
    constexpr int kStatValueOffset = 54;
    constexpr int kStatTextOffsetX = 22;
    constexpr int kDarkLordStatHeight = 96;
    constexpr int kDefaultStatHeight = 80;
    constexpr const wchar_t* kDarkLordLeadershipStatValue = L"25";

    // The dialog's size at the original's scale (char_make.rcss).
    constexpr int kPanelWidth = 454;
    constexpr int kPanelHeight = 406;
    // A themed document with this class is laid out in rem, one rem per original pixel, and grows
    // with the dialog's scale; a theme without it (classic) sizes itself.
    constexpr const char* kSceneDialogScaleClass = "scene-dialog-scale";
    constexpr int kDescSpriteOffsetY = 355;
    constexpr int kStatSpriteOffsetY = 24;
    constexpr int kDescriptionTextOffsetX = 10;
    constexpr int kDescriptionTextOffsetY = 12;
    constexpr int kDescriptionLineSpacing = 19;

    struct ClassRenderParameters
    {
        bool overrideAngle;
        float angleX;
        float angleY;
        float angleZ;
        float scale;
        float positionOffsetX;
        float positionOffsetZ;
    };

    constexpr ClassRenderParameters GetRenderParameters(CLASS_TYPE classType)
    {
        switch (classType)
        {
        case CLASS_KNIGHT:
            return { true, 0.0f, 0.0f, -12.0f, 6.05f, 0.0f, 0.0f };
        case CLASS_WIZARD:
            return { true, 0.0f, 0.0f, -40.0f, 5.9f, 0.0f, 0.0f };
        case CLASS_ELF:
            return { true, 8.0f, 0.0f, 5.0f, 9.1f, 4.8f, 0.0f };
        case CLASS_DARK:
            return { true, 8.0f, 0.0f, -13.0f, 6.0f, 0.0f, 1.8f };
        case CLASS_DARK_LORD:
            return { true, 8.0f, 0.0f, -18.0f, 6.0f, 0.0f, 0.0f };
        case CLASS_SUMMONER:
            return { true, 2.0f, 0.0f, 2.0f, 9.1f, 4.8f, 4.0f };
        case CLASS_RAGEFIGHTER:
            return { false, 0.0f, 0.0f, 0.0f, 6.0f, 9.8f, -7.5f };
        default:
            return { false, 0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 0.0f };
        }
    }

    // Character-name length cap, the same limit the native CUITextInputBox was configured with
    // (textLimit = 10). Set on the <input> from ApplyNameLimit() rather than written into each
    // theme's .rml, and reused when copying into the legacy InputText[0] buffer.
    constexpr int kCharNameMaxLength = 10;
}

void MoveCharacterCamera(vec3_t Origin, vec3_t Position, vec3_t Angle);

CCharMakeWin g_CharMakeWin;

CCharMakeWin::CCharMakeWin()
{
    Engine::Object::Attachments::Track(&CharacterView);
}

CCharMakeWin::~CCharMakeWin()
{
    Engine::Object::Attachments::Untrack(&CharacterView);
    Release();
}

void CCharMakeWin::Create()
{
    Release();

    m_asprBack[CMW_SPR_STAT].Create(108, 80);

    m_asprBack[CMW_SPR_DESC].Create(454, 51);

    for (int spriteIndex = CMW_SPR_STAT; spriteIndex < CMW_SPR_MAX; ++spriteIndex)
    {
        m_asprBack[spriteIndex].SetAlpha(143);
        m_asprBack[spriteIndex].SetColor(0, 0, 0);
    }

    std::fill(&m_aszJobDesc[0][0],
        &m_aszJobDesc[0][0] + (CMW_DESC_LINE_MAX * CMW_DESC_ROW_MAX), L'\0');
    m_nDescLine = 0;
    m_LastDescription = nullptr;

    m_nSelJob = CLASS_KNIGHT;
    m_aJobState[GetJobIndex(m_nSelJob)].checked = true;

    // Builds once; Create() re-runs on resolution change.
    m_RmlView.Ensure();

    CSceneUICoordinator::Instance().GetNewStyleMng().AddUIObj(mu::ui::window::INTERFACE_CHAR_MAKE, this);

    UpdateDisplay();
    Show(false);
}

void CCharMakeWin::BindRmlModel(Rml::DataModelConstructor& c, CharMakeRmlModel& model)
{
    model.jobs.resize(kJobCount);
    for (int i = 0; i < kJobCount; ++i)
    {
        // Each theme's char_make.rcss places the button matching [job=<key>].
        model.jobs[i].key = UI::CharacterCreation::ClassKey(kCreatableClasses[i].classType);
    }

    // RegisterStruct()/RegisterArray() run against this Create() call's own
    // Rml::DataTypeRegister (RmlModelBinder.h), not one shared across calls -- so this
    // must re-run in full every time this registration function runs, including on a theme
    // switch; a guard skipping it on a later call would register nothing on
    // that call's (fresh, otherwise-empty) register and break the c.Bind() below.
    auto job = c.RegisterStruct<JobButtonEntry>();
    job.RegisterMember("key", &JobButtonEntry::key);
    job.RegisterMember("checked", &JobButtonEntry::checked);
    job.RegisterMember("disabled", &JobButtonEntry::disabled);
    job.RegisterMember("label", &JobButtonEntry::label);
    job.RegisterMember("requirement", &JobButtonEntry::requirement);
    c.RegisterArray<std::vector<JobButtonEntry>>();

    c.Bind("jobs", &model.jobs);
    c.Bind("job_previous", &model.jobPrevious);
    c.Bind("job_next", &model.jobNext);
    c.Bind("dark_lord_extra", &model.darkLordExtra);
    c.Bind("stat_label0", &model.statLabel0);
    c.Bind("stat_label1", &model.statLabel1);
    c.Bind("stat_label2", &model.statLabel2);
    c.Bind("stat_label3", &model.statLabel3);
    c.Bind("stat_label4", &model.statLabel4);
    c.Bind("stat_value0", &model.statValue0);
    c.Bind("stat_value1", &model.statValue1);
    c.Bind("stat_value2", &model.statValue2);
    c.Bind("stat_value3", &model.statValue3);
    c.Bind("desc_title", &model.descTitle);
    c.Bind("desc_line1", &model.descLine1);
    c.Bind("desc_line2", &model.descLine2);
    c.Bind("ok_label", &model.okLabel);
    c.Bind("cancel_label", &model.cancelLabel);
    c.Bind("char_name", &model.charName);
    c.Bind("name_label", &model.nameLabel);
    c.Bind("description", &model.description);
    c.Bind("class_locked", &model.classLocked);
    c.Bind("create_disabled", &model.createDisabled);
    c.Bind("list_title", &model.listTitle);
    c.Bind("name_title", &model.nameTitle);
    c.Bind("name_hint", &model.nameHint);
    c.Bind("create_label", &model.createLabel);
    c.Bind("back_label", &model.backLabel);
    c.Bind("menu_label", &model.menuLabel);
    c.Bind("class_label", &model.classLabel);
    c.Bind("attributes_label", &model.attributesLabel);

    c.BindEventCallback("charmake_select_job",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            if (arguments.size() == 1)
                RmlClickJob(arguments[0].Get<int>(-1));
        });
    c.BindEventCallback("charmake_ok_click",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { RmlClickOk(); });
    c.BindEventCallback("charmake_cancel_click",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { RmlClickCancel(); });
    c.BindEventCallback("charmake_menu_click",
        [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { g_SysMenuWin.Show(true); });
    c.BindEventCallback("charmake_turn",
        [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            if (arguments.size() == 1)
                Scenes::CharacterStage::Turn(arguments[0].Get<int>(0));
        });
}

void CCharMakeWin::OnRmlReloaded()
{
    // Another theme may size the dialog differently: centred again for its own size.
    RefreshLayout();
    SyncClassPreview();
    UpdateDisplay();
}

// Caps the <input>'s own edit buffer at the same limit the native CUITextInputBox was configured
// with. Set from here rather than written into each theme's .rml so it can't drift per theme.
void CCharMakeWin::ApplyNameLimit()
{
    if (!m_RmlView.Document()) return;

    if (Rml::Element* field = m_RmlView.Document()->GetElementById("char_name"))
        field->SetAttribute("maxlength", kCharNameMaxLength);
}

void CCharMakeWin::Release()
{
    for (int i = 0; i < CMW_SPR_MAX; ++i)
        m_asprBack[i].Release();

    // See CLoginMainWin::PreRelease()'s identical comment.
    m_RmlView.Hide();
    Scenes::CharacterStage::HideClassPreview();

    // Base-class visibility reset, NOT the full CCharMakeWin::Show(false) override -- that override
    // touches this window's RmlUi model/document, which aren't guaranteed built the first time this
    // runs (CreateLoginScene() calls Release() on every window up front, including this one, even though
    // it only ever Create()s/Shows this window later, in CreateCharacterScene()). Every other
    // window's Create() ends with an unconditional Show(false) (see CCreditWin::Create()'s own
    // comment on this), which is what normally keeps CObject's IsVisible() correct before the first
    // real Show(true) -- but this window's Create() never even runs during the login scene, so
    // without this its CObject-level m_bRender default (true, from the constructor) stood
    // uncorrected, and IsVisible() reported true. CSceneUICoordinator::Update()'s ESC-opens-
    // system-menu check reads exactly this window's IsVisible() while on the login scene, so a
    // fresh process's first ESC press there fell through as if this dialog were covering the
    // screen, never opening the system menu.
    mu::ui::window::CObject::Show(false);
}

void CCharMakeWin::RefreshLayout()
{
    float scale = 1.0f;
    Rml::ElementDocument* document = m_RmlView.Document();
    if (document && document->IsClassSet(kSceneDialogScaleClass))
    {
        scale = UI::Scaling::SceneDialogScale(static_cast<int>(WindowWidth), static_cast<int>(WindowHeight),
                                              static_cast<float>(kPanelWidth), static_cast<float>(kPanelHeight));
        document->SetProperty(Rml::PropertyId::FontSize, Rml::Property(scale, Rml::Unit::PX));
    }
    const int width = static_cast<int>(std::lround(kPanelWidth * scale));
    const int height = static_cast<int>(std::lround(kPanelHeight * scale));
    SetPosition((static_cast<int>(WindowWidth) - width) / 2, (static_cast<int>(WindowHeight) - height) / 2);
}

void CCharMakeWin::SetPosition(int nXCoord, int nYCoord)
{
    m_nOriginX = nXCoord;
    m_nOriginY = nYCoord;

    const int baseX = nXCoord + 346;
    m_asprBack[CMW_SPR_STAT].SetPosition(baseX, nYCoord + kStatSpriteOffsetY);

    m_asprBack[CMW_SPR_DESC].SetPosition(nXCoord, nYCoord + kDescSpriteOffsetY);

    // RmlUi panel: only its own screen origin is still pushed here (genuine placement, same
    // carve-out as every other migrated window) -- width/height and every static child position
    // (stat_panel/desc_panel/input_frame/btn_ok/btn_cancel) moved to char_make.rcss (both themes),
    // since none of those five ever actually varies at runtime. Their size is rem, set by
    // RefreshLayout(); the preview's render target takes #preview's own size.
    if (m_RmlView.Document())
    {
        if (Rml::Element* panel = m_RmlView.Document()->GetElementById("panel"))
        {
            panel->SetProperty("left", std::to_string(nXCoord) + "px");
            panel->SetProperty("top", std::to_string(nYCoord) + "px");
        }
    }
}

void CCharMakeWin::Show(bool bShow)
{
    mu::ui::window::CObject::Show(bShow);

    m_PreviewTarget.SetEnabled(bShow);

    for (int i = 0; i < CMW_SPR_MAX; ++i)
        m_asprBack[i].Show(bShow);

    if (bShow)
    {
        InputTextWidth = 73;
        ClearInput();
        InputEnable = true;
        InputNumber = 1;
        InputTextMax[0] = MAX_USERNAME_SIZE;

        // The name field is a stock RmlUi <input> now (char_make.rml). It starts empty on every
        // open, and focus comes from its own autofocus attribute via m_RmlView.Document()->Show() below --
        // no explicit Configure()/GiveFocus() pair, and no native widget to position or hide.
        m_RmlView.GetModel().charName.clear();
        m_RmlView.MarkDirty("char_name");
    }
    SyncClassPreview();

    if (m_RmlView.Document())
    {
        if (bShow) { SyncRmlModel(); m_RmlView.Document()->Show(); }
        else       m_RmlView.Document()->Hide();
    }
}

void CCharMakeWin::UpdateJobAvailability()
{
    for (int jobIndex = 0; jobIndex < kJobCount; ++jobIndex)
    {
        m_aJobState[jobIndex].enabled = GetClassAvailability(kCreatableClasses[jobIndex].classType).state ==
                                        GameLogic::CharacterCreation::ClassState::Open;
    }
}

void CCharMakeWin::UpdateDisplay()
{
    UpdateJobAvailability();

    const bool isDarkLord = (m_nSelJob == CLASS_DARK_LORD);
    m_asprBack[CMW_SPR_STAT].SetSize(0, isDarkLord ? kDarkLordStatHeight : kDefaultStatHeight, Y);

    SyncDescription();

    SelectCreateCharacter();
}

void CCharMakeWin::SyncClassPreview()
{
    if (IsVisible() && Scenes::CharacterStage::IsActive())
        Scenes::CharacterStage::ShowClassPreview(m_nSelJob);
    else
        Scenes::CharacterStage::HideClassPreview();
}

void CCharMakeWin::RmlClickJob(int jobIndex)
{
    if (jobIndex < 0 || jobIndex >= kJobCount)
        return;
    // On a character stage a locked class can be looked at; RequestCreateCharacter() refuses it.
    if (!m_aJobState[jobIndex].enabled && !Scenes::CharacterStage::IsActive())
        return;
    SelectJob(jobIndex);
}

void CCharMakeWin::SelectJob(int jobIndex)
{
    for (auto& state : m_aJobState)
        state.checked = false;
    m_aJobState[jobIndex].checked = true;

    const CLASS_TYPE classType = kCreatableClasses[jobIndex].classType;
    if (m_nSelJob != classType)
    {
        m_nSelJob = classType;
        UpdateDisplay();
        SyncClassPreview();
    }
}

void CCharMakeWin::SubmitCreateCharacter()
{
    RequestCreateCharacter();
}

void CCharMakeWin::CloseDialog()
{
    Show(false);
}

bool CCharMakeWin::IsSystemMenuTakingKeys()
{
    const bool wereOptionsOpen = m_bOptionsOpen;
    m_bOptionsOpen = g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_OPTION);
    return g_SysMenuWin.IsVisible() || CSceneUICoordinator::Instance().WasSysMenuToggledByEscThisFrame() ||
           m_bOptionsOpen || wereOptionsOpen;
}

bool CCharMakeWin::Update()
{
    if (!IsVisible())
        return true;

    // A CMsgWin validation-error dialog (name too short/invalid/special) can be shown on top of
    // this one without hiding it first (see GetLayerDepth()'s own comment) -- skip this window's
    // own click/key consequences while that's up, same reasoning as CCharSelMainWin's modal gate.
    // The system menu and its options open over this window on a character stage; the Esc that closes them is
    // not for this window.
    if (!g_MsgWin.IsVisible() && !IsSystemMenuTakingKeys())
    {
        if (CInput::Instance().IsKeyDown(VK_RETURN))
        {
            ::PlayBuffer(SOUND_CLICK01);
            RequestCreateCharacter();
        }
        else if (CInput::Instance().IsKeyDown(VK_ESCAPE))
        {
            ::PlayBuffer(SOUND_CLICK01);
            Show(false);
        }
    }

    UpdateCreateCharacter();

    return true;
}

void CCharMakeWin::RequestCreateCharacter()
{
    if (!m_aJobState[GetJobIndex(m_nSelJob)].enabled)
        return;

    // Hand the RmlUi-owned value to the legacy buffer the validation/submit path below still reads,
    // so CheckSpecialText()/SendCreateCharacter() keep their existing contract.
    const std::wstring typedName = StringUtils::NarrowToWide(m_RmlView.GetModel().charName);
    wcsncpy(InputText[0], typedName.c_str(), kCharNameMaxLength);
    InputText[0][kCharNameMaxLength] = L'\0';

    CSceneUICoordinator& rUIMng = CSceneUICoordinator::Instance();

    const std::wstring characterName = InputText[0];

    // todo: check with regex from server
    if (characterName.length() < kMinCharacterNameLength)
        rUIMng.PopUpMsgWin(MESSAGE_MIN_LENGTH);
    else if (::CheckName())
        rUIMng.PopUpMsgWin(MESSAGE_ID_SPACE_ERROR);
    else if (CheckSpecialText(InputText[0]))
        rUIMng.PopUpMsgWin(MESSAGE_SPECIAL_NAME);
    else
    {
        const SERVER_CLASS_TYPE serverClass =
            gCharacterManager.ChangeClientClassTypeToServerClassType(CharacterView.Class);
        const auto classByte = static_cast<CharacterClassNumber>(serverClass + CharacterView.Skin);
        CurrentProtocolState = REQUEST_CREATE_CHARACTER;
        SocketClient->ToGameServer()->SendCreateCharacter(MU_C16(InputText[0]), classByte);
        //SendRequestCreateCharacter(InputText[0], CharacterView.Class, CharacterView.Skin);
        Show(false);
        rUIMng.PopUpMsgWin(MESSAGE_WAIT);
    }
}

bool CCharMakeWin::Render()
{
    SyncPreview();

    // All 2D chrome (job buttons, stat/description panels, input frame, name field, OK/Cancel) now
    // renders via the RmlUi overlay -- see char_make.rml/.rcss. SyncRmlModel() is the only thing
    // this override still needs to do; the name field is a stock <input> in that same document, so
    // there's no native text left to draw after RmlUi (the post-RmlUi RenderTextOnTop() seam this
    // window used to need is gone -- CLoginWin/CMsgWin still use it for their own native fields).
    SyncRmlModel();
    return true;
}

void CCharMakeWin::SyncRmlModel()
{
    if (!m_RmlView.Document()) return;

    UpdateJobAvailability();
    SyncJobButtons();
    SyncDescription();

    auto& model = m_RmlView.GetModel();
    const bool isDarkLord = (m_nSelJob == CLASS_DARK_LORD);
    if (model.darkLordExtra != isDarkLord)
    {
        model.darkLordExtra = isDarkLord;
        m_RmlView.MarkDirty("dark_lord_extra");
    }

    auto syncLabel = [this](Rml::String CharMakeRmlModel::* field, const char* boundName, const wchar_t* text)
    {
        const std::string utf8 = StringUtils::WideToNarrow(text);
        if (m_RmlView.GetModel().*field != utf8)
        {
            m_RmlView.GetModel().*field = utf8;
            m_RmlView.MarkDirty(boundName);
        }
    };
    syncLabel(&CharMakeRmlModel::statLabel0, "stat_label0", I18N::Game::Strength);
    syncLabel(&CharMakeRmlModel::statLabel1, "stat_label1", I18N::Game::Agility);
    syncLabel(&CharMakeRmlModel::statLabel2, "stat_label2", I18N::Game::Vitality);
    syncLabel(&CharMakeRmlModel::statLabel3, "stat_label3", I18N::Game::Energy);
    syncLabel(&CharMakeRmlModel::statLabel4, "stat_label4", I18N::Game::Command);

    const GameLogic::Characters::StartStats stats = GameLogic::Characters::GetStartStats(m_nSelJob);
    syncLabel(&CharMakeRmlModel::statValue0, "stat_value0", std::to_wstring(stats.strength).c_str());
    syncLabel(&CharMakeRmlModel::statValue1, "stat_value1", std::to_wstring(stats.agility).c_str());
    syncLabel(&CharMakeRmlModel::statValue2, "stat_value2", std::to_wstring(stats.vitality).c_str());
    syncLabel(&CharMakeRmlModel::statValue3, "stat_value3", std::to_wstring(stats.energy).c_str());
    // The Dark Lord leadership row's value is a fixed constant in the original (not one of the
    // values above) -- reproduced as-is, gated by dark_lord_extra above rather than a live
    // 5th stats row.

    // Same I18N lookup table used to build jobs[i].label (see SyncJobButtons()) -- the selected
    // class's own name, for the modern theme's description-panel title (legacy hides it).
    syncLabel(&CharMakeRmlModel::descTitle, "desc_title", GetJobName(m_nSelJob));
    syncLabel(&CharMakeRmlModel::descLine1, "desc_line1", m_nDescLine > 0 ? m_aszJobDesc[0] : L"");
    syncLabel(&CharMakeRmlModel::descLine2, "desc_line2", m_nDescLine > 1 ? m_aszJobDesc[1] : L"");

    SyncStageTexts();

    syncLabel(&CharMakeRmlModel::nameLabel, "name_label", I18N::Game::Name);
    syncLabel(&CharMakeRmlModel::classLabel, "class_label", I18N::Game::Class);
    syncLabel(&CharMakeRmlModel::attributesLabel, "attributes_label", I18N::Game::BaseAttributes);
    syncLabel(&CharMakeRmlModel::okLabel, "ok_label", I18N::Game::OK);
    syncLabel(&CharMakeRmlModel::cancelLabel, "cancel_label", I18N::Game::Cancel);
}

void CCharMakeWin::SyncStageTexts()
{
    if (!Scenes::CharacterStage::IsActive())
        return;

    auto& model = m_RmlView.GetModel();
    auto sync = [this](auto& field, const char* boundName, auto value)
    {
        if (field == value)
            return;
        field = std::move(value);
        m_RmlView.MarkDirty(boundName);
    };
    const bool isLocked = !m_aJobState[GetJobIndex(m_nSelJob)].enabled;
    const bool isNameLongEnough = StringUtils::NarrowToWide(model.charName).length() >= kMinCharacterNameLength;
    sync(model.classLocked, "class_locked", isLocked);
    sync(model.createDisabled, "create_disabled", isLocked || !isNameLongEnough);

    sync(model.description, "description", StringUtils::WideToNarrow(GetJobDescription(m_nSelJob)));
    sync(model.nameHint, "name_hint",
         isLocked ? GetRequirementText(m_nSelJob) : StringUtils::WideToNarrow(I18N::Game::CharacterStageNameHint));
    sync(model.listTitle, "list_title", StringUtils::WideToNarrow(I18N::Game::CharacterStageChooseClass));
    sync(model.nameTitle, "name_title", StringUtils::WideToNarrow(I18N::Game::CharacterStageName));
    sync(model.createLabel, "create_label", StringUtils::WideToNarrow(I18N::Game::Create));
    sync(model.backLabel, "back_label", StringUtils::WideToNarrow(I18N::Game::Back));
    sync(model.menuLabel, "menu_label", StringUtils::WideToNarrow(I18N::Game::Menu));
}

void CCharMakeWin::SyncDescription()
{
    const wchar_t* description = GetJobDescription(m_nSelJob);
    if (description == m_LastDescription)
        return;

    m_LastDescription = description;
    m_nDescLine = ::SeparateTextIntoLines(description, m_aszJobDesc[0], CMW_DESC_LINE_MAX, CMW_DESC_ROW_MAX);
}

void CCharMakeWin::SyncJobButtons()
{
    auto& model = m_RmlView.GetModel();
    auto& jobs = model.jobs;
    bool jobsDirty = false;
    std::array<bool, kJobCount> enabled{};
    for (int jobIndex = 0; jobIndex < kJobCount; ++jobIndex)
    {
        JobButtonEntry& entry = jobs[jobIndex];
        const bool checked = m_aJobState[jobIndex].checked;
        const bool disabled = !m_aJobState[jobIndex].enabled;
        if (entry.checked != checked)
        {
            entry.checked = checked;
            jobsDirty = true;
        }
        if (entry.disabled != disabled)
        {
            entry.disabled = disabled;
            jobsDirty = true;
        }
        enabled[jobIndex] = !disabled;

        Rml::String requirement = disabled ? GetRequirementText(kCreatableClasses[jobIndex].classType) : Rml::String();
        if (entry.requirement != requirement)
        {
            entry.requirement = std::move(requirement);
            jobsDirty = true;
        }

        const std::string label = StringUtils::WideToNarrow(*kCreatableClasses[jobIndex].name);
        if (entry.label != label)
        {
            entry.label = label;
            jobsDirty = true;
        }
    }
    if (jobsDirty)
        m_RmlView.MarkDirty("jobs");

    const int selectedJob = GetJobIndex(m_nSelJob);
    const int jobPrevious = UI::CharacterCreation::StepToEnabledClass(enabled, selectedJob, -1);
    const int jobNext = UI::CharacterCreation::StepToEnabledClass(enabled, selectedJob, +1);
    if (model.jobPrevious != jobPrevious)
    {
        model.jobPrevious = jobPrevious;
        m_RmlView.MarkDirty("job_previous");
    }
    if (model.jobNext != jobNext)
    {
        model.jobNext = jobNext;
        m_RmlView.MarkDirty("job_next");
    }
}

void CCharMakeWin::SelectCreateCharacter()
{
    CharacterView.Class = m_nSelJob;
    // One face model per base class; a class of a later season without its own face file shares its stand-in's.
    const int faceSlot = static_cast<int>(MODEL_FACE) + gCharacterManager.GetItemClassColumn(CharacterView.Class);
    CreateCharacterPointer(&CharacterView, faceSlot, 0, 0);
    CharacterView.Object.Kind = 0;
    SetAction(&CharacterView.Object, 1);
}

void CCharMakeWin::UpdateCreateCharacter()
{
    OBJECT* o = &CharacterView.Object;
    if (!CharacterAnimation(&CharacterView, o))
        SetAction(o, 0);

    const ClassRenderParameters params =
        GetRenderParameters(gCharacterManager.GetModelStandInClass(CharacterView.Class));
    Vector(1.0f, 1.0f, 1.0f, o->Light);
    if (params.overrideAngle)
        Vector(params.angleX, params.angleY, params.angleZ, o->Angle);
    o->Scale = params.scale;
    UpdatePreviewCharacter(&CharacterView);
}

void CCharMakeWin::SyncPreview()
{
    Rml::ElementDocument* document = m_RmlView.Document();
    Rml::Element* preview = document ? document->GetElementById("preview") : nullptr;
    if (!preview)
        return;

    // The image's own box in RmlUi pixels, which are physical ones: drawn at the size it is shown.
    const auto size = preview->GetBox().GetSize(Rml::BoxArea::Content);
    m_PreviewTarget.Resize(static_cast<std::uint32_t>(std::lround(size.x)),
                           static_cast<std::uint32_t>(std::lround(size.y)));

    // An <img> without a texture still draws its quad, untextured: invisible until the first frame,
    // but still laid out, since the target takes its size from the box.
    const Rml::String& source = m_PreviewTarget.Source();
    preview->SetClass("awaiting-frame", source.empty());
    if (!source.empty() && preview->GetAttribute<Rml::String>("src", "") != source)
        preview->SetAttribute("src", source);
}

void CCharMakeWin::RenderPreviewInto(std::uint32_t width, std::uint32_t height)
{
    if (height == 0)
        return;

    // The scene camera is moved to frame the preview, and given back afterwards.
    const CameraState sceneCamera = g_Camera;

    const OBJECT* o = &CharacterView.Object;
    vec3_t Position, Angle;

    // The class's offset in the frame moves the camera the other way, so the character stays where it stands.
    const ClassRenderParameters params =
        GetRenderParameters(gCharacterManager.GetModelStandInClass(CharacterView.Class));
    vec3_t framed;
    Vector(o->Position[0] - params.positionOffsetX, o->Position[1], o->Position[2] - params.positionOffsetZ, framed);
    Vector(10, -500.f, 48.f, Position);
    Vector(-90.f, 0.f, 0.f, Angle);
    g_Camera.FOV = 10.f;
    MoveCharacterCamera(framed, Position, Angle);
    CameraProjection::UpdateView(g_Camera, 0, 0, static_cast<int>(width), static_cast<int>(height));

    BeginOpenglForTarget(static_cast<int>(width), static_cast<int>(height));
    RenderCharacter(&CharacterView, o);

    EndOpengl();
    g_Camera = sceneCamera;
}
