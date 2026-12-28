#pragma once

namespace UI::Market
{
// The conversation with Julia. The server lets a player use the market only while they talk to her, so
// the conversation lasts as long as her window or one of the market's windows is open.
class MarketConversation
{
public:
    void Begin()
    {
        m_Active = true;
    }
    // Once a frame: tells the player what the server did, and ends the conversation once every window
    // is closed.
    void Update();

private:
    bool m_Active = false;
};
} // namespace UI::Market
