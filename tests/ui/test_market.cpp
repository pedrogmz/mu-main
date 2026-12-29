#include "doctest.h"

#include "GameLogic/Market/Market.h"

#include <cstdint>
#include <string>
#include <vector>

// The messages of OpenMU's market, byte by byte as the server writes them.
namespace
{
using namespace GameLogic::Market;

using Packet = std::vector<uint8_t>;

void AppendUInt32(Packet& packet, uint32_t value)
{
    for (int shift = 0; shift < 32; shift += 8)
    {
        packet.push_back(static_cast<uint8_t>(value >> shift));
    }
}

void AppendText(Packet& packet, const std::string& text, size_t length)
{
    for (size_t i = 0; i < length; ++i)
    {
        packet.push_back(i < text.size() ? static_cast<uint8_t>(text[i]) : 0);
    }
}

void AppendListing(Packet& packet, uint8_t id, uint32_t price, const std::string& seller, const Packet& item)
{
    packet.insert(packet.end(), 16, id);
    AppendUInt32(packet, price);
    AppendUInt32(packet, 3600);
    AppendText(packet, seller, 10);
    packet.push_back(1);
    packet.push_back(static_cast<uint8_t>(item.size()));
    packet.insert(packet.end(), item.begin(), item.end());
}

Packet ListingsHeader(ListingsKind kind, uint8_t count)
{
    Packet packet{0xC2, 0, 0, 0xF5, 0x15, static_cast<uint8_t>(kind), 7, count, 2, 0, 14, 0};
    AppendUInt32(packet, 110);
    AppendText(packet, "Kaelthar", 10);
    return packet;
}

int32_t SizeOf(const Packet& packet)
{
    return static_cast<int32_t>(packet.size());
}
} // namespace

TEST_CASE("the state of the market is read")
{
    Packet packet{0xC1, 32, 0xF5, 0x13, 1, 5, 3, 0, 20, 0, 0, 0};
    for (const uint32_t value : {2450u, 1u, 1000000u, 20160u, 850u})
    {
        AppendUInt32(packet, value);
    }

    const auto state = ReadState(packet.data(), SizeOf(packet));
    REQUIRE(state);
    CHECK(state->available);
    CHECK(state->commissionPercentage == 5);
    CHECK(state->listingCount == 3);
    CHECK(state->maximumListings == 20);
    CHECK(state->coins == 2450);
    CHECK(state->minimumPrice == 1);
    CHECK(state->maximumPrice == 1000000);
    CHECK(state->durationMinutes == 20160);
    CHECK(state->recentIncome == 850);
    CHECK_FALSE(ReadState(packet.data(), SizeOf(packet) - 1));
}

TEST_CASE("listings with items of different lengths are read")
{
    Packet packet = ListingsHeader(ListingsKind::Search, 2);
    AppendListing(packet, 1, 850, "Kaelthar", {1, 2, 3, 4, 5});
    AppendListing(packet, 2, 95, "TenLetters", {9});

    const auto listings = ReadListings(packet.data(), SizeOf(packet));
    REQUIRE(listings);
    CHECK(listings->token == 7);
    CHECK(listings->page == 2);
    CHECK(listings->pageCount == 14);
    CHECK(listings->totalCount == 110);
    CHECK(listings->sellerName == "Kaelthar");
    REQUIRE(listings->entries.size() == 2);
    CHECK(listings->entries[0].price == 850);
    CHECK(listings->entries[0].itemData == Packet{1, 2, 3, 4, 5});
    CHECK(listings->entries[1].id[15] == 2);
    CHECK(listings->entries[1].sellerName == "TenLetters");
    CHECK(listings->entries[1].secondsLeft == 3600);
    CHECK(listings->entries[1].own);
    CHECK(listings->entries[1].itemData == Packet{9});
}

