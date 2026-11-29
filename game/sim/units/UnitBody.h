// UnitBody.h - a moving body with abilities: the stats-related part of a
// soldier.
#pragma once

#include "game/sim/abilities/Abilities.h"
#include "game/sim/units/MovingBody.h"

#include <memory>

namespace takeover {

    class UnitBody : public MovingBody {
    public:
        [[nodiscard]] bool canMelee() const;
        [[nodiscard]] bool isMechanism() const;
        [[nodiscard]] bool isRanged() const { return rangeValue() > 0; }
        UnitBody& initAbilities(const ArmyStat& stat, const ArmyStatBonus& bonus);

        /// Speeds up by `factor` of the current speed for `seconds`.
        void increaseSpeed(double factor, double seconds);
        [[nodiscard]] bool hasDash() const;
        [[nodiscard]] bool hasCharge() const;
        [[nodiscard]] Abilities& getAbilities() { return *abilities_; }
        [[nodiscard]] const Abilities& getAbilities() const { return *abilities_; }
        [[nodiscard]] double distanceIn(double seconds) const { return getSpeed() * seconds; }
        [[nodiscard]] double getSpeed() const;
        [[nodiscard]] int getRange() const;
        [[nodiscard]] int getMaxHP() const { return abilities_->getMaxHP(); }
        [[nodiscard]] int getHP() const { return abilities_->getHP(); }
        [[nodiscard]] const ArmyStat* getArmyStat() const { return abilities_->getArmyStat(); }
        [[nodiscard]] double attackAnimFactor() const;

        /// Closest distance a ranged unit shoots from.
        [[nodiscard]] double minRangedDistance() const;
        [[nodiscard]] double meleeRadius() const { return abilities_->meleeRadius(); }
        [[nodiscard]] double rangeValue() const;
        [[nodiscard]] double rangedAttackPeriod() const { return abilities_->attackPeriod(); }
        [[nodiscard]] double meleeAttackPeriod() const { return abilities_->attackPeriod(); }

        void customUpdate(double dt) override;
        void customDispose() override;

    protected:
        std::shared_ptr<Abilities> abilities_;
    };

} // namespace takeover
