#include "game/level/LevelParser.h"

#include "engine/assets/Symbols.h"
#include "game/sim/battle/ArmyStat.h"

#include "engine/display/MovieClip.h"

#include <cstdio>

namespace takeover {

    std::shared_ptr<Level> LevelParser::parse(const BattleDef& def) {
        LevelParser parser;
        parser.init(def);

        return parser.level_;
    }

    void LevelParser::init(const BattleDef& def) {
        const int levelNum = def.levelUID;

        resources_ = def.resources;
        level_ = std::make_shared<Level>();
        level_->init(def);

        const std::string mapClass = "Level" + std::to_string(levelNum) + "Class";
        std::shared_ptr<kiln::MovieClip> markers = kiln::symbols::create("Level" + std::to_string(levelNum) + "GraphMarkersClass");
        parseMarkers(*markers);

        LevelLandDef landDef;
        landDef.mapClass = mapClass;
        landDef.locationViews = locationViews_;

        level_->land().init(landDef);
        level_->land().redraw();

        fillLayer();
        level_->battle().refreshAllIncomes();
        level_->assembleView();
        level_->battle().linkKeyNodes();
    }

    void LevelParser::parseMarkers(kiln::DisplayObjectContainer& markers) {

        // Crossings first
        for (int i = 0; i < markers.numChildren(); ++i) {
            kiln::DisplayObject* marker = markers.getChildAt(i);
            if (marker->name().find("nd") != std::string::npos)
                addNode(*marker);
        }

        // roads between them
        for (int i = 0; i < markers.numChildren(); ++i) {
            kiln::DisplayObject* marker = markers.getChildAt(i);
            if (marker->name().find("ed") != std::string::npos)
                addRoad(*marker);
        }
    }

    void LevelParser::addNode(kiln::DisplayObject& marker) {

        const std::string& name = marker.name();
        const std::size_t pos = name.find('_');

        // "l12nd_xxx": location 12. (AS3 int("") is 0.)
        const std::string locationText = pos >= 3 ? name.substr(1, pos - 3) : "";
        const int locationNum = locationText.empty() ? 0 : std::atoi(locationText.c_str());
        const std::string nodeId = name.substr(pos + 1);

        auto node = std::make_shared<GraphNode>(std::make_shared<NodeKey>());
        node->pos = Level::getPosition(marker);
        node->locationNum = locationNum;
        nodes_[nodeId] = node;

        level_->battle().getGraphNodes().addObject(node, *node->description);

        while (static_cast<int>(locationViews_.size()) < locationNum)
            locationViews_.push_back(0);

        // Marker
        if (KeyNodeView::isKeyNodeMarker(marker)) {

            const Race race = KeyNodeView::markerRace(marker);

            if (static_cast<int>(locationViews_.size()) <= locationNum)
                locationViews_.resize(static_cast<std::size_t>(locationNum) + 1, 0);

            locationViews_[static_cast<std::size_t>(locationNum)] = Combatant::raceTableIndex(race);
            level_->battle().setLocationOwner(locationNum, Combatant::raceFromTableIndex(locationViews_[static_cast<std::size_t>(locationNum)]));

            Combatant* owner = level_->battle().getCombatantByRace(race);
            if (owner == nullptr) {
                std::fprintf(stderr, "LevelParser: no combatant for stronghold %s\n", name.c_str());
                return;
            }

            auto view = std::make_shared<StrongholdView>(*resources_, *node, *owner, KeyNodeView::markerType(marker));
            level_->battle().getKeyNodes().addObject(view->nodePtr(), *view->node().description);
            level_->addNodeView(view->node(), view);
        }

        // Chest
        else if (kiln::symbols::isInstance(marker, "NodeChestClass")) {
            auto view = std::make_shared<ChestView>(*node);
            level_->battle().getChests().addObject(view->chestPtr(), *view->chest().description);
            level_->addNodeView(view->chest(), view);
        }

        // Build Place
        else if (kiln::symbols::isInstance(marker, "NodeBuildHereClass")) {
            auto view = std::make_shared<BuildPlaceView>(*resources_, *node);
            level_->battle().getBuildPlaces().addObject(view->nodePtr(), *view->node().description);
            level_->addNodeView(view->node(), view);
        }

        // Ogre
        else if (kiln::symbols::isInstance(marker, "NodeDefenderOgreClass")) {
            // A neutral ogre guarding the place.
            std::shared_ptr<Squad> ogre = level_->battle().createSquad(nullptr, ArmyStat::get("ogre"), ArmyStatBonus{});
            ogre->moveTo(marker.x(), marker.y() * Level::Y_KOEFF);
            level_->iconLayer()->addChild(level_->viewOf(*ogre)->iconPtr());
            ogre->setHoldPoint(ogre->getMainUnit()->getPosition().getCopy());
        }
    }

    void LevelParser::addRoad(kiln::DisplayObject& marker) {

        const std::string& name = marker.name();
        const std::size_t pos = name.find('_');
        const std::size_t pos2 = name.find('_', pos + 1);
        const std::string idA = name.substr(pos + 1, pos2 - pos - 1);
        const std::string idB = name.substr(pos2 + 1);

        auto road = std::make_shared<Road>(std::make_shared<RoadKey>());
        const GraphNode& nodeA = *nodes_.at(idA);
        const GraphNode& nodeB = *nodes_.at(idB);

        road->nodeA = nodeA.description;
        road->nodeB = nodeB.description;
        road->wayPoints.emplace_back(nodeA.pos.x, nodeA.pos.y);

        if (auto* container = dynamic_cast<kiln::DisplayObjectContainer*>(&marker)) {
            for (int i = 0; i < container->numChildren(); ++i) {
                if (auto* point = dynamic_cast<kiln::DisplayObjectContainer*>(container->getChildAt(i)))
                    road->wayPoints.push_back(Level::getPosition(*point));
            }
        }

        road->wayPoints.emplace_back(nodeB.pos.x, nodeB.pos.y);
        road->length = road->computeLength();
        level_->battle().getRoads().addObject(road, *road->description);
    }

    void LevelParser::fillLayer() {

        kiln::RasterGraphicLayer& layer = level_->rasterLayer();

        for (const auto& location : level_->land().allObjectsMatrix()) {

            for (const auto& object : location) {
                layer.addRGLObject(object, kiln::RasterGraphicLayer::LAYER_UNIT);
            }

            for (const auto& [index, node] : level_->battle().getKeyNodes().objects()) {

                auto content = level_->viewOf<StrongholdView>(node.get());
                layer.addRGLObject(content, kiln::RasterGraphicLayer::LAYER_UNIT);

                content->setLocationType(
                    level_->land()
                    .locationView(level_->battle().getGraphNodes()
                    .getObject(node->nodeDescription.get())->locationNum)
                );
            }
        }

        for (const auto& [index, chest] : level_->battle().getChests().objects()) {

            layer.addRGLObject(
                level_->viewOf<ChestView>(chest.get()),
                kiln::RasterGraphicLayer::LAYER_UNIT
            );

            for (const auto& [index, place] : level_->battle().getBuildPlaces().objects()) {

                auto buildPlace = level_->viewOf<BuildPlaceView>(place.get());
                layer.addRGLObject(buildPlace, kiln::RasterGraphicLayer::LAYER_UNIT);

                buildPlace->setLocationType(
                    level_->land()
                    .locationView(
                        level_->battle().getGraphNodes()
                        .getObject(place->nodeDescription.get())->locationNum)
                    );
            }
        }
    }

} // namespace takeover
