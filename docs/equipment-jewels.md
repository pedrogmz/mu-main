# Equipment jewels and rarities

The items 14/170 to 14/176 (Jewel of Luck, Excellent, Socket, Level, Mystery, Rebirth and Cleansing) are dropped on a
piece of equipment in the inventory. The server applies them; `UI/Inventory/JewelDropRules.cpp` only decides where the
drop acts, so that the cell gets green. Their models
(`Data/Item/KryonJewels/`) are made by a Blender script and share one texture, a palette of color ramps.

A Jewel of Mystery gives an item up to `MAX_ITEM_RARITIES` rarities. `GameLogic/Items/ItemRarities.h` is all the client
knows of them:

- the tooltip shows each one with its grade and its value, which both sides compute from the roll;
- Lightness and Dexterity lower the strength and agility the item asks for;
- Chromatic dyes the item in the windows and on the ground (`Render/Items/ScopedItemTint.h`), not on the character;
- the skills some of them grant can be cast by every class, on the hero, without the skill's requirements.

The names, texts and ranges are in `GameLogic/Items/ItemRarityTexts.h`, in English and Spanish. The file is generated
together with the server's catalog: the numbers and ranges have to be equal.

An item's data has the bit `ItemRaritiesFlag` in its level byte when rarities follow: after everything else, their count,
then the number and the roll of each one. A server which sends them needs a client which reads them.

Any item can have sockets by a Jewel of Socket. Whether the seed spheres of an item count depends on its `SocketCount`;
the rules by type (`IsSocketItem`) still decide on harmony options, the refining stones and the name's color.
