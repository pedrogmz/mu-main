#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <vector>

// The market of OpenMU (docs/market.md): what the server sends about it to the open source client.
namespace GameLogic::Market
{
// The identifier of a listing, as the server sent it.
using ListingId = std::array<uint8_t, 16>;

// The longest text a search can have, in characters.
inline constexpr int MaxSearchLength = 30;

// The options a search can require, as flags.
enum Option : uint8_t
{
    OptionLuck = 1,
    OptionSkill = 2,
    OptionExcellent = 4,
    OptionAncient = 8,
    OptionSockets = 16,
};

enum class Category : uint8_t
{
    All,
    Weapons,
    Armor,
    Wings,
    Jewels,
    Others,
};

enum class Order : uint8_t
{
    Newest,
    PriceAscending,
    PriceDescending,
};

struct Search
{
    Category category = Category::All;
    Order order = Order::Newest;
    uint8_t requiredOptions = 0;
    uint8_t minimumLevel = 0;
    uint16_t page = 0;
    std::string text; // UTF-8

    bool operator==(const Search&) const = default;
};

// MarketStateExtended (C1 F5 13).
struct State
{
    bool available = false; // false while the market is closed for maintenance
    uint8_t commissionPercentage = 0;
    uint16_t listingCount = 0;
    uint16_t maximumListings = 0;
    uint32_t coins = 0;
    uint32_t minimumPrice = 0;
    uint32_t maximumPrice = 0;
    uint32_t durationMinutes = 0;
    uint32_t recentIncome = 0;
};

struct Listing
{
    ListingId id{};
    uint32_t price = 0;
    uint32_t secondsLeft = 0; // 0 when it is expired
    std::string sellerName;   // UTF-8
    bool own = false;
    std::vector<uint8_t> itemData;
};

enum class ListingsKind : uint8_t
{
    Search,
    Seller,
    Own,
};

// MarketListingsExtended (C2 F5 15).
struct Listings
{
    ListingsKind kind = ListingsKind::Search;
    uint8_t token = 0;
    uint16_t page = 0;
    uint16_t pageCount = 0;
    uint32_t totalCount = 0;
    std::string sellerName;
    std::vector<Listing> entries;
};

enum class HistoryKind : uint8_t
{
    Sold,
    Bought,
    TakenBack,
    Expired,
};

struct HistoryEntry
{
    HistoryKind kind = HistoryKind::Sold;
    std::string otherName;
    uint32_t timestamp = 0; // seconds since 1970, UTC
    uint32_t price = 0;
    uint32_t commission = 0;
    std::string itemName;
};

enum class ActionKind : uint8_t
{
    ListItem,
    Buy,
    TakeBack,
};

enum class ResultCode : uint8_t
{
    Success,
    NotAvailable,
    ItemNotFound,
    ItemNotSellable,
    PriceNotAllowed,
    TooManyListings,
    ListingNotFound,
    OwnListing,
    NotEnoughCoins,
    InventoryFull,
    Failed,
};

// MarketActionResultExtended (C1 F5 19).
struct ActionResult
{
    ActionKind action = ActionKind::ListItem;
    ResultCode result = ResultCode::Failed;
};

// A seller's stall on the market map: a character of the map which stands for the seller.
struct Stall
{
    uint16_t characterKey = 0;
    uint16_t itemCount = 0;
};

// These read a message of the server. They return nothing when it is shorter than it says.
std::optional<State> ReadState(const uint8_t* data, int32_t size);
std::optional<Listings> ReadListings(const uint8_t* data, int32_t size);
std::optional<std::vector<HistoryEntry>> ReadHistory(const uint8_t* data, int32_t size);
std::optional<ActionResult> ReadActionResult(const uint8_t* data, int32_t size);
// MarketStallsExtended (C2 F5 1B). It isn't stored: the characters of the map are marked with it.
std::optional<std::vector<Stall>> ReadStalls(const uint8_t* data, int32_t size);

// The most recent answers of the server. The revisions grow with every answer, so that a window sees that its copy
// is out of date.
struct Store
{
    // Nothing until the server answered: a server without the market never does.
    std::optional<State> state;
    uint32_t stateRevision = 0;

    Listings search;
    uint32_t searchRevision = 0;
    Listings seller;
    uint32_t sellerRevision = 0;
    Listings own;
    uint32_t ownRevision = 0;
    std::vector<HistoryEntry> history;
    uint32_t historyRevision = 0;

    // The results which weren't shown to the player yet.
    std::deque<ActionResult> results;
    uint32_t resultRevision = 0;

    void Apply(Listings listings);
    void Reset();
};

Store& Received();

// Reads a message of the market (sub codes 13, 15, 17 and 19 of F5) into Received(). Returns false when the sub code
// is none of them, or the message is too short.
bool Receive(uint8_t subCode, const uint8_t* data, int32_t size);

// The part of the price which the seller gets, rounded like the server does.
uint32_t IncomeAfterCommission(uint32_t price, uint8_t commissionPercentage);

// Reads a typed price: digits only, at least 1. Returns 0 for anything else, or when it doesn't fit the request.
uint32_t ParsePrice(const std::string& text);
} // namespace GameLogic::Market
