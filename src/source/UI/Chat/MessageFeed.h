#pragma once

#include "UI/Chat/MessageType.h"

#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace UI::Chat
{
// The last messages of the chat log and the system log as they came, whole and in one order, for a view outside those
// windows (the web page's touch controls). The windows keep their own lines, already cut to their width.
class MessageFeed
{
public:
    struct Message
    {
        // Counts up from 1; a reader asks for what came after the last one it has.
        std::uint32_t number = 0;
        mu::ui::window::MESSAGE_TYPE type = mu::ui::window::TYPE_UNKNOWN;
        std::wstring sender;
        std::wstring text;
    };

    static constexpr std::size_t MaximumMessages = 100;

    void Add(const std::wstring& sender, const std::wstring& text, mu::ui::window::MESSAGE_TYPE type);
    // Oldest first.
    [[nodiscard]] std::vector<Message> After(std::uint32_t number) const;

private:
    std::deque<Message> m_messages;
    std::uint32_t m_lastNumber = 0;
};

// The game's feed.
MessageFeed& Feed();
} // namespace UI::Chat
