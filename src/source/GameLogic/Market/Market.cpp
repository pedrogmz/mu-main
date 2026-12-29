#include "GameLogic/Market/Market.h"

#include <algorithm>
#include <limits>
#include <span>
#include <utility>

namespace GameLogic::Market
{
namespace
{
constexpr uint8_t StateSubCode = 0x13;
constexpr uint8_t ListingsSubCode = 0x15;
constexpr uint8_t HistorySubCode = 0x17;
constexpr uint8_t ActionResultSubCode = 0x19;

constexpr int32_t NameLength = 10;
constexpr int32_t ItemNameLength = 60;

// Offsets of MarketStateExtended (C1 header with sub code).
constexpr int32_t StateSize = 32;
constexpr int32_t AvailableOffset = 4;
constexpr int32_t CommissionOffset = 5;
constexpr int32_t ListingCountOffset = 6;
constexpr int32_t MaximumListingsOffset = 8;
constexpr int32_t CoinsOffset = 12;
constexpr int32_t MinimumPriceOffset = 16;
constexpr int32_t MaximumPriceOffset = 20;
constexpr int32_t DurationOffset = 24;
constexpr int32_t RecentIncomeOffset = 28;

// Offsets of MarketListingsExtended (C2 header with sub code) and of one of its listings.
constexpr int32_t KindOffset = 5;
constexpr int32_t TokenOffset = 6;
constexpr int32_t CountOffset = 7;
constexpr int32_t PageOffset = 8;
constexpr int32_t PageCountOffset = 10;
constexpr int32_t TotalCountOffset = 12;
constexpr int32_t RequestedSellerOffset = 16;
constexpr int32_t ListingsOffset = 26;
constexpr int32_t ListingPriceOffset = 16;
constexpr int32_t ListingSecondsOffset = 20;
constexpr int32_t ListingSellerOffset = 24;
constexpr int32_t ListingOwnOffset = 34;
constexpr int32_t ListingItemLengthOffset = 35;
constexpr int32_t ListingItemOffset = 36;

// Offsets of MarketHistoryExtended (C2 header with sub code) and of one of its entries.
constexpr int32_t HistoryCountOffset = 5;
constexpr int32_t HistoryEntriesOffset = 6;
constexpr int32_t HistoryEntrySize = 84;
constexpr int32_t HistoryNameOffset = 1;
constexpr int32_t HistoryTimestampOffset = 12;
constexpr int32_t HistoryPriceOffset = 16;
constexpr int32_t HistoryCommissionOffset = 20;
constexpr int32_t HistoryItemNameOffset = 24;

// Offsets of MarketActionResultExtended (C1 header with sub code).
constexpr int32_t ActionResultSize = 22;
constexpr int32_t ActionOffset = 4;
constexpr int32_t ResultOffset = 5;

// Offsets of MarketStallsExtended (C2 header with sub code) and of one of its entries.
constexpr int32_t StallCountOffset = 5;
constexpr int32_t StallsOffset = 6;
constexpr int32_t StallSize = 4;
constexpr int32_t StallItemCountOffset = 2;

// The server stores a price as a signed 32-bit value.
constexpr uint64_t MaxPrice = std::numeric_limits<int32_t>::max();
constexpr uint64_t DecimalBase = 10;
constexpr uint64_t Percent = 100;

uint16_t ReadUInt16(const uint8_t* data)
{
    return static_cast<uint16_t>(data[0] | (data[1] << 8));
}

uint32_t ReadUInt32(const uint8_t* data)
{
    return static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) |
           (static_cast<uint32_t>(data[2]) << 16) | (static_cast<uint32_t>(data[3]) << 24);
}

// A text in a field of a fixed length, which ends at the first zero if it is shorter.
std::string ReadText(const uint8_t* data, int32_t length)
{
    const uint8_t* end = std::find(data, data + length, static_cast<uint8_t>(0));
    return std::string(data, end);
}

// Reads the listing at the begin of `data`, and removes it from there.
std::optional<Listing> TakeListing(std::span<const uint8_t>& data)
{
    if (data.size() < static_cast<size_t>(ListingItemOffset))
    {
        return std::nullopt;
    }

    const size_t size = static_cast<size_t>(ListingItemOffset) + data[ListingItemLengthOffset];
    if (data.size() < size)
    {
        return std::nullopt;
    }

    Listing listing;
    std::copy_n(data.begin(), listing.id.size(), listing.id.begin());
    listing.price = ReadUInt32(&data[ListingPriceOffset]);
    listing.secondsLeft = ReadUInt32(&data[ListingSecondsOffset]);
    listing.sellerName = ReadText(&data[ListingSellerOffset], NameLength);
    listing.own = data[ListingOwnOffset] != 0;
    listing.itemData.assign(data.begin() + ListingItemOffset, data.begin() + static_cast<std::ptrdiff_t>(size));
    data = data.subspan(size);
    return listing;
}

// Stores a received answer and lets the windows see it.
template <typename T> bool Accept(std::optional<T> answer, T& target, uint32_t& revision)
{
    if (!answer)
    {
        return false;
    }

    target = std::move(*answer);
    ++revision;
    return true;
}

bool ReceiveListings(const uint8_t* data, int32_t size)
{
    auto listings = ReadListings(data, size);
    if (!listings)
    {
        return false;
    }

    Received().Apply(std::move(*listings));
    return true;
}

bool ReceiveState(const uint8_t* data, int32_t size)
{
    const auto state = ReadState(data, size);
    if (!state)
    {
        return false;
    }

    Received().state = state;
    ++Received().stateRevision;
    return true;
}

bool ReceiveActionResult(const uint8_t* data, int32_t size)
{
    const auto result = ReadActionResult(data, size);
    if (!result)
    {
        return false;
    }

    Received().results.push_back(*result);
    ++Received().resultRevision;
    return true;
}
} // namespace

