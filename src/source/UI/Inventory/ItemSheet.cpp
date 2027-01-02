#include "stdafx.h"
#include "UI/Inventory/ItemSheet.h"

#if defined(MU_ITEM_SHEET) && defined(__EMSCRIPTEN__)
#include <emscripten.h>

#include <vector>

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/ElementDocument.h>

#include "Engine/Object/ZzzInventory.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Scenes/SceneCore.h"
#include "UI/Inventory/ItemCamera.h"

extern double WorldTime;

namespace
{
// The item camera's vertical field of view, in degrees.
constexpr float ItemFieldOfView = 1.f;

struct SheetItem
{
    int type;
    int level;
    int excellentFlags;
    int ancientDiscriminator;
    // Window pixels.
    float x;
    float y;
    float width;
    float height;
};

std::vector<SheetItem> s_items;
bool s_active = false;
float s_background = 0.f;
// The glow of an item moves with the time: one moment for all pictures, so that two of the same item match.
double s_time = 0.0;

// The documents draw over the scene, so they would cover the sheet.
void HideDocuments()
{
    Rml::Context* context = RmlUiRuntime::Instance().GetContext();
    for (int i = 0; context != nullptr && i < context->GetNumDocuments(); ++i)
    {
        context->GetDocument(i)->Hide();
    }
}

void DrawItems()
{
    for (const SheetItem& item : s_items)
    {
        // Never as under the mouse, where an item turns.
        RenderItem3DWithHover(item.x, item.y, item.width, item.height, item.type, item.level, item.excellentFlags,
                              item.ancientDiscriminator, false);
    }
}
} // namespace

bool UI::Items::Sheet::RenderInsteadOfScene()
{
    if (!s_active)
    {
        return false;
    }

    HideDocuments();
    const double time = WorldTime;
    WorldTime = s_time;
    mu::GetRenderer().SetClearColor(s_background, s_background, s_background, 1.f);
    BeginOpengl();
    mu::GetRenderer().ClearScreen();
    UI::Items::DrawUnderItemCamera(0.f, 0.f, static_cast<float>(WindowWidth), static_cast<float>(WindowHeight),
                                   ItemFieldOfView, DrawItems);
    EndOpengl();
    WorldTime = time;
    return true;
}

extern "C" {

// Whether the items are loaded, so that a sheet can be asked for.
EMSCRIPTEN_KEEPALIVE
int MuWeb_ItemSheetReady()
{
    return SceneFlag == LOG_IN_SCENE ? 1 : 0;
}

// Empties the sheet and shows it on a grey of `background` (0 black to 1 white), its glows at `time` milliseconds.
EMSCRIPTEN_KEEPALIVE
void MuWeb_ItemSheetBegin(float background, double time)
{
    s_items.clear();
    s_background = background;
    s_time = time;
    s_active = true;
}

// The same items on another background.
EMSCRIPTEN_KEEPALIVE
void MuWeb_ItemSheetBackground(float background)
{
    s_background = background;
}

// Adds an item in an inventory box at a place in window pixels.
EMSCRIPTEN_KEEPALIVE
void MuWeb_ItemSheetAdd(int group, int number, int level, int excellentFlags, int ancientDiscriminator, float x,
                        float y, float width, float height)
{
    s_items.push_back(
        {group * MAX_ITEM_INDEX + number, level, excellentFlags, ancientDiscriminator, x, y, width, height});
}

} // extern "C"
#elif defined(MU_ITEM_SHEET)
#error "MU_ITEM_SHEET is for the web build: its script works through the page."
#endif