TEST_CASE("listings which are cut off are refused")
{
    Packet packet = ListingsHeader(ListingsKind::Own, 1);
    AppendListing(packet, 1, 850, "Kaelthar", {1, 2, 3});
    for (int32_t size = 0; size < SizeOf(packet); ++size)
    {
        CHECK_FALSE(ReadListings(packet.data(), size));
    }

    packet[5] = 3; // no kind of listings
    CHECK_FALSE(ReadListings(packet.data(), SizeOf(packet)));
}

TEST_CASE("the history is read")
{
    Packet packet{0xC2, 0, 0, 0xF5, 0x17, 1, static_cast<uint8_t>(HistoryKind::Bought)};
    AppendText(packet, "Nerissa", 10);
    packet.push_back(0);
    for (const uint32_t value : {1700000000u, 95u, 4u})
    {
        AppendUInt32(packet, value);
    }
    AppendText(packet, "Jewel of Bless", 60);

    const auto history = ReadHistory(packet.data(), SizeOf(packet));
    REQUIRE(history);
    REQUIRE(history->size() == 1);
    CHECK(history->front().kind == HistoryKind::Bought);
    CHECK(history->front().otherName == "Nerissa");
    CHECK(history->front().timestamp == 1700000000);
    CHECK(history->front().price == 95);
    CHECK(history->front().commission == 4);
    CHECK(history->front().itemName == "Jewel of Bless");
    CHECK_FALSE(ReadHistory(packet.data(), SizeOf(packet) - 1));
}

TEST_CASE("the result of an action is stored until it is shown")
{
    Received().Reset();
    Packet packet(22, 0);
    packet[4] = static_cast<uint8_t>(ActionKind::Buy);
    packet[5] = static_cast<uint8_t>(ResultCode::NotEnoughCoins);
    CHECK(Receive(0x19, packet.data(), SizeOf(packet)));

    packet[5] = 200; // a result of a newer server
    CHECK(Receive(0x19, packet.data(), SizeOf(packet)));
    REQUIRE(Received().results.size() == 2);
    CHECK(Received().results[0].action == ActionKind::Buy);
    CHECK(Received().results[0].result == ResultCode::NotEnoughCoins);
    CHECK(Received().results[1].result == ResultCode::Failed);
    CHECK_FALSE(Receive(0x0F, packet.data(), SizeOf(packet)));
}

TEST_CASE("the stalls of the market map are read")
{
    Packet packet{0xC2, 0, 14, 0xF5, 0x1B, 2, 0x34, 0x12, 3, 0, 0x35, 0x12, 0x2C, 0x01};
    const auto stalls = ReadStalls(packet.data(), SizeOf(packet));
    REQUIRE(stalls);
    REQUIRE(stalls->size() == 2);
    CHECK(stalls->at(0).characterKey == 0x1234);
    CHECK(stalls->at(0).itemCount == 3);
    CHECK(stalls->at(1).characterKey == 0x1235);
    CHECK(stalls->at(1).itemCount == 300);

    packet.pop_back();
    CHECK_FALSE(ReadStalls(packet.data(), SizeOf(packet)));
    CHECK_FALSE(ReadStalls(packet.data(), 5));
}

TEST_CASE("every kind of listings has its own place")
{
    Received().Reset();
    const uint32_t searchRevision = Received().searchRevision;
    const Packet packet = ListingsHeader(ListingsKind::Own, 0);
    CHECK(Receive(0x15, packet.data(), SizeOf(packet)));
    CHECK(Received().own.totalCount == 110);
    CHECK(Received().searchRevision == searchRevision);
}

TEST_CASE("the commission is rounded down")
{
    CHECK(IncomeAfterCommission(99, 0) == 99);
    CHECK(IncomeAfterCommission(99, 5) == 95);
    CHECK(IncomeAfterCommission(2147483647, 100) == 0);
}

TEST_CASE("a typed price is read")
{
    CHECK(ParsePrice("850") == 850);
    CHECK(ParsePrice("2147483647") == 2147483647);
    CHECK(ParsePrice("2147483648") == 0);
    CHECK(ParsePrice("99999999999999999999999") == 0);
    CHECK(ParsePrice("8x") == 0);
    CHECK(ParsePrice("") == 0);
}
