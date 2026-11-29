// Unit.h - one soldier of a squad.
//
// A small state machine: Stand, Go (walk to its place in the formation),
// Fight (a UnitCombat drives it), Dead (lies there, then fades away).
// Requests to change state arrive as event bits. The strongest one wins at
// the next update (see postEvent). Ranged soldiers also fly one missile at
// a time. An Observer (the display) is told what to show.
#pragma once

#include "game/sim/abilities/AbilityEffects.h"
#include "game/sim/units/ITarget.h"
#include "game/sim/units/UnitBody.h"

#include <memory>
#include <optional>

namespace takeover {

    class UnitCombat;

    /// What a unit is created from.
    struct UnitDef {
        virtual ~UnitDef() = default;
        int squadId = -1; ///< Object id of the squad.
        ArmyStatBonus armyStatBonus;
        const ArmyStat* armyStat = nullptr;
    };

    /// Attack effects dealt around a point.
    struct SplashArea {
        double radius = 0;
        Point2D position;
        int attackerId = 0;
        EffectList effects;

        /// Every victim gets its own copies.
        [[nodiscard]] EffectList copyEffects() const;
    };

    class Unit : public UnitBody, public ITarget {
    public:
        /// What the display wants to know about a soldier. Nothing in here
        /// may change the game.
        class Observer {
        public:
            virtual ~Observer() = default;
            virtual void onFrame(double /*dt*/) {}     ///< Before the unit updates.
            virtual void onStand() {}
            virtual void onGo() {}
            virtual void onSpeedChanged() {}
            virtual void onSpecial() {}
            virtual void onFallDown() {}
            virtual void onBuried() {}                 ///< The corpse goes away.
            virtual void onTurn(int /*facing*/) {}
            virtual void onAttack(int /*attack*/, double /*seconds*/) {} ///< Animation 0 or 1.
            virtual void onStrike() {}                 ///< A melee blow lands.
            virtual void onShot() {}                   ///< A missile leaves.
            virtual void onMissileHit() {}
            virtual void onDispose() {}
        };

        // States.
        static constexpr int STATE_STAND = 0;
        static constexpr int STATE_GO = 1;
        static constexpr int STATE_DEAD = 2;
        static constexpr int STATE_FIGHT = 3;

        // State change requests. The largest pending one is processed.
        static constexpr int EV_RESURRECT = 32768;
        static constexpr int EV_TO_GRAVE = 16384;
        static constexpr int EV_DIE = 8192;
        static constexpr int EV_FIGHT = 1024;
        static constexpr int EV_STOP_FIGHT = 128;
        static constexpr int EV_MOVE = 16;
        static constexpr int EV_ARRIVED = 8;

        static const int EVENT_SPLASH_ATTACK; ///< Data: SplashArea.
        static const int EVENT_DAMAGED;       ///< Data: attacker id.
        static const int EVENT_ATTACKS;       ///< Data: the attacking unit.

        Unit() = default;
        ~Unit() override;
        Unit& init(const UnitDef& def);

        /// Set before init(). The observer must outlive the unit or detach.
        void setObserver(Observer* observer) { observer_ = observer; }

        /// Tells the observer, if any.
        template <typename... Params, typename... Args>
        void notify(void (Observer::*event)(Params...), Args... args) {
            if (observer_ != nullptr)
                (observer_->*event)(args...);
        }

        void update(double dt) override;

        // /----- I TARGET -----/

        void onTargetedBy(Unit&) override {}
        void onMeleeHitBy(Unit& attacker) override;
        void onMissileHitBy(Unit& attacker) override;
        [[nodiscard]] bool isDestroyed() const override { return getHP() <= 0; }
        [[nodiscard]] TargetType getTargetType() const override { return TargetType::Unit; }
        [[nodiscard]] double getHitRadius() const override;
        [[nodiscard]] Point2D getPosition() const override { return {x_, y_}; }

        // /----- STATE -----/

