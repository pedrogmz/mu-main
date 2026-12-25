#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace Rml
{
class DataModelConstructor;
}

namespace mu::ui::window
{
    // One warp destination. The four text cells are pre-formatted by C++ (the required level is
    // the class-adjusted one, not _ReqInfo.iReqLevel); the four flags are the meaning behind
    // native's per-cell SetTextColor() calls, so each theme owns the colour.
    struct MoveCommandRowEntry
    {
        Rml::String strifeText; // the battle-zone marker, empty on an ordinary map
        Rml::String mapName;
        Rml::String reqLevel;
        Rml::String reqMasterLevelAndResets; // a second line under the level, empty for none
        Rml::String reqZen;
        Rml::String reqZenGrouped; // reqZen with thousands separators
        Rml::String floorText;     // the floor's number, set in a zone's floors only

        bool canMove = false;
        bool levelUnmet = false; // only meaningful while !canMove, same as native
        bool masterLevelOrResetsUnmet = false; // the second line's, as levelUnmet is the level's
        bool zenUnmet = false;

        int index = 0; // position in m_listMoveInfoData, not the map index
    };

    // The warps of one map ("Devias" to "Devias4"), for a theme that shows a row per zone (MoveCommandZones.h).
    struct MoveCommandZoneEntry
    {
        Rml::String name;
        std::vector<MoveCommandRowEntry> floors; // never empty
        bool hasFloors = false;                  // more than one
        bool canMove = false;                    // to any of the floors
        bool hasSecondLine = false;              // a floor needs a master level or resets
    };

    struct MoveCommandRmlModel
    {
        float textPx = 0.f; // native text size in physical px (RmlNativeTextSize.h)

        std::vector<MoveCommandRowEntry> rows;
        std::vector<MoveCommandZoneEntry> zones; // the same warps by zone
        Rml::String heroZenText;                 // the character's zen, with thousands separators

        // Set once at BuildRmlUi() time -- static I18N strings, same "set once after modelCreated"
        // pattern QuestProgressRmlModel's own labels use.
        Rml::String titleText;
        Rml::String headStrife;
        Rml::String headMap;
        Rml::String headLevel;
        Rml::String headZen;
        Rml::String closeText;
        Rml::String shortTitleText;
        Rml::String headFloor;
        Rml::String gensText;
        Rml::String zenLabel;
    };

    // The model's fields as move_command.rml binds them (the window adds its event callbacks).
    void BindMoveCommandFields(Rml::DataModelConstructor& c, MoveCommandRmlModel& model);
}
