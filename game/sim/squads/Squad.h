// Squad.h - a squad's orders and behaviour.
//
// State machine of the whole squad:
//   Idle      standing. Fights enemies that come close
//   Moving    follows a road path to a destination
//   Fighting  every soldier picks the best target nearby
//   Dead      every soldier is dead
//   Holding   keeps a formation point (spells, rally)
//   Inside    garrisoned in a stronghold: heals, repairs it
// Orders and situations arrive as prioritized events (see the EV_ constants),
// the strongest one per frame is processed.
#pragma once

#include "game/sim/base/TypedKey.h"
#include "game/sim/squads/SquadBase.h"

#include <memory>
#include <optional>
#include <vector>

namespace takeover {

    class ISquadLevel;

    /// The key of a squad.
    class SquadKey : public TypedKey {
    public:
        SquadKey() : TypedKey("sqd") {}
    };

    /// What a squad is created from.
    struct SquadDef {
        virtual ~SquadDef() = default;
        ISquadLevel* level = nullptr;
        std::shared_ptr<CombatantKey> owner;
        ArmyStatBonus armyStatBonus;
        const ArmyStat* armyStat = nullptr;
    };

    class Squad : public SquadBase {
    public:
        // States.
        static constexpr int STATE_IDLE = 0;
        static constexpr int STATE_MOVING = 1;
        static constexpr int STATE_FIGHTING = 2;
        static constexpr int STATE_DEAD = 3;
        static constexpr int STATE_HOLDING = 4;
        static constexpr int STATE_INSIDE = 5;

        // Events, by priority.
        static constexpr int EV_HOLD = 60;
        static constexpr int EV_NEW_DESTINATION = 30;
        static constexpr int EV_ARRIVED = 1000;
        static constexpr int EV_ENTER_NODE = 1100;
        static constexpr int EV_MOVE = 1200;
        static constexpr int EV_MOVE_HOME = 1300;
        static constexpr int EV_ENEMY_NEAR = 1500;
        static constexpr int EV_FIGHT = 1700;
        static constexpr int EV_ALL_DEAD = 2000;

        Squad() = default;
        Squad& init(const SquadDef& def);

        [[nodiscard]] const SquadKey& getKey() const { return *key_; }
        [[nodiscard]] ISquadLevel* getLevelLogic() const { return level_; }

        // /----- ORDERS -----/

        bool commandMove(const Point2D& point);
        bool commandMoveHome(const Point2D& point);
        void commandGotoPoint(const Point2D& point) { commandMoveHome(point); }
        void setHoldPoint(std::optional<Point2D> point) { holdPoint_ = point; }
        [[nodiscard]] const std::optional<Point2D>& getHoldPoint() const { return holdPoint_; }
        /// Garrisons the squad in a stronghold.
        void enterNode(KeyNode& node);
        bool postEvent(int event);
        bool postArrived() { return postEvent(EV_ARRIVED); }

        // /----- STATE -----/

        [[nodiscard]] int getFSMState() const { return state_; }
        [[nodiscard]] bool isIdle() const { return state_ == STATE_IDLE; }
        [[nodiscard]] bool isHolding() const { return state_ == STATE_HOLDING; }
        /// Every soldier is dead and no corpse is shown any more: the level can
        /// remove the squad.
        [[nodiscard]] bool isReadyToRemove() const { return readyToRemove_; }
        [[nodiscard]] int aliveCount() const { return aliveCount_; }
        [[nodiscard]] bool isFighting() const { return state_ == STATE_FIGHTING; }
        [[nodiscard]] bool isInside() const { return state_ == STATE_INSIDE; }
        [[nodiscard]] bool isDead() const { return state_ == STATE_DEAD; }
        /// Can a squad of `race` attack this one?
        [[nodiscard]] bool isAttackableBy(Race race) const;

        /// Is `other` within engagement distance?
        [[nodiscard]] bool canEngage(Squad& other) const;
        [[nodiscard]] double getRadius() const { return 25; }
        [[nodiscard]] double engageDistance() const;
        [[nodiscard]] int lastWaypointIndex() const;
        [[nodiscard]] const std::vector<Point2D>* getPath() const { return path_ ? &*path_ : nullptr; }
        [[nodiscard]] const std::optional<Point2D>& getDestination() const { return destination_; }

