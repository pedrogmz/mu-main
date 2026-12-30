#include "stdafx.h"
#include "Engine/Object/ItemTooltipParts.h"

#include <algorithm>
#include <array>

namespace
{
struct TextPart
{
    std::string_view textName;
    ItemTooltipPart part;
};

constexpr std::array TextParts{
    TextPart{"numberOfItems", ItemTooltipPart::Stat},
    TextPart{"life", ItemTooltipPart::Stat},
    TextPart{"oneHandedDamage", ItemTooltipPart::Stat},
    TextPart{"twoHandedDamage", ItemTooltipPart::Stat},
    TextPart{"wizardryDamage", ItemTooltipPart::Stat},
    TextPart{"defense", ItemTooltipPart::Stat},
    TextPart{"magicDefense", ItemTooltipPart::Stat},
    TextPart{"blockRate", ItemTooltipPart::Stat},
    TextPart{"attackSpeed", ItemTooltipPart::Stat},
    TextPart{"walkSpeed", ItemTooltipPart::Stat},
    TextPart{"durability", ItemTooltipPart::Stat},
    TextPart{"iceResistance", ItemTooltipPart::Stat},
    TextPart{"poisonResistance", ItemTooltipPart::Stat},
    TextPart{"lightningResistance", ItemTooltipPart::Stat},
    TextPart{"fireResistance", ItemTooltipPart::Stat},
    TextPart{"earthResistance", ItemTooltipPart::Stat},
    TextPart{"windResistance", ItemTooltipPart::Stat},
    TextPart{"waterResistance", ItemTooltipPart::Stat},
    TextPart{"requiredLevel", ItemTooltipPart::RequiredLevel},
    TextPart{"requiredStrength", ItemTooltipPart::RequiredStrength},
    TextPart{"requiredDexterity", ItemTooltipPart::RequiredAgility},
    TextPart{"requiredVitality", ItemTooltipPart::RequiredVitality},
    TextPart{"requiredEnergy", ItemTooltipPart::RequiredEnergy},
    TextPart{"requiredLeadership", ItemTooltipPart::RequiredCommand},
    TextPart{"lacking", ItemTooltipPart::Missing},
};
} // namespace

ItemTooltipPart Engine::Items::PartOfTooltipText(std::string_view textName)
{
    const auto found = std::ranges::find(TextParts, textName, &TextPart::textName);
    return found != TextParts.end() ? found->part : ItemTooltipPart::Other;
}
