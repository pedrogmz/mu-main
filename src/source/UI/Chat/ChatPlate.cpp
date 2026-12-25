#include "stdafx.h"

#include "UI/Chat/ChatPlate.h"

#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Items/PersonalShopTitleImp.h"
#include "Guild/GuildTypes.h"
#include "I18N/All.h"
#include "Render/Renderer/Overlay2DRecorder.h"
#include "Render/Text/CUIRenderText.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "UI/Chat/Chat.h"
#include "UI/RmlBridge/RmlTheme.h"

#include <algorithm>
#include <array>
#include <cwchar>
#include <iterator>

namespace
{
using UI::Chat::CHAT;

// Distances in the original's 640x480 screen.
constexpr int PaddingX = 5;
constexpr int PaddingY = 3;
constexpr int DividerGap = 3; // between the names and the message, the divider in its middle
constexpr int TailRoom = 2;   // between the message and the bottom edge, for the diamond's upper half
constexpr int TailDrop = 4;   // how far the diamond hangs below the plate
constexpr float DiagonalPerSide = 1.41421356f;

constexpr float FadingLifeTime = 10.0f;
constexpr int OpaqueAlpha = 255;
constexpr int FadingAlpha = 128;

const DWORD GuildColor = RGBA(199, 173, 121, 255);
const DWORD OwnAccent = RGBA(255, 228, 168, 255);
const DWORD FirstTeamAccent = RGBA(120, 200, 60, 255);
const DWORD SecondTeamAccent = RGBA(214, 69, 69, 255);
constexpr DWORD NoAccent = 0;

struct Line
{
    const wchar_t* text = nullptr;
    DWORD color = 0;
    bool bold = false;
};

// What a balloon says, top to bottom: the names, then the messages.
class Lines
{
public:
    Lines(const CHAT& chat, bool gameMaster)
    {
        AddNames(chat, gameMaster);
        m_names = m_count;
        // The older message, or the first half of a long one, comes first.
        AddMessage(chat, 1, gameMaster);
        AddMessage(chat, 0, gameMaster);
    }
    Lines(const Lines&) = delete;
    Lines& operator=(const Lines&) = delete;

    const Line* begin() const { return m_lines.data(); }
    const Line* end() const { return m_lines.data() + m_count; }
    int Count() const { return m_count; }
    int Names() const { return m_names; }
    bool HasMessage() const { return m_count > m_names; }

private:
    static constexpr int MaxLines = 6; // shop, alliance, guild, name and two messages
    static constexpr int MaxShopLine = 64;

    void Add(const wchar_t* text, DWORD color, bool bold)
    {
        if (text[0] != L'\0')
            m_lines[m_count++] = {text, color, bold};
    }

    void AddNames(const CHAT& chat, bool gameMaster)
    {
        if (chat.szShopTitle[0] != L'\0' && IsShopInViewport(chat.Owner))
        {
            std::swprintf(m_shop, std::size(m_shop), L"%ls %ls", I18N::Game::Store, chat.szShopTitle);
            Add(m_shop, GetShopText2Color(chat.Owner), true);
        }
        const BYTE relation = chat.Owner->GuildRelationShip;
        const DWORD guildColor = relation == GR_NONE ? GuildColor : GetGuildRelationShipTextColor(relation);
        Add(chat.Union, guildColor, false);
        Add(chat.Guild, guildColor, false);
        Add(chat.ID, NameColor(chat, gameMaster), true);
    }

    void AddMessage(const CHAT& chat, int index, bool gameMaster)
    {
        const float lifeTime = chat.LifeTime[index];
        if (lifeTime <= 0.0f)
            return;
        const int alpha = lifeTime < FadingLifeTime ? FadingAlpha : OpaqueAlpha;
        Add(chat.Text[index], gameMaster ? RGBA(250, 200, 50, alpha) : RGBA(245, 229, 196, alpha), false);
    }

    static DWORD NameColor(const CHAT& chat, bool gameMaster)
    {
        if (gameMaster)
            return RGBA(100, 250, 250, 255);
        UI::Chat::SetPlayerColor(chat.Color);
        return g_pRenderText->GetTextColor();
    }