std::optional<State> ReadState(const uint8_t* data, int32_t size)
{
    if (data == nullptr || size < StateSize)
    {
        return std::nullopt;
    }

    State state;
    state.available = data[AvailableOffset] != 0;
    state.commissionPercentage = data[CommissionOffset];
    state.listingCount = ReadUInt16(data + ListingCountOffset);
    state.maximumListings = ReadUInt16(data + MaximumListingsOffset);
    state.coins = ReadUInt32(data + CoinsOffset);
    state.minimumPrice = ReadUInt32(data + MinimumPriceOffset);
    state.maximumPrice = ReadUInt32(data + MaximumPriceOffset);
    state.durationMinutes = ReadUInt32(data + DurationOffset);
    state.recentIncome = ReadUInt32(data + RecentIncomeOffset);
    return state;
}

std::optional<Listings> ReadListings(const uint8_t* data, int32_t size)
{
    if (data == nullptr || size < ListingsOffset || data[KindOffset] > static_cast<uint8_t>(ListingsKind::Own))
    {
        return std::nullopt;
    }

    Listings result;
    result.kind = static_cast<ListingsKind>(data[KindOffset]);
    result.token = data[TokenOffset];
    result.page = ReadUInt16(data + PageOffset);
    result.pageCount = ReadUInt16(data + PageCountOffset);
    result.totalCount = ReadUInt32(data + TotalCountOffset);
    result.sellerName = ReadText(data + RequestedSellerOffset, NameLength);

    std::span<const uint8_t> rest(data + ListingsOffset, static_cast<size_t>(size - ListingsOffset));
    for (int i = 0; i < data[CountOffset]; ++i)
    {
        auto listing = TakeListing(rest);
        if (!listing)
        {
            return std::nullopt;
        }

        result.entries.push_back(std::move(*listing));
    }

    return result;
}

