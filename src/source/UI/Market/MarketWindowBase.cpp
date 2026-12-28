#include "stdafx.h"
#include "UI/Market/MarketWindowBase.h"

#include "Audio/DSPlaySound.h"
#include "GameLogic/Market/Market.h"
#include "UI/Core/WindowSystem.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlPointer.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/ElementDocument.h>

using namespace mu::ui::window;

namespace
{
constexpr float LayerDepth = 4.4f;
}

bool CMarketWindowBase::Create(CManager* pNewUIMng)
{
    if (pNewUIMng == nullptr)
    {
        return false;
    }

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(m_WindowId, this);
    BuildDocument();
    Show(false);
    return true;
}

void CMarketWindowBase::Release()
{
    if (m_pNewUIMng != nullptr)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = nullptr;
    }

    ReleaseDocument();
}

bool CMarketWindowBase::TakesTypingFrom(const Rml::ElementDocument* document) const
{
    return document != nullptr && document == Document();
}

bool CMarketWindowBase::UpdateMouseEvent()
{
    return !UI::RmlBridge::IsPointerOver(Document());
}

bool CMarketWindowBase::UpdateKeyEvent()
{
    if (!IsVisible() || !IsPress(VK_ESCAPE))
    {
        return true;
    }

    Close();
    PlayBuffer(SOUND_CLICK01);
    return false;
}

bool CMarketWindowBase::Update()
{
    BuildDocument();
    SyncOpenState();
    if (Document() == nullptr || !IsVisible())
    {
        return true;
    }

    SyncResults();
    SyncContent();
    HandleActions();
    return true;
}

float CMarketWindowBase::GetLayerDepth()
{
    return LayerDepth;
}

void CMarketWindowBase::OpeningProcess()
{
    m_SeenResults = GameLogic::Market::Received().resultRevision;
    Request();
}

void CMarketWindowBase::Close()
{
    g_pNewUISystem->Hide(m_WindowId);
}

void CMarketWindowBase::SyncOpenState()
{
    Rml::ElementDocument* document = Document();
    UI::RmlBridge::SyncDocumentVisibilityInFront(document, IsVisible());
    if (m_WasVisible == IsVisible())
    {
        return;
    }

    // The window system hides groups of windows without their closing process, so the end is seen here.
    m_WasVisible = IsVisible();
    if (m_WasVisible)
    {
        return;
    }

    Rml::Element* focused = document != nullptr ? document->GetContext()->GetFocusElement() : nullptr;
    if (focused != nullptr && focused->GetOwnerDocument() == document)
    {
        focused->Blur();
    }

    ClosingProcess();
}

void CMarketWindowBase::SyncResults()
{
    const uint32_t revision = GameLogic::Market::Received().resultRevision;
    if (m_SeenResults != revision)
    {
        m_SeenResults = revision;
        Request();
    }
}
