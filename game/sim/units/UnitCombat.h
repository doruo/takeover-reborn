// UnitCombat.h - how a soldier fights its target.
//
// A table-driven state machine. Each frame the distance to the target
// becomes an event ("in melee range", "in shooting range", "out of
// range"...), and the table says which state follows and what to do:
//
//   Idle -> Approach (walk / charge / dash to the target)
//        -> Melee (strike every attack period) or Ranged (shoot)
//        -> Wait (back to approach when the target moves away)
//
// Events have priorities (their numbers): the highest posted in a frame
// is processed.
#pragma once

#include "game/sim/base/BaseObject.h"
#include "game/sim/units/ITarget.h"

#include <functional>
#include <optional>
#include <vector>

namespace takeover {

    class Unit;

    class UnitCombat : public BaseObject {
    public:
        // Events, by priority.
        static constexpr int EV_IN_MELEE_RANGE = 10;
        static constexpr int EV_OUT_OF_MELEE_RANGE = 11;
        static constexpr int EV_IN_SHOOTING_RANGE = 50;
        static constexpr int EV_OUT_OF_RANGE = 51;
        static constexpr int EV_SHOOT = 90;
        static constexpr int EV_MELEE_DONE = 100;
        static constexpr int EV_SHOT_DONE = 101;
        static constexpr int EV_STRIKE = 150;

        // States.
        static constexpr int IDLE = 0;
        static constexpr int APPROACH = 1;
        static constexpr int MELEE = 2;
        static constexpr int RANGED = 3;
        static constexpr int WAIT = 4;

        explicit UnitCombat(Unit* unit);

        /// The unit was hit by `attackerId`: maybe fight back.
        void onAttackedBy(int attackerId);
        void startApproach();
        void setTarget(int targetId) { targetId_ = targetId; }
        void attackTarget(int targetId);
        void reset();
        [[nodiscard]] bool isApproaching() const { return state_ == APPROACH; }
        /// The target if it is still alive.
        [[nodiscard]] static ITarget* getLiveTarget(int id);
        [[nodiscard]] int getTargetId() const { return targetId_; }
        [[nodiscard]] std::optional<TargetType> getTargetType() const { return targetType_; }

        void customUpdate(double dt) override;
        void customDispose() override;

    private:
        void updateApproach(double dt, ITarget& target);
        void processPendingEvent();
        void updateRanged(double dt, int targetId);
        void updateMelee(double dt, ITarget& target);
        void checkShotDone();
        void checkMeleeDone();
        void tryStrike();
        void tryShoot();
        void enterApproach();
        void enterRanged();
        void startShotAnimation();
        void enterMelee();
        void startStrikeAnimation();
        [[nodiscard]] int rangeEvent(const ITarget& target) const;
        void resetPursuit();
        void handleEvent(int event);
        void onEnterState(int state);
        void onExitState(int state);
        void stopFight();
        void buildTransitions();
        [[nodiscard]] bool isTargetFightingMe(int targetId) const;
        void setState(int state);
        void addTransition(int from, int event, int to, void (UnitCombat::*action)());
        void addPursuit(int amount);
        void postEvent(int event);

        struct Transition {
            int from, event, to;
            void (UnitCombat::*action)();
        };

        Unit* unit_;
        double previousAttackTime_ = 0;
        int targetId_ = -1;
        std::vector<Transition> transitions_;
        std::optional<TargetType> targetType_;
        int state_ = IDLE;
        int pendingEvent_ = 0;
        /// Starts attack animation `attack` and returns its length.
        double playAttack(int attack, double period);

        double hitTime_ = 0;            ///< When the blow lands in the animation.
        double animationLength_ = 0;
        double timeOutOfAttack_ = 0;
        double attackTime_ = 0;
        double approachTime_ = 0;
    };

} // namespace takeover