std::optional<std::vector<HistoryEntry>> ReadHistory(const uint8_t* data, int32_t size)
{
    if (data == nullptr || size < HistoryEntriesOffset ||
        size < HistoryEntriesOffset + data[HistoryCountOffset] * HistoryEntrySize)
    {
        return std::nullopt;
    }

    std::vector<HistoryEntry> result;
    for (int i = 0; i < data[HistoryCountOffset]; ++i)
    {
        const uint8_t* entry = data + HistoryEntriesOffset + i * HistoryEntrySize;
        const auto kind = static_cast<HistoryKind>(std::min(entry[0], static_cast<uint8_t>(HistoryKind::Expired)));
        result.push_back({kind, ReadText(entry + HistoryNameOffset, NameLength),
                          ReadUInt32(entry + HistoryTimestampOffset), ReadUInt32(entry + HistoryPriceOffset),
                          ReadUInt32(entry + HistoryCommissionOffset),
                          ReadText(entry + HistoryItemNameOffset, ItemNameLength)});
    }

    return result;
}

std::optional<ActionResult> ReadActionResult(const uint8_t* data, int32_t size)
{
    if (data == nullptr || size < ActionResultSize || data[ActionOffset] > static_cast<uint8_t>(ActionKind::TakeBack))
    {
        return std::nullopt;
    }

    const uint8_t result = std::min(data[ResultOffset], static_cast<uint8_t>(ResultCode::Failed));
    return ActionResult{static_cast<ActionKind>(data[ActionOffset]), static_cast<ResultCode>(result)};
}

void Store::Apply(Listings listings)
{
    switch (listings.kind)
    {
    case ListingsKind::Search:
        search = std::move(listings);
        ++searchRevision;
        break;
    case ListingsKind::Seller:
        seller = std::move(listings);
        ++sellerRevision;
        break;
    case ListingsKind::Own:
        own = std::move(listings);
        ++ownRevision;
        break;
    }
}

void Store::Reset()
{
    state.reset();
    ++stateRevision;
    search = {};
    ++searchRevision;
    seller = {};
    ++sellerRevision;
    own = {};
    ++ownRevision;
    history.clear();
    ++historyRevision;
    results.clear();
}

std::optional<std::vector<Stall>> ReadStalls(const uint8_t* data, int32_t size)
{
    if (data == nullptr || size < StallsOffset || size < StallsOffset + data[StallCountOffset] * StallSize)
    {
        return std::nullopt;
    }

    std::vector<Stall> result;
    for (int i = 0; i < data[StallCountOffset]; ++i)
    {
        const uint8_t* entry = data + StallsOffset + i * StallSize;
        result.push_back({ReadUInt16(entry), ReadUInt16(entry + StallItemCountOffset)});
    }

    return result;
}

Store& Received()
{
    static Store store;
    return store;
}

bool Receive(uint8_t subCode, const uint8_t* data, int32_t size)
{
    switch (subCode)
    {
    case StateSubCode:
        return ReceiveState(data, size);
    case ListingsSubCode:
        return ReceiveListings(data, size);
    case HistorySubCode:
        return Accept(ReadHistory(data, size), Received().history, Received().historyRevision);
    case ActionResultSubCode:
        return ReceiveActionResult(data, size);
    default:
        return false;
    }
}

uint32_t IncomeAfterCommission(uint32_t price, uint8_t commissionPercentage)
{
    const uint64_t percentage = std::min<uint64_t>(commissionPercentage, Percent);
    return price - static_cast<uint32_t>(price * percentage / Percent);
}

uint32_t ParsePrice(const std::string& text)
{
    uint64_t price = 0;
    for (const char c : text)
    {
        if (c < '0' || c > '9')
        {
            return 0;
        }

        price = price * DecimalBase + static_cast<uint64_t>(c - '0');
        if (price > MaxPrice)
        {
            return 0;
        }
    }

    return static_cast<uint32_t>(price);
}
} // namespace GameLogic::Market
