#pragma once

#include <RmlUi/Core/Types.h>

// Modal overlay shown while ReconnectManager is auto-reconnecting after a disconnect;
// renders a dimmed backdrop, status panel, progress bar, and Cancel button (an RmlUi document,
// reconnect_dialog.rml, over every other document; natively without RmlUi). Hides it if inactive.
namespace UI::Reconnect
{
    // Captures the current frame at disconnect so the re-login phase (world torn
    // down, can't render) shows a frozen frame instead of black.
    void CaptureBackground();

    // For RmlUiRenderInterface::LoadTexture(): whether `source` names the captured frame, and the
    // raw texture behind it with its size (null once it was replaced).
    bool IsBackgroundSource(const Rml::String& source);
    void* ResolveBackground(const Rml::String& source, int& width, int& height);

    void RenderDialog();
}
