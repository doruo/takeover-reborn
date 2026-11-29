// LevelParser.h - builds a Level from the map clips.
//
// Each map comes with a "Level<N>GraphMarkersClass" clip whose children are
// markers: "l<location>nd_<id>" crossings (some of them strongholds, chests,
// build places or an ogre), and "ed_<idA>_<idB>" roads whose children are
// the way points.
#pragma once

#include "game/level/Level.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace takeover {

    class LevelParser {
    public:
        /// Builds the level of a battle.
        static std::shared_ptr<Level> parse(const BattleDef& def);

    private:
        LevelParser() = default;
        void init(const BattleDef& def);
        void parseMarkers(kiln::DisplayObjectContainer& markers); ///< parse
        void addNode(kiln::DisplayObject& marker);
        void addRoad(kiln::DisplayObject& marker);

        /// Puts the map objects and the buildings in the battlefield layer.
        void fillLayer();

        std::map<std::string, std::shared_ptr<GraphNode>> nodes_; ///< By marker id.
        std::shared_ptr<Level> level_;
        std::vector<int> locationViews_;
        TOResManager* resources_ = nullptr;
    };

} // namespace takeover
