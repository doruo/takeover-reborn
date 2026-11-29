// XMLData.h - the list of clips the battle animates.
//
// The original described them as XML snippets: <movie_clip libName=".."/>.
// For each special unit kind it lists the 4 directions x N phases of its
// animations ("RedArchers2Down_Attack"...) and gives the ArmyStat the
// naming rule. Then come buildings, spell effects, cursors and missiles.
#pragma once

#include "engine/raster/ResourceManager.h"

#include <string>
#include <vector>

namespace takeover {

    class ArmyStat;
    enum class Race;
    enum class UnitType;

    class XMLData {
    public:
        /// The single instance, created on first use.
        static XMLData& instance();

        /// "Red", "Green", "Blue", "Purple" or "Gray".
        static std::string raceColor(Race race);

        /// Unit names of the older art set.
        static std::string unitTypeName(UnitType type);

        std::vector<kiln::ClipDef> battleClips;
        std::vector<kiln::ClipDef> preloadClips; ///< Clips rendered at startup.

    private:
        XMLData();

        /// Lists the animations of a special unit and gives it its naming rule.
        void addSpecialUnit(ArmyStat& stat, int animCount, double scale = 1);
        void addAllUnits();
    };

} // namespace takeover