        void customUpdate(double dt) override;
        void customDispose() override;

        void update(double dt) override;
        void notifySquadAtPosition();
        void moraleChanged(MoraleStatus status) override;

        /// The enemy stronghold in reach, cached for the frame.
        KeyNode* nearestEnemyNode();

        /// Enemy squads in reach, cached for the frame.
        const std::vector<Squad*>& nearbyEnemySquads();

    protected:
        void registryUnitEvents(Unit& unit) override;
        void changeFSMState(int state);
        void handleEvent(int state, int event);
        void updateState(int state, double dt);
        void updateFSM(double dt);
        void updateIdle(double dt);
        void updateHolding(double dt);
        void updateFighting(double dt);
        void updateMoving(double dt);
        void updateInside(double dt);
        [[nodiscard]] bool allArrived();        ///< include
        void clearCaches() { enemySquads_.reset(), enemyNode_ = nullptr, enemyNodeCached_ = false; }
        /// Keeps the soldiers apart and away from the enemy stronghold.
        void separateUnits(double dt);
        bool postHold() { return postEvent(EV_HOLD); }
        void enterIdle() { stopAll(); }
        void enterHolding() { setFormationTarget(*holdPoint_); }
        void enterFighting();
        void enterMoving();
        void enterInside();
        virtual void enterDead() {}
        void nextWaypoint();

        /// The best target for a soldier: close enemies, preferring those that
        /// attack it, spreading the squad's attacks.
        int chooseTargetFor(Unit& unit);
        void stopUnitsFighting();
        void markRetargetNode() { retargetNodeOnArrival_ = true; }
        void onUnitDamaged(int, BaseObject* sender, const std::any& attackerId);
        void postFight() { postEvent(EV_FIGHT); }
        void initFSM();
        int destinationForRole();
        [[nodiscard]] std::optional<SquadState> actionStatus(int state) const;
        void clearMovement();
        bool chooseTarget(Unit& unit);
        void checkEnemies();
        void checkDeath();
        void stopMoving();

        std::optional<std::vector<Squad*>> enemySquads_; ///< Cache.
        KeyNode* enemyNode_ = nullptr;          ///< Cache.
        bool enemyNodeCached_ = false;
        std::optional<std::vector<Point2D>> path_;
        std::optional<Point2D> destination_;
        std::optional<Point2D> holdPoint_;
        int pathIndex_ = 0;
        bool readyToRemove_ = false;
        int aliveCount_ = 0;
        bool retargetNodeOnArrival_ = false;
        std::optional<Point2D> pendingDestination_;
        std::shared_ptr<SquadKey> key_;
        int state_ = STATE_IDLE;
        int pendingEvent_ = 0;
        ISquadLevel* level_ = nullptr;
        bool allArrived_ = false;
        double nextHealTime_ = 0;
        int healAmount_ = 0;
    };

    /// What a squad asks the level.
    class ISquadLevel {
    public:
        virtual ~ISquadLevel() = default;

        /// The squad reached an enemy or neutral stronghold: may it go in?
        virtual bool tryEnterNode(Squad& squad) = 0;

        /// The squad stopped outside any stronghold.
        virtual void onSquadStopped(Squad& squad) = 0;
        virtual void onSquadMoraleChanged(Squad& squad, MoraleStatus status) = 0;
        virtual Point2D positionOfNode(const TypedKey& node) = 0;
        virtual KeyNode* nodeAt(const Point2D& point) = 0;

        /// The enemy stronghold the squad can attack from where it is.
        virtual KeyNode* enemyNodeInRange(Squad& squad) = 0;

        /// Enemy squads close enough to fight.
        virtual std::vector<Squad*> enemySquadsInRange(Squad& squad) = 0;

        /// Road path between two points.
        virtual std::optional<std::vector<Point2D>> findPath(const Point2D& from, const Point2D& to) = 0;
    };

} // namespace takeover
