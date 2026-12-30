#include "stdafx.h"
#include "doctest.h"

#include "UI/Chat/MessageFeed.h"

using UI::Chat::MessageFeed;

TEST_CASE("Message feed: a reader gets what came after its last message")
{
    MessageFeed feed;
    feed.Add(L"Selene", L"hola", mu::ui::window::TYPE_CHAT_MESSAGE);
    feed.Add(L"", L"aviso", mu::ui::window::TYPE_SYSTEM_MESSAGE);

    REQUIRE(feed.After(0).size() == 2);
    const auto newer = feed.After(1);
    REQUIRE(newer.size() == 1);
    CHECK(newer.front().number == 2);
    CHECK(newer.front().text == L"aviso");
    CHECK(feed.After(2).empty());
}

TEST_CASE("Message feed: a sender without text is no message")
{
    MessageFeed feed;
    feed.Add(L"Selene", L"", mu::ui::window::TYPE_CHAT_MESSAGE);
    CHECK(feed.After(0).empty());
}

TEST_CASE("Message feed: the oldest messages go when it is full")
{
    MessageFeed feed;
    for (std::size_t i = 0; i <= MessageFeed::MaximumMessages; ++i)
        feed.Add(L"", L"x", mu::ui::window::TYPE_SYSTEM_MESSAGE);
    const auto kept = feed.After(0);
    CHECK(kept.size() == MessageFeed::MaximumMessages);
    CHECK(kept.front().number == 2);
}
