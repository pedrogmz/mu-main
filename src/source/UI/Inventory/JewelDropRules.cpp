// The drop rules the inventory's drop preview and its release share (#1158).

#include "stdafx.h"

#include "UI/Inventory/JewelDropRules.h"

#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/ItemCategories.h"
#include "GameLogic/Items/ItemRarities.h"
#include "Network/Server/SocketSystem.h"
#include "UI/Core/UIManager.h"
#include "UI/Inventory/UIJewelHarmony.h"

namespace
{
// The lucky item potions, dropped like a jewel: +160 needs durability left on a lucky item, +161 no refinement.
constexpr int LuckyItemDurabilityPotion = ITEM_POTION + 160;
constexpr int LuckyItemRefinePotion = ITEM_POTION + 161;
// Bless and Soul raise an item's level only below these.
constexpr int BlessMaxTargetLevel = 6;
constexpr int SoulMaxTargetLevel = 9;
constexpr int FenrirFullDurability = 255;
// The Jewel of Level raises an item from the first of these to the second.
constexpr int LevelJewelMinTargetLevel = 9;
constexpr int LevelJewelMaxTargetLevel = 15;

bool IsJewelType(const ITEM* pJewel)
{
    return pJewel->Type == ITEM_JEWEL_OF_BLESS || pJewel->Type == ITEM_JEWEL_OF_SOUL ||
           pJewel->Type == ITEM_JEWEL_OF_LIFE || pJewel->Type == ITEM_JEWEL_OF_HARMONY ||
           GameLogic::Items::IsRefineStone(pJewel) || pJewel->Type == LuckyItemDurabilityPotion ||
           pJewel->Type == LuckyItemRefinePotion;
}

bool HarmonyAppliesTo(const ITEM* pItem)
{
    if (g_SocketItemMgr.IsSocketItem(pItem) || pItem->Jewel_Of_Harmony_Option != 0)
    {
        return false;
    }
    return g_pUIJewelHarmonyinfo->GetItemType(static_cast<int>(pItem->Type)) != SI_None;
}

bool RefineStoneAppliesTo(const ITEM* pItem)
{
    return !g_SocketItemMgr.IsSocketItem(pItem) && pItem->Jewel_Of_Harmony_Option != 0;
}

// The lucky item potions act on lucky items alone.
bool IsLuckyItemPotion(const ITEM* pJewel)
{
    return pJewel->Type == LuckyItemDurabilityPotion || pJewel->Type == LuckyItemRefinePotion;
}

// On a lucky item only the two lucky item potions act.
bool LuckyItemPotionAppliesTo(const ITEM* pJewel, const ITEM* pItem)
{
    if (pJewel->Type == LuckyItemRefinePotion)
    {
        return pItem->Jewel_Of_Harmony_Option == 0;
    }
    if (pJewel->Type == LuckyItemDurabilityPotion)
    {
        return pItem->Durability > 0;
    }
    return false;
}

// The jewels which change any worn piece of equipment, also rings, pendants, pets and lucky items.
bool IsEquipmentJewel(const ITEM* pJewel)
{
    return pJewel->Type >= ITEM_JEWEL_OF_LUCK && pJewel->Type <= ITEM_JEWEL_OF_CLEANSING;
}

// The server decides (OpenMU's EquipmentJewelConsumeHandlerPlugIn): an item which can't get luck or another excellent
// option by its definition leaves the jewel unused.
bool EquipmentJewelAppliesTo(const ITEM* pJewel, const ITEM* pItem)
{
    const int slot = ItemAttribute[pItem->Type].m_byItemSlot;
    if (slot >= MAX_EQUIPMENT || GameLogic::Items::IsAmmunitionType(pItem->Type) || pItem->bPeriodItem)
    {
        return false;
    }
    const bool upgradable = slot < EQUIPMENT_HELPER && !GameLogic::Items::IsDarkLordPet(pItem);
    switch (pJewel->Type)
    {
    case ITEM_JEWEL_OF_LUCK:
        return upgradable && !pItem->HasLuck;
    case ITEM_JEWEL_OF_EXCELLENT:
        return slot != EQUIPMENT_HELPER && !GameLogic::Items::IsDarkLordPet(pItem);
    case ITEM_JEWEL_OF_SOCKET:
        return pItem->SocketCount < MAX_SOCKETS;
    case ITEM_JEWEL_OF_LEVEL:
        return upgradable && pItem->Level >= LevelJewelMinTargetLevel && pItem->Level < LevelJewelMaxTargetLevel;
    case ITEM_JEWEL_OF_MYSTERY:
        return pItem->RarityCount < MAX_ITEM_RARITIES;
    case ITEM_JEWEL_OF_REBIRTH:
        return GameLogic::Items::HasRerollableRarity(*pItem);
    case ITEM_JEWEL_OF_CLEANSING:
        return pItem->RarityCount > 0;
    default:
        return false;
    }
}

bool IsJewelTarget(const ITEM* pItem)
{
    if (pItem->Type > ITEM_WINGS_OF_DARKNESS && !GameLogic::Items::IsWingItem(pItem))
    {
        return false;
    }
    return !GameLogic::Items::IsAmmunitionType(pItem->Type);
}

} // namespace

bool UI::Inventory::IsFenrirHornRepair(const ITEM* pJewel, const ITEM* pItem)
{
    return pJewel->Type == ITEM_JEWEL_OF_BLESS && pItem->Type == ITEM_HORN_OF_FENRIR &&
           pItem->Durability != FenrirFullDurability;
}

bool UI::Inventory::JewelAppliesTo(const ITEM* pJewel, const ITEM* pItem)
{
    if (IsEquipmentJewel(pJewel))
    {
        return EquipmentJewelAppliesTo(pJewel, pItem);
    }
    if (!IsJewelType(pJewel))
    {
        return false;
    }
    if (UI::Inventory::IsFenrirHornRepair(pJewel, pItem))
    {
        return true;
    }
    if (GameLogic::Items::IsLuckyItemType(pItem->Type))
    {
        return LuckyItemPotionAppliesTo(pJewel, pItem);
    }
    if (IsLuckyItemPotion(pJewel))
    {
        return false;
    }
    if (!IsJewelTarget(pItem))
    {
        return false;
    }
    if ((pJewel->Type == ITEM_JEWEL_OF_BLESS && pItem->Level >= BlessMaxTargetLevel) ||
        (pJewel->Type == ITEM_JEWEL_OF_SOUL && pItem->Level >= SoulMaxTargetLevel))
    {
        return false;
    }
    if (pJewel->Type == ITEM_JEWEL_OF_HARMONY)
    {
        return HarmonyAppliesTo(pItem);
    }
    if (GameLogic::Items::IsRefineStone(pJewel))
    {
        return RefineStoneAppliesTo(pItem);
    }
    return true;
}

const char* UI::Inventory::DropPreviewClass(const DropCell& cell)
{
    if (cell.boxOffGrid)
    {
        return "drop-invalid";
    }
    if (cell.occupied)
    {
        return cell.dropActsOnIt ? "drop-valid" : "drop-invalid";
    }
    return cell.gridRefuses ? "drop-blocked" : "drop-free";
}
