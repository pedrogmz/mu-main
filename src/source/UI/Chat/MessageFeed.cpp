#include "stdafx.h"
#include "UI/Chat/MessageFeed.h"

#include <algorithm>
#include <iterator>

namespace UI::Chat
{
void MessageFeed::Add(const std::wstring& sender, const std::wstring& text, mu::ui::window::MESSAGE_TYPE type)
{
    if (text.empty())
        return;
    if (m_messages.size() >= MaximumMessages)
        m_messages.pop_front();
    m_messages.push_back({++m_lastNumber, type, sender, text});
}

std::vector<MessageFeed::Message> MessageFeed::After(std::uint32_t number) const
{
    std::vector<Message> newer;
    std::ranges::copy_if(m_messages, std::back_inserter(newer),
                         [number](const Message& message) { return message.number > number; });
    return newer;
}

MessageFeed& Feed()
{
    static MessageFeed feed;
    return feed;
}
} // namespace UI::Chat
