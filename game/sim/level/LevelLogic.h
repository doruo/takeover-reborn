// LevelLogic.h - the rules of a battle, without any display.
//
// LevelLogic owns everything of a battle: combatants, squads, strongholds,
// build places, chests, the road graph and the banners. Each frame it
// updates them, recomputes incomes when ownership changes, removes dead
// squads, and decides victory or defeat. Squads ask it about the world
// through the ISquadLevel interface.
//
// The class chain of a battle is
//     LevelLogic -> LevelAi (computer players), shown by Level (display and input)
#pragma once

#include "engine/core/Tween.h"
#include "game/sim/base/BaseObject.h"
#include "game/sim/base/TypedKey.h"
#include "game/sim/battle/Combatant.h"
#include "game/sim/battle/MissionStats.h"
#include "game/sim/level/KeyNode.h"
#include "game/sim/level/NodeContent.h"
#include "game/sim/level/RoadGraph.h"
#include "game/sim/squads/Squad.h"

#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace takeover {

    class Spell;
    class SpellInfo;

    class Spell;
    struct SplashArea;

    /// Something living on the battlefield for a while, such as a banner.
    class ILevelObject {
    public:
        virtual ~ILevelObject() = default;
        virtual void update(double dt) = 0;
        [[nodiscard]] virtual bool isFinished() const = 0;
        [[nodiscard]] virtual const TypedKey& getKey() const = 0;
        virtual void dispose() = 0;
    };

    /// A spell effect that lasts a while, updated with the level objects.
    /// Spells act at moments set by their animations (a fireball lands when
    /// its fall ends, a banner heals every half second while it stands), and
    /// the timer keeps that rhythm without the display.
    class SpellTimer : public ILevelObject {
    public:
        SpellTimer(double seconds, std::function<void()> onEnd, std::function<void(double)> onUpdate)
            : timeLeft_(seconds), onEnd_(std::move(onEnd)), onUpdate_(std::move(onUpdate)) {}

        void update(double dt) override {
            if (timeLeft_ < 0)
                finished_ = true;

            timeLeft_ -= dt;

            if (onUpdate_)
                onUpdate_(dt);
        }

        [[nodiscard]] bool isFinished() const override { return finished_; }
        [[nodiscard]] const TypedKey& getKey() const override { return key_; }

        void dispose() override {
            if (auto end = std::exchange(onEnd_, nullptr))
                end();
        }

    private:
        double timeLeft_;
        bool finished_ = false;
        TypedKey key_{"vsleff"}; // numbered with the display effects, so they keep their order
        std::function<void()> onEnd_;
        std::function<void(double)> onUpdate_;
    };

    /// Calls `f` on every object of a storage. The keys are taken first, so
    /// `f` may remove objects (like the original Haxe map iterators).
    /// Each object is held by a copy of its pointer while `f` runs: when `f`
    /// removes it from the storage, it stays alive until `f` returns.
    template <typename T, typename F>
    void forEachObject(const KeyedStorage<T>& storage, F&& f) {
        std::vector<int> keys;
        keys.reserve(storage.objects().size());

        for (const auto& entry : storage.objects())
            keys.push_back(entry.first);

        for (const int key : keys) {
            const auto it = storage.objects().find(key);

            if (it == storage.objects().end() || !it->second)
                continue;

            const std::shared_ptr<T> object = it->second;
            f(object);
        }
    }

    /// What the display wants to know about the battle. Every method does
    /// nothing by default, and nothing in here may change the game.
    class LevelObserver {
    public:
        virtual ~LevelObserver() = default;

        // Spells.
        virtual void playSpellSound(const SpellInfo& /*spell*/) {}
        virtual void showEffect(const std::string& /*clip*/, const Point2D& /*at*/, bool /*onGround*/ = false) {}
        virtual void showExplosion(const std::string& /*clip*/, const Point2D& /*at*/) {}
        virtual void showAnimation(const std::string& /*clip*/, const Point2D& /*at*/, double /*seconds*/) {}
        virtual void showBanner(const Spell& /*spell*/) {}
        virtual void onBannerRaised(const Spell& /*spell*/) {}
        virtual void showFireball(const Point2D& /*at*/, double /*delay*/, double /*seconds*/) {}
        virtual void showFireballLanded(const Point2D& /*at*/) {}
        virtual void showIceBlast(const Spell& /*spell*/, double /*seconds*/) {}
        virtual void announceUltimate(Combatant& /*caster*/, const SpellInfo& /*ultimate*/) {}
        virtual void onUltimateReleased(const SpellInfo* /*ultimate*/) {}
        virtual void onSpellCast() {}

        // Squads.
        virtual void onSquadMade(const std::shared_ptr<Squad>& /*squad*/) {} ///< Before its init.
        virtual void onSquadReady(Squad& /*squad*/) {}                       ///< After its init.
        virtual void onSquadBought(Squad& /*squad*/) {}
        virtual void onSquadSpawned(Squad& /*squad*/) {}
        virtual void onSquadKilled(Squad& /*squad*/) {}                      ///< Before it leaves.
        virtual void showAvatar(Squad& /*avatar*/) {}
        virtual void onSplash(const SplashArea& /*area*/, const ArmyStat* /*attacker*/) {}

        // Strongholds and buildings.
        virtual void onNodeCaptured(KeyNode& /*node*/) {}
        virtual void onNodeChecked(KeyNode& /*node*/, bool /*changed*/) {}
        virtual void onSupplyBuilt(Combatant& /*owner*/, SupplyBuildingType /*type*/) {}
        virtual void onBuildingRazed(NodeContent& /*place*/) {}
        virtual void onChestCollected(Squad& /*squad*/, Chest& /*chest*/) {}

        // Players.
        virtual void onIncomes() {} ///< Every second.
        virtual void onStatisticsChanged() {}
    };

    class LevelLogic : public BaseObject, public ISquadLevel {
    public:
        /// Tells the display what happens. It must outlive the battle or detach.
        void setDisplay(LevelObserver* display) { display_ = display != nullptr ? display : &noDisplay_; }

        /// The battlefield is drawn squashed vertically by this factor.
        static constexpr double Y_KOEFF = 2;

        LevelLogic() = default;
        explicit LevelLogic(std::shared_ptr<MissionResult> result) { init(std::move(result)); }
        LevelLogic& init(std::shared_ptr<MissionResult> result);

        /// One frame: strongholds, squads, banners.
        void update(double dt) override;

        // /----- I SQUAD LEVEL -----/

        bool tryEnterNode(Squad& squad) override;
        void onSquadStopped(Squad& squad) override;
        void onSquadMoraleChanged(Squad& squad, MoraleStatus status) override;
        Point2D positionOfNode(const TypedKey& node) override;
        KeyNode* nodeAt(const Point2D& point) override;
        KeyNode* enemyNodeInRange(Squad& squad) override;
        std::vector<Squad*> enemySquadsInRange(Squad& squad) override;
        std::optional<std::vector<Point2D>> findPath(const Point2D& from, const Point2D& to) override;

        // /----- SETUP -----/

        void addCombatant(std::shared_ptr<Combatant> combatant);
        void addSquad(std::shared_ptr<Squad> squad);
        void setLocationOwner(int location, Race race);

        /// Computes the road links between all the strongholds.
        void linkKeyNodes();

        /// Recomputes the stronghold stats of a combatant with its edicts.
        void reinitNodes(Combatant* combatant);
        void clearNodeIncomes(Combatant* combatant);

        // /----- QUERIES -----/

        [[nodiscard]] MissionResult* getMissionResult() const { return result_.get(); }
        [[nodiscard]] const std::shared_ptr<MissionResult>& getMissionResultPtr() const { return result_; }
        [[nodiscard]] KeyedStorage<Combatant>& getCombatants() { return combatants_; }
        [[nodiscard]] KeyedStorage<Squad>& getSquads() { return squads_; }
        [[nodiscard]] KeyedStorage<KeyNode>& getKeyNodes() { return keyNodes_; }
        [[nodiscard]] KeyedStorage<Chest>& getChests() { return chests_; }
        [[nodiscard]] KeyedStorage<NodeContent>& getBuildPlaces() { return buildPlaces_; }
        [[nodiscard]] KeyedStorage<GraphNode>& getGraphNodes() { return graphNodes_; }
        [[nodiscard]] KeyedStorage<Road>& getRoads() { return roads_; }
        [[nodiscard]] KeyedStorage<ILevelObject>& getLevelObjects() { return levelObjects_; }
        [[nodiscard]] const std::vector<std::optional<Race>>& getLocationOwners() const { return locationOwners_; }
        [[nodiscard]] std::optional<Race> getLocationOwnerRace(int location) const;

        /// The owner of the location of a crossing.
        [[nodiscard]] Combatant* getLocationOwner(const NodeKey& node);
        [[nodiscard]] Combatant* getCombatantByRace(Race race);
        [[nodiscard]] Combatant* getCombatant(const CombatantKey* key) { return combatants_.getObject(key); }
        [[nodiscard]] Combatant* getPlayer() { return combatants_.getObject(playerKey_.get()); }
        [[nodiscard]] const std::shared_ptr<CombatantKey>& getPlayerKey() const { return playerKey_; }
        void setPlayerKey(std::shared_ptr<CombatantKey> key) { playerKey_ = std::move(key); }
        /// The combatant's stronghold closest to a point.
        [[nodiscard]] KeyNode* nearestOwnNode(const Combatant& combatant, const Point2D& point);
        [[nodiscard]] KeyNode* findKeyNode(const NodeKey& node);
        [[nodiscard]] std::vector<std::shared_ptr<KeyNode>> keyNodesOf(const CombatantKey* owner);
        [[nodiscard]] std::vector<std::shared_ptr<KeyNode>> keyNodesNotOf(const CombatantKey* owner);
        [[nodiscard]] std::vector<NodeContent*> buildPlacesAt(int location);
        [[nodiscard]] std::vector<Squad*> defendersOf(const NodeKey& node);
        [[nodiscard]] std::vector<Squad*> squadsOfNode(const NodeKey& node);
        [[nodiscard]] std::vector<Road*> roadsOf(const NodeKey& node);
        [[nodiscard]] GraphNode* nearestGraphNode(const Point2D& point);
        [[nodiscard]] RoadPoint nearestRoadPoint(const Point2D& point);

        /// Road path between two points, or nothing if `to` is farther than
        /// sqrt(maxDistance2)... from the roads.
        [[nodiscard]] std::optional<std::vector<Point2D>> findRoadPath(const Point2D& from, const Point2D& to,
                                                                       double maxDistance2);
        /// Road path between two crossings.
        [[nodiscard]] std::vector<Point2D> findNodePath(GraphNode& from, GraphNode& to);

        /// Road length between two strongholds.
        [[nodiscard]] double roadDistance(const KeyNode& a, const KeyNode& b);

        /// Supply used by a combatant's living squads.
        [[nodiscard]] int armyUpkeep(const CombatantKey* owner);

        // /----- ACTIONS -----/

        bool buySquad(std::shared_ptr<Squad> squad, Combatant& combatant);

        /// A new squad, not yet in the battle. `owner` is null for monsters.
        std::shared_ptr<Squad> makeSquad(const std::shared_ptr<CombatantKey>& owner, const ArmyStat& stat,
                                         const ArmyStatBonus& bonus);

        /// A new squad put in the battle.
        std::shared_ptr<Squad> createSquad(const std::shared_ptr<CombatantKey>& owner, const ArmyStat& stat,
                                           const ArmyStatBonus& bonus);

        /// The colors of the map's hit mask (0xRRGGBB, width x height, row by
        /// row). White is open ground, red is under a building.
        void setHitMask(int width, int height, std::vector<std::uint32_t> colors);
        [[nodiscard]] std::uint32_t hitColorAt(int x, int y) const;
        [[nodiscard]] bool isHitColor(int x, int y, std::uint32_t color = 0xFFFFFF) const { return hitColorAt(x, y) == color; }

        /// Runs `onEnd` in `seconds`, and `onUpdate` every frame until then.
        void addTimer(double seconds, std::function<void()> onEnd, std::function<void(double)> onUpdate = {});

        /// Runs `onEnd` once a clip of `milliseconds` has played, at the end
        /// of the frame like the announcements of the ultimate powers.
        void addAnnouncement(double milliseconds, std::function<void()> onEnd);

        /// The end of the frame, after the display (see addAnnouncement).
        void lateUpdate(double dt);

        /// The combatant of the unit's race buys a squad of it in `node`.
        std::shared_ptr<Squad> buyUnit(const ArmyStat* stat, KeyNode& node);
        void buildSupplyBuilding(NodeContent& place, SupplyBuildingType type);

        /// Builds on `place` if it is empty.
        bool tryBuySupply(NodeContent& place, SupplyBuildingType type);
        virtual void captureNode(const std::shared_ptr<CombatantKey>& newOwner, KeyNode& node);
        virtual void castUltimateSpell(Combatant& combatant) { combatant.castUltimateSpell(); }
        virtual void castSpell(const Spell* spell, Combatant* combatant);
        virtual void killSquad(Squad& squad);

        /// Recomputes every combatant's incomes.
        void refreshAllIncomes();
        void refreshIncome(Combatant* combatant);

        /// Stone worms: damages the enemy strongholds in a circle.
        void damageNodesInRadius(const Point2D& point, double radius, int percent, const CombatantKey* owner);

        /// Damages the enemy soldiers in a circle by min..max percent of their
        /// HP.
        void damageUnitsInRadius(int minPercent, int maxPercent, int radius, const Point2D& point, Race race);

        /// Hits every soldier of each enemy squad touched by the area.
        void applySplashToSquads(const SplashArea& area, std::optional<Race> race);

        /// Hits the soldiers in the area, pushing them back unless `noPush`.
        /// Friends too with `friendlyFire`.
        void applySplash(const SplashArea& area, std::optional<Race> race, bool noPush = false, bool friendlyFire = false);

    protected:
        void customDispose() override;

        /// Has the stronghold changed state since the last check?
        bool checkNodeState(KeyNode& node);

        void updateLevelObjects(double dt);
        void updateSquads(double dt);
        void updateNodes(double dt);

        /// A stronghold was hit: its owner's squads that guard it strike back.
        void tryCounterStrike(KeyNode& node, int attackerSquadId);
        void onSplashAttack(int, BaseObject*, const std::any& data);
        void resetBuildPlacesOf(KeyNode& node);

        /// Victory when the player owns every stronghold, defeat when none.
        void checkMissionOver();

        // Shortest paths on the road graph (a plain recursive relaxation).
        void resetPathSearch();
        void resetDistances();
        void resetSearch();
        void propagateDistances(GraphNode& node, GraphNode& target, double distance);
        Road* bestRoadBack(GraphNode& node);
        std::vector<Road*> routeTo(GraphNode& node);
        static double routeLength(const std::vector<Road*>& route);
        RoutesToRoad routesToRoad(GraphNode& from, GraphNode& a, GraphNode& b);
        std::vector<Point2D> appendRoutePoints(const std::vector<Road*>& route, GraphNode& from,
                                               std::vector<Point2D> points = {});
        static void appendRoadPoints(std::vector<Point2D>& points, const Road& road, int index0, int index1,
                                     bool towardA);
        std::shared_ptr<NodeLink> makeLink(KeyNode& from, KeyNode& to);

        GraphNode* graphNode(const NodeKey* key) { return graphNodes_.getObject(key); }

        std::shared_ptr<MissionResult> result_;
        KeyedStorage<ILevelObject> levelObjects_; ///< Banners.
        std::vector<std::shared_ptr<kiln::Tween>> announcements_;
        LevelObserver noDisplay_;
        LevelObserver* display_ = &noDisplay_;
        std::vector<std::uint32_t> hitMask_;
        int hitMaskWidth_ = 0;
        int hitMaskHeight_ = 0;
        KeyedStorage<Squad> squads_;
        KeyedStorage<Road> roads_;
        std::shared_ptr<CombatantKey> playerKey_;
        KeyedStorage<GraphNode> graphNodes_;

        /// Owner of each location.
        std::vector<std::optional<Race>> locationOwners_;
        KeyedStorage<KeyNode> keyNodes_;
        KeyedStorage<Combatant> combatants_;
        KeyedStorage<Chest> chests_;
        KeyedStorage<NodeContent> buildPlaces_;
    };

} // namespace takeover
