#include "stdafx.h"
#include "UI/Tooltip/ItemTooltipView.h"

#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInventory.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlStackingOrder.h"
#include "UI/RmlBridge/RmlThemedView.h"
#include "UI/Tooltip/ItemTooltipPlacement.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <optional>
#include <string>
#include <utility>

namespace UI::Items::Tooltip
{
namespace
{
constexpr const char* PanelId = "item_tooltip";
// Free space kept above and below the panel, and between it and the item's window.
constexpr float ScreenMarginDp = 7.f;
constexpr float WindowGapDp = 6.f;
// An element wider than this part of the screen is not the item's window but what holds the windows, and one
// narrower than this many dp is only a piece of something.
constexpr float LargestWindowPart = 0.6f;
constexpr float SmallestWindowDp = 100.f;

struct SpanEntry
{
    Rml::String text;
    Rml::String look;
    Rml::String value;
    Rml::String valueLook;
};

struct RowEntry
{
    Rml::String look;
    std::vector<SpanEntry> spans;
};

struct ItemTooltipRmlModel
{
    std::vector<RowEntry> rows;
    // Smaller text, for an item that does not fit the screen with the normal one.
    bool dense = false;
    float posX = 0.f;
    float posY = 0.f;
};

// How much the content is squeezed to fit the screen, tried in this order.
struct Fit
{
    bool dense;
    bool joinInactive;
};
constexpr Fit Fits[] = {{false, false}, {true, false}, {true, true}};

// What the panel's size depends on.
struct LaidOut
{
    Content content;
    Rml::Vector2i viewport;
    float dpRatio = 0.f;
    Rml::Vector2f size;
};
// Empty until the document has been laid out for an item, and again once the document is rebuilt.
std::optional<LaidOut> s_LaidOut;
bool s_Refreshed = false;

void BindModel(Rml::DataModelConstructor& c, ItemTooltipRmlModel& model)
{
    auto span = c.RegisterStruct<SpanEntry>();
    span.RegisterMember("text", &SpanEntry::text);
    span.RegisterMember("look", &SpanEntry::look);
    span.RegisterMember("value", &SpanEntry::value);
    span.RegisterMember("value_look", &SpanEntry::valueLook);
    c.RegisterArray<std::vector<SpanEntry>>();
    auto row = c.RegisterStruct<RowEntry>();
    row.RegisterMember("look", &RowEntry::look);
    row.RegisterMember("spans", &RowEntry::spans);
    c.RegisterArray<std::vector<RowEntry>>();

    c.Bind("rows", &model.rows);
    c.Bind("dense", &model.dense);
    c.Bind("pos_x", &model.posX);
    c.Bind("pos_y", &model.posY);
}

UI::RmlBridge::ThemedView<ItemTooltipRmlModel> s_View{
    "item_tooltip", BindModel, {{"Data/Interface/RmlUi/item_tooltip.rml"}}, {.afterBuild = [] { s_LaidOut.reset(); }}};

RowEntry ToEntry(const Row& row)
{
    RowEntry entry;
    entry.look = "row row-" + Rml::String(row.kind);
    entry.spans.reserve(row.spans.size());
    for (const Span& span : row.spans)
    {
        entry.spans.push_back({StringUtils::WideToNarrow(span.text.c_str()),
                               "tone-" + Rml::String(span.tone) + " role-" + Rml::String(span.role),
                               StringUtils::WideToNarrow(span.value.c_str()),
                               "fact-value tone-" + Rml::String(span.valueTone)});
    }
    return entry;
}

// Lays the panel out with the content squeezed as `fit` says; its size.
Rml::Vector2f LayOut(Rml::Context& context, const Content& content, Fit fit)
{
    auto& binder = s_View.Binder();
    ItemTooltipRmlModel& model = binder.GetModel();
    model.rows.clear();
    for (const Row& row : BuildRows(content, fit.joinInactive))
        model.rows.push_back(ToEntry(row));
    model.dense = fit.dense;
    binder.MarkDirty("rows");
    binder.MarkDirty("dense");
    // Creates the rows, whose layout is then this document's own.
    context.Update();
    s_View.Document()->UpdateDocument();
    Rml::Element* panel = s_View.Document()->GetElementById(PanelId);
    return panel != nullptr ? panel->GetBox().GetSize(Rml::BoxArea::Border) : Rml::Vector2f(0.f, 0.f);
}

Rml::Vector2f LayOutToFit(Rml::Context& context, const Content& content)
{
    const float margin = ScreenMarginDp * context.GetDensityIndependentPixelRatio();
    const float room = static_cast<float>(context.GetDimensions().y) - 2.f * margin;
    Rml::Vector2f size;
    for (const Fit fit : Fits)
    {
        size = LayOut(context, content, fit);
        if (size.y <= room)
            break;
    }
    return size;
}

// The sides of the outermost element at `point`, `element` or one inside it, of a window's size.
std::optional<WindowSides> FindWindowIn(Rml::Element& element, Rml::Vector2f point, float narrowest, float widest)
{
    if (!element.IsVisible())
        return std::nullopt;
    Rml::Vector2f offset;
    Rml::Vector2f size;
    if (UI::RmlBridge::DrawnBox(element, Rml::BoxArea::Border, offset, size) && size.x >= narrowest &&
        size.x <= widest && point.x >= offset.x && point.x <= offset.x + size.x && point.y >= offset.y &&
        point.y <= offset.y + size.y)
    {
        return WindowSides{offset.x, offset.x + size.x};
    }
    for (int child = 0; child < element.GetNumChildren(); ++child)
    {
        if (const auto window = FindWindowIn(*element.GetChild(child), point, narrowest, widest))
            return window;
    }
    return std::nullopt;
}

// The window an item at `point` is in: the uppermost one there, below the HUD. Not from what the pointer is over: the
// inventories let it through to the native code.
std::optional<WindowSides> FindWindowAt(Rml::Context& context, Rml::Vector2f point)
{
    const float narrowest = SmallestWindowDp * context.GetDensityIndependentPixelRatio();
    const float widest = static_cast<float>(context.GetDimensions().x) * LargestWindowPart;
    const float hudDepth = UI::RmlBridge::StackingDepthForDocument("main_frame.rml").value_or(0.f);
    std::optional<WindowSides> window;
    float windowDepth = 0.f;
    for (int index = 0; index < context.GetNumDocuments(); ++index)
    {
        Rml::ElementDocument* document = context.GetDocument(index);
        const float depth = document->GetZIndex();
        if (!document->IsVisible() || depth >= hudDepth || (window && depth < windowDepth))
            continue;
        if (const auto found = FindWindowIn(*document, point, narrowest, widest))
        {
            window = found;
            windowDepth = depth;
        }
    }
    return window;
}

void MoveTo(float left, float top)
{
    auto& binder = s_View.Binder();
    ItemTooltipRmlModel& model = binder.GetModel();
    if (model.posX != left)
    {
        model.posX = left;
        binder.MarkDirty("pos_x");
    }
    if (model.posY != top)
    {
        model.posY = top;
        binder.MarkDirty("pos_y");
    }
}
} // namespace

bool Show(Content content, float anchorX, float anchorY)
{
    if (!RmlUiRuntime::Instance().IsCreated() || !s_View.Ensure())
        return false;

    Rml::ElementDocument* document = s_View.Document();
    Rml::Context& context = *document->GetContext();
    s_Refreshed = true;
    if (!document->IsVisible())
        document->Show(Rml::ModalFlag::None, Rml::FocusFlag::None);

    const std::optional<WindowSides> window = FindWindowAt(context, {anchorX, anchorY});
    const Rml::Vector2i viewport = context.GetDimensions();
    const float dpRatio = context.GetDensityIndependentPixelRatio();
    if (!s_LaidOut || s_LaidOut->viewport != viewport || s_LaidOut->dpRatio != dpRatio ||
        !(s_LaidOut->content == content))
    {
        const Rml::Vector2f size = LayOutToFit(context, content);
        s_LaidOut = LaidOut{std::move(content), viewport, dpRatio, size};
    }

    MoveTo(LeftOf(window ? &*window : nullptr, anchorX, s_LaidOut->size.x, WindowGapDp * dpRatio,
                  static_cast<float>(viewport.x)),
           TopOf(anchorY, s_LaidOut->size.y, ScreenMarginDp * dpRatio, static_cast<float>(viewport.y)));
    return true;
}

void ExpireUnrefreshed()
{
    Rml::ElementDocument* document = s_View.Document();
    if (document != nullptr && document->IsVisible() && !s_Refreshed)
        document->Hide();
    s_Refreshed = false;
}
} // namespace UI::Items::Tooltip
