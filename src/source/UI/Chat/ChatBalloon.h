#pragma once

#include "Core/Globals/_define.h"
#include "Core/Globals/_types.h"

class CHARACTER;

namespace UI::Chat
{
// One name tag or speech bubble over a character. Positions and sizes are in the original's 640x480 screen.
struct CHAT
{
    wchar_t ID[MAX_MONSTER_NAME + 1];
    wchar_t Union[30];
    wchar_t Guild[30];
    wchar_t szShopTitle[16];
    char Color;
    char GuildColor;
    float IDLifeTime;
    wchar_t Text[2][256]; // the last message is [0]; [1] is the one before it, or the first half of a long one
    float LifeTime[2];
    CHARACTER* Owner;
    int x, y;
    int Width;
    int Height;
    int LineHeight;
    vec3_t Position;
};
} // namespace UI::Chat
