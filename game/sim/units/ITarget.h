// ITarget.h - what a soldier can attack: another soldier or a stronghold.
#pragma once

#include "game/sim/base/Point2D.h"

namespace takeover {

    class Unit;

    enum class TargetType { Unit = 0, Building = 1 };

    class ITarget {
    public:
        virtual ~ITarget() = default;

        /// A soldier starts fighting this target.
        virtual void onTargetedBy(Unit& attacker) = 0;

        /// A melee blow lands.
        virtual void onMeleeHitBy(Unit& attacker) = 0;

        /// A missile lands.
        virtual void onMissileHitBy(Unit& attacker) = 0;

        /// Destroyed or dead.
        [[nodiscard]] virtual bool isDestroyed() const = 0;
        [[nodiscard]] virtual TargetType getTargetType() const = 0;
        [[nodiscard]] virtual double getHitRadius() const = 0;
        [[nodiscard]] virtual Point2D getPosition() const = 0;
    };

} // namespace takeover
