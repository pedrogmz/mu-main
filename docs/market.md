# Market

The market is OpenMU's: players sell the items they obtained by playing to each other for W Coin,
also while they are offline. The server keeps the offered items and decides about every sale; the
windows show what the server sends. On a server without the market (another server, or OpenMU without
the feature) Julia's window stays the original's.

## Opening it

The Market Union Member Julia (Lorencia and Loren Market) opens her window. When the server answers
its market state, the window shows three buttons above the warp to Loren Market:

- **Buy** opens the market.
- **Sell an item** and **My sales** open their windows beside the inventory.

While the server closes the market for maintenance the three buttons are off and the warp still works.

A seller's stall in Loren Market opens too, without Julia, see below.

For everything else, the server lets a player use the market only during the conversation with Julia.
It lasts as long as her window or one of the market's windows is open (`UI/Market/MarketConversation`).

## The windows

| Window | Document | What it does |
|---|---|---|
| `CMarketWindow` | `market.rml` | All items, eight a page: search by item or seller, kinds, order, filters |
| `CMarketShopWindow` | `market_shop.rml` | The items of one seller, from their name in the market (closing it goes back) or from their stall |
| `CMarketSellWindow` | `market_sell.rml` | Puts an item on the market: drag it there or right-click it in the inventory |
| `CMarketSalesWindow` | `market_sales.rml` | The own items for sale, the expired ones to collect, and the history |

- An item under the pointer shows its full tooltip.
- A purchase is asked for first, with the item and its price.
- The item to sell stays in the inventory until the server takes it. The window only remembers its
  slot and forgets it when the item there changes.
- After every purchase, listing and withdrawal the open windows ask the server again.

## Stalls

Every character with items for sale has a stall in Loren Market, also while the seller is offline: the
server shows the character with its equipment there. For the client it is a character of the map whose
shop title says how many items it sells (`UI/Market/MarketStalls`). The mark is kept with the title, so
it ends when the character leaves the view.

A click on a stall, or the purchase command, opens the items of its seller in `CMarketShopWindow`. The
player can buy them there while the stall is in view. Nothing happens beside a trade or the window of
an NPC like the vault.

## Code

`GameLogic/Market/Market` reads the server's messages (code F5, sub codes 13, 15, 17, 19 and 1B) into one
store, whose revisions tell the windows when to update. The requests are in
`Dotnet/PacketFunctions_Custom`. `UI/Market/MarketItems` makes the rows of the listings, their live
icons and their tooltip for every window which lists items.

## Themes

All windows and the market's part of Julia's share each theme's `market_common.rcss`. Kryon's look is
`tools/kryon_theme/handmade/market_common.rcss`, appended to modern's by `generate_theme.py`. The
market and a seller's items are centred in the workspace region `market-stage`; the other two dock
beside the inventory.
