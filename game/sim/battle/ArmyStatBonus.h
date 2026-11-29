// ArmyStatBonus.h - multipliers and extras applied to an ArmyStat by the
// edicts. Built by Combatant::getArmyStatBonus.
#pragma once

#include <cmath>

namespace takeover {

    struct ArmyStatBonus {
        double hpFactor = 1;
        double chargeFactor = 1;
        double moraleFactor = 1;
        double damageFactor = 1;
        int addUnit = 0;              ///< Extra units per squad.
        double speedFactor = 1;
        int strongholdDamageBonus = 0; ///< Percent.
        int poisonDamageBonus = 0;
        double xpFactor = 1;
        double regenFactor = 1;       ///< Giantbots' regeneration.
        int mechanismCritChance = 0;  ///< Percent.
        int infantryFreezeChance = 0; ///< Percent.
        int freezeDurationBonus = 0;  ///< Seconds.

        /// ceil(value * factor).
        static int apply(int value, double factor) { return static_cast<int>(std::ceil(value * factor)); }

        [[nodiscard]] int getSpeed(int value) const { return apply(value, speedFactor); }
        [[nodiscard]] int getHP(int value) const { return apply(value, hpFactor); }
        [[nodiscard]] int getDamage(int value) const { return apply(value, damageFactor); }
        [[nodiscard]] int getCharge(int value) const { return apply(value, chargeFactor); }
        [[nodiscard]] int getBaseMorale(int value) const { return apply(value, moraleFactor); }
        [[nodiscard]] int getRegen(int value) const { return apply(value, regenFactor); }
    };

} // namespace takeover