        [[nodiscard]] bool isStanding() const { return state_ == STATE_STAND; }
        [[nodiscard]] bool isGoing() const { return state_ == STATE_GO; }
        [[nodiscard]] bool isDead() const { return state_ == STATE_DEAD; }
        /// Dead and its corpse gone from the battlefield.
        [[nodiscard]] bool isBuried() const { return isDead() && buried_; }
        [[nodiscard]] bool isFighting() const { return state_ == STATE_FIGHT; }
        [[nodiscard]] bool isChasing() const;
        [[nodiscard]] bool isAttackingBuilding() const;
        [[nodiscard]] bool hasArrived() const { return arrived_; }

        /// Facing 0 down, 1 left, 2 up, 3 right, from the last step taken.
        [[nodiscard]] int facing() const { return facing_; }
        [[nodiscard]] int getState() const { return state_; }
        void postEvent(int event);
        void stopFight() { postEvent(EV_STOP_FIGHT); }
        void changeFSMState(int state);

        // /----- MOVEMENT -----/

        void stopHere();
        void setDestination(const Point2D& p) { destination_.copyFrom(p); }
        [[nodiscard]] const Point2D& getDestination() const { return destination_; }
        /// Moves one step towards `target`. Returns true if already there.
        bool stepTowards(double dt, const Point2D& target);
        void push(double angle, double force);
        void checkSpeedChange();

        // /----- FIGHT -----/

        [[nodiscard]] int getTargetId() const;
        [[nodiscard]] int getSquadId() const { return squadId_; }
        [[nodiscard]] UnitCombat& combat() { return *combat_; }
        void attack(int targetId) { setTarget(targetId); }
        void setTarget(int targetId);
        void notifyAttack();
        void receiveAttack(const EffectList& effects, int attackerId);
        void launchMissile(int targetId);
        [[nodiscard]] int getDamageForFortress() const { return abilities_->getDamageForFortress(); }

        // /----- SPELLS AND BANNERS -----/

        void kill();
        void setSpellDefence() { abilities_->setSpellDefence(); }
        void setMaxDamageTime(double seconds);
        void addDamageResist(double seconds, int percent = 25);
        void setDamageFactor(double factor);

        /// Restores HP. Returns what didn't fit.
        int heal(int amount);

        /// Back from the dead at `position`.
        int resurrect(int hp, const Point2D& position);

        // Missile in flight (read by the display).
        [[nodiscard]] double missileTimeLeft() const { return missileTimeLeft_; }
        [[nodiscard]] double missileFlightTime() const { return missileFlightTime_; }
        [[nodiscard]] bool hasMissile() const { return missileTimeLeft_ >= 0 && missilePos_.has_value(); }
        [[nodiscard]] const Point2D& missilePosition() const { return *missilePos_; }
        [[nodiscard]] const Point2D& missilePreviousPosition() const { return *missilePrevPos_; }
        [[nodiscard]] const Point2D& missileStart() const { return *missileFrom_; }
        [[nodiscard]] const Point2D& missileEnd() const { return *missileTo_; }
        [[nodiscard]] double missileProgress() const { return (missileFlightTime_ - missileTimeLeft_) / missileFlightTime_; }

        void customUpdate(double dt) override;
        void customDispose() override;

    protected:
        virtual void updateStand(double) {}
        void updateGo(double dt);
        void updateDead(double dt);
        void updateFight(double dt);
        void updateState(int state, double dt);
        void updateFSM(double dt);
        void updateMissile(double dt);
        void onFightTargetChanged();
        void enterGo() { lastSpeed_ = getSpeed(); }
        void enterDead() { deadTime_ = 0; }
        void enterFight();
        void startFight();
        void handleEvent(int state, int event);
        void initFSM();
        void initMissile();
        void clearMissile();
        void dealSplashOrDirect(Unit& attacker, EffectList effects);

        Point2D destination_;
        std::shared_ptr<UnitCombat> combat_;
        int squadId_ = -1;
        double lastSpeed_ = 0;
        std::optional<Point2D> missileTo_, missileFrom_, missilePrevPos_, missilePos_; ///< /2627/2634/2631
        int missileTargetId_ = -1;
        double missileTimeLeft_ = -1;
        double missileFlightTime_ = 0;
        int nextTargetId_ = -1;
        double deadTime_ = 0;
        int state_ = STATE_STAND;
        int pendingEvent_ = 0;
        bool arrived_ = false;
        int facing_ = 0;
        bool buried_ = false;
        Observer* observer_ = nullptr;
    };

} // namespace takeover
