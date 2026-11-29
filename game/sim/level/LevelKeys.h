// LevelKeys.h - keys naming the parts of a battle map.
#pragma once

#include "game/sim/base/TypedKey.h"

namespace takeover {

    /// A crossing of the road graph.
    class NodeKey : public TypedKey {
    public:
        NodeKey() : TypedKey("node") {}
    };

    /// A road between two crossings.
    class RoadKey : public TypedKey {
    public:
        RoadKey() : TypedKey("road") {}
    };

    /// What stands on a crossing: stronghold, build place, chest.
    class NodeContentKey : public TypedKey {
    public:
        NodeContentKey() : TypedKey("ndcntnt") {}
    };

} // namespace takeover