    std::array<Line, MaxLines> m_lines{};
    wchar_t m_shop[MaxShopLine]{};
    int m_count = 0;
    int m_names = 0;
};

// The side the character is on, which the original told by the strips' colours: the guild war's team, the
// player's own character, or the guild's relation to the player's.
DWORD AccentColor(const CHAT& chat)
{
    if (chat.GuildColor == 1)
        return FirstTeamAccent;
    if (chat.GuildColor == 2)
        return SecondTeamAccent;
    if (chat.Owner == Hero)
        return OwnAccent;
    const bool sameGuild = Hero->GuildMarkIndex >= 0 && chat.Owner->GuildMarkIndex == Hero->GuildMarkIndex;
    if (sameGuild)
        return GetGuildRelationShipTextColor(GR_UNION);
    if (chat.Owner->GuildRelationShip != GR_NONE)
        return GetGuildRelationShipTextColor(chat.Owner->GuildRelationShip);
    return NoAccent;
}

Render::Renderer::RecordedPlate MakePlate(const CHAT& chat, const Lines& lines, bool highlighted)
{
    const bool hasMessage = lines.HasMessage();
    const int height = chat.Height - (hasMessage ? TailDrop : 0);
    Render::Renderer::RecordedPlate plate;
    plate.x = ConvertPositionX(static_cast<float>(chat.x));
    plate.y = ConvertPositionY(static_cast<float>(chat.y));
    plate.width = ConvertX(static_cast<float>(chat.Width));
    plate.height = ConvertY(static_cast<float>(height));
    plate.accentColor = AccentColor(chat);
    plate.highlighted = highlighted;
    if (hasMessage)
    {
        plate.dividerY = ConvertY(PaddingY + lines.Names() * chat.LineHeight + DividerGap * 0.5f);
        plate.tailSize = ConvertY(static_cast<float>(TailDrop)) * DiagonalPerSide;
    }
    return plate;
}
} // namespace

bool UI::Chat::Plate::IsActive()
{
    return Render::Renderer::ActiveOverlay2DRecorder() != nullptr && UI::RmlBridge::ThemeHasChatPlate();
}

void UI::Chat::Plate::Measure(CHAT& chat, bool gameMaster)
{
    const Lines lines(chat, gameMaster);
    chat.Width = 0;
    chat.LineHeight = 1;
    for (const Line& line : lines)
    {
        g_pRenderText->SetFont(line.bold ? g_hFontBold : g_hFont);
        const SIZE size = g_pRenderText->MeasureText(line.text, lstrlen(line.text));
        chat.Width = std::max<int>(chat.Width, size.cx);
        chat.LineHeight = std::max<int>(chat.LineHeight, size.cy);
    }
    g_pRenderText->SetFont(g_hFont);

    chat.Width += 2 * PaddingX;
    chat.Height = lines.Count() * chat.LineHeight + 2 * PaddingY;
    if (lines.HasMessage())
        chat.Height += DividerGap + TailRoom + TailDrop;
}

UI::Chat::Plate::HeaderSpan UI::Chat::Plate::Render(const CHAT& chat, bool gameMaster, bool highlighted)
{
    const Lines lines(chat, gameMaster);
    const Render::Renderer::RecordedPlateScope plate(MakePlate(chat, lines, highlighted));

    const int namesTop = chat.y + PaddingY;
    const int namesBottom = namesTop + lines.Names() * chat.LineHeight;
    int top = namesTop;
    g_pRenderText->SetBgColor(0);
    for (const Line& line : lines)
    {
        if (&line == lines.begin() + lines.Names())
            top += DividerGap;
        g_pRenderText->SetFont(line.bold ? g_hFontBold : g_hFont);
        g_pRenderText->SetTextColor(line.color);
        g_pRenderText->RenderText(chat.x + PaddingX, top, line.text, chat.Width - 2 * PaddingX, chat.LineHeight,
                                  RT3_SORT_CENTER);
        top += chat.LineHeight;
    }
    g_pRenderText->SetFont(g_hFont);
    return {namesTop, namesBottom};
}
