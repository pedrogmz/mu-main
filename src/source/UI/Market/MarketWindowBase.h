#pragma once

#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowObject.h"

#include <cstdint>

namespace mu::ui::window
{
// What the windows of the market (docs/market.md) have in common: their registration, Escape, the
// pointer over them, and that they ask the server again after every answer to a purchase, a listing or
// a withdrawal.
class CMarketWindowBase : public CObject
{
public:
    bool Create(CManager* pNewUIMng);
    void Release();

    Rml::ElementDocument* GetPlacedDocument() const override
    {
        return Document();
    }
    bool TakesTypingFrom(const Rml::ElementDocument* document) const override;

    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override
    {
        return true;
    }
    float GetLayerDepth() override;

    virtual void OpeningProcess();
    // Also runs when the window is hidden without its closing process, see Update().
    virtual void ClosingProcess() {}

protected:
    explicit CMarketWindowBase(DWORD windowId) : m_WindowId(windowId) {}

    virtual Rml::ElementDocument* Document() const = 0;
    virtual void BuildDocument() = 0;
    virtual void ReleaseDocument() = 0;
    // Asks the server for what the window shows.
    virtual void Request() = 0;
    // Shows what was received, while the window is visible.
    virtual void SyncContent() = 0;
    // Does what the player clicked, outside of RmlUi's event dispatch.
    virtual void HandleActions() = 0;
    // Hides the window; what its close button and Escape do.
    virtual void Close();

private:
    void SyncOpenState();
    void SyncResults();

    DWORD m_WindowId;
    CManager* m_pNewUIMng = nullptr;
    uint32_t m_SeenResults = 0;
    bool m_WasVisible = false;
};
} // namespace mu::ui::window
