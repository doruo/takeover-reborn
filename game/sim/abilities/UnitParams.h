// UnitParams.h - the live numbers of one soldier: HP, speed, attack
// speed, morale bonus and the ability parameters, each a BoundedValue that
// effects modify every frame.
//
// Each frame, every value is reset to its base and the active effects add
// their modifiers again (see Abilities::customUpdate).
#pragma once

#include "game/sim/abilities/Property.h"

#include <map>
#include <string>

namespace takeover {

    class ArmyStat;
    struct ArmyStatBonus;

    class UnitParams {
    public:
        // Parameter names.
        static inline const std::string HP = "HP";
        static inline const std::string ATTACK_SPEED = "ATTACK_SPEED";
        static inline const std::string SPEED = "SPEED";
        static inline const std::string RANGE = "RANGE";
        static inline const std::string MELEE_PENALTY = "MELEE_PENALTY";
        static inline const std::string PRP_MORALE_LOCK = "PRP_MORALE_LOCK";
        static inline const std::string PRP_MORALE_BONUS = "PRP_MORALE_BONUS";
        static inline const std::string PRP_MORALE_BONUS_FOR_ATTACK = "PRP_MORALE_BONUS_FOR_ATTACK";
        static inline const std::string PRP_FEAR_LOCK = "PRP_FEAR_LOCK";
        static inline const std::string PRP_DOUBLE_DMG_CHANCE = "PRP_DOUBLE_DMG_CHANCE";
        static inline const std::string PRP_FREEZE_CHANCE = "PRP_FREEZE_CHANCE";
        static inline const std::string PRP_FREEZE_DURATION = "PRP_FREEZE_DURATION";
        static inline const std::string PRP_PURSUIT_TIME = "PRP_PURSUIT_TIME";
        static inline const std::string PRP_SPEAR_DEFENCE = "PRP_SPEAR_DEFENCE";
        static constexpr int MORALE_SCALE = 10;

        UnitParams(const ArmyStat& stat, const ArmyStatBonus& bonus) { init(stat, bonus); }

        /// HP / damage of a squad member at a squad level.
        static int levelHP(const ArmyStat& stat, const ArmyStatBonus& bonus, int level);
        static int levelDamageMin(const ArmyStat& stat, const ArmyStatBonus& bonus, int level);
        static int levelDamageMax(const ArmyStat& stat, const ArmyStatBonus& bonus, int level);

        void update(double dt);
        void setMaxDamageTime(double seconds) { maxDamageTime_ = seconds; }
        [[nodiscard]] bool isMaxDamage() const { return maxDamageTime_ > 0; }
        void setLevel(int level);
        void resetParams();

        /// Doubles the damage with the critical hit chance.
        [[nodiscard]] int applyCritical(int damage) const;
        void init(const ArmyStat& stat, const ArmyStatBonus& bonus);

        [[nodiscard]] int getParamCurValue(const std::string& name) const { return params_.at(name).getValue(); }
        [[nodiscard]] BoundedValue& getParam(const std::string& name) { return params_.at(name); }
        /// Morale multiplier of the damage.
        [[nodiscard]] double moraleFactor() const { return getParamCurValue(PRP_MORALE_BONUS) / 10.0; }
        /// A random damage between min and max (max while enchanted).
        [[nodiscard]] int rollDamage() const;

        /// Damage after the melee penalty of ranged units.
        [[nodiscard]] int applyMeleePenalty(int damage) const;
        [[nodiscard]] std::string debugString() const;

        int dmgMin = 0;
        int dmgMax = 0;

        /// Damage multiplier of this frame, set by banners.
        double nextDamageFactor = 1;

    private:
        double maxDamageTime_ = 0;  ///< Frost enchantment time left.
        double damageFactor_ = 1;
        std::map<std::string, BoundedValue> params_;
        int baseHP_ = 0;
        int baseDmgMin_ = 0;
        int baseDmgMax_ = 0;
    };

} // namespace takeover
