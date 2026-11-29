// RoadGraph.h - the road network of a battle map.
//
// Crossings (GraphNode) are joined by roads made of way points. Squads walk
// along the roads. LevelLogic finds the shortest road path between any two
// points of the map.
#pragma once

#include "game/sim/base/Point2D.h"
#include "game/sim/level/LevelKeys.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace takeover {

    class KeyNode;
    class Road;

    /// Scratch data of the shortest path search on a crossing.
    struct PathSearchData {
        PathSearchData() { reset(); }
        void reset() { distance = 999999, roads.clear(); }

        double distance = 999999;  ///< Best distance found from the start.
        std::vector<Road*> roads;  ///< Roads touching the crossing.
    };

    /// A crossing.
    struct GraphNode {
        explicit GraphNode(std::shared_ptr<NodeKey> key) : description(std::move(key)) {}

        Point2D pos;
        PathSearchData search;

        /// The location (a stronghold and its build places) it belongs to, or -1.
        int locationNum = -1;
        std::shared_ptr<NodeKey> description;
    };

    /// A road between two crossings.
    class Road {
    public:
        explicit Road(std::shared_ptr<RoadKey> key) : description(std::move(key)) {}

        /// The crossing at the other end.
        [[nodiscard]] const std::shared_ptr<NodeKey>& otherEnd(const std::shared_ptr<NodeKey>& end) const {
            return end == nodeA ? nodeB : nodeA;
        }

        /// Length of the way points line.
        [[nodiscard]] double computeLength() const;

        std::vector<Point2D> wayPoints; ///< From nodeA to nodeB.
        double length = 0;
        std::shared_ptr<NodeKey> nodeA;
        std::shared_ptr<NodeKey> nodeB;
        std::shared_ptr<RoadKey> description;
    };

    /// Another stronghold as seen from a stronghold: the road path and its
    /// length.
    struct NodeLink {
        std::optional<std::vector<Point2D>> path;
        KeyNode* keyNode = nullptr;
        double dist = 0;
    };

    /// The point of the road network closest to a point.
    struct RoadPoint {
        Point2D point;
        double distance2 = 9999999; ///< Squared distance.
        Road* road = nullptr;
        int roadIndex0 = -1; ///< Way points around the point.
        int roadIndex1 = -1;

        void set(const Point2D& p, double d2, Road* r, int index0 = -1, int index1 = -1) {
            point = p, distance2 = d2, road = r, roadIndex0 = index0, roadIndex1 = index1;
        }

        /// Keeps `other` if it is closer. Returns true if it was.
        bool keepCloser(const RoadPoint& other) {
            if (distance2 > other.distance2) {
                *this = other;
                return true;
            }

            return false;
        }

        [[nodiscard]] std::string toString() const;
    };

    /// Shortest routes from one crossing to the two ends of a road.
    struct RoutesToRoad {
        GraphNode* from = nullptr;
        GraphNode* nodeA = nullptr;
        GraphNode* nodeB = nullptr;  ///< Like the original, set to nodeA as well.
        std::vector<Road*> routeToA;
        std::vector<Road*> routeToB;
        double lengthToA = 0;
        double lengthToB = 0;
    };

} // namespace takeover
