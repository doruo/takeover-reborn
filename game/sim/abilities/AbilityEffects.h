// AbilityEffects.h - the abilities and attack effects of the units.
//
// Everything that changes a unit's numbers is an AbilityEffect: permanent
// abilities read from the unit's stats ("Charge 2", "Undead"), attacks
// (damage arrives as an effect that subtracts HP), poison, freezing, banner
// bonuses... Each frame the unit's parameters are reset and every effect
// applies itself again, until its duration runs out.
#pragma once

#include "game/sim/abilities/Property.h"

#include <memory>
#include <string>
#include <vector>

namespace takeover {

    struct ArmyStatBonus;
    class UnitParams;

    class AbilityEffect : public Property {
    public:
        // Ability names, as written in ArmyStat::abilities.
        static inline const std::string SHIELD_WALL = "ShieldWall";
        static inline const std::string DISCIPLINE = "Discipline";
        static inline const std::string CHARGE = "Charge";
        static inline const std::string SPLASH_DAMAGE = "SplashDamage";
        static inline const std::string MECHANISM = "Mechanism";
        static inline const std::string SIEGE_WEAPON = "SiegeWeapon";
        static inline const std::string DIVINE_PRESENCE = "DivinePresence";
        static inline const std::string MARTIAL_ARTISTS = "MartialArtists";
        static inline const std::string UNDEAD = "Undead";
        static inline const std::string POISONOUS = "Poisonous";
        static inline const std::string INTIMIDATION = "Intimidation";
        static inline const std::string HORRIFIC_DASH = "HorrificDash";
        static inline const std::string POISON_IMMUNITY = "PoisonImmunity";
        static inline const std::string LONG_SPEAR = "LongSpear";
        static inline const std::string EXPLOSIVE = "Explosive";
        static inline const std::string FREEZE_ARROW = "FreezeArrow";
        static inline const std::string FREEZE_BLAST = "FreezeBlast";
        static inline const std::string DAMAGE_RESIST = "DamageResist";
        static inline const std::string REGENERATION = "Regeneration";

        // Attack kinds.
        static inline const std::string ATK_MELEE = "ATK_MELEE";
        static inline const std::string ATK_DISTANCE = "ATK_DISTANCE";
        static inline const std::string ATK_CHARGE = "ATK_CHARGE";
        static inline const std::string ATK_POISON = "ATK_POISON";
        static inline const std::string ATK_FREEZE = "ATK_FREEZE";
        static inline const std::string ATK_MAGIC = "ATK_MAGIC";
        static inline const std::string ATK_SPEAR = "ATK_SPEAR";

        // Display names (the hints show them).
        static inline const std::string NAME_MECHANISM = "MECHANISM";
        static inline const std::string NAME_UNDEAD = "UNDEAD";

        static constexpr double INFINITE_TIME = 2000000;
        static constexpr int KIND_ABILITY = 1;
        static constexpr int KIND_DAMAGE = 2;

        /// Dispatched by attack effects with the attacker's id.
        static const int EVENT_EFFECT_ATTACK;

        AbilityEffect(int sourceId = 0, std::string name = "", std::string paramName = "", int durationMs = -1, int kind = 1);

        /// "CHARGE 2x".
        static std::string displayName(const std::string& ability, const std::string& param, const ArmyStatBonus& bonus);

        /// The hint text of an ability.
        static std::string description(const std::string& ability, const std::string& param, const ArmyStatBonus& bonus);

        virtual void setUnitParams(UnitParams* params) { params_ = params; }
        /// Poison or freeze: blocked by the banner of liberation.
        [[nodiscard]] bool isNegativeMagic() const { return name_ == ATK_POISON || name_ == ATK_FREEZE; }
        [[nodiscard]] int getKind() const { return kind_; }
        [[nodiscard]] virtual std::shared_ptr<AbilityEffect> getCopy() const;
        void customUpdate(double dt) override;
        void customDispose() override;

        [[nodiscard]] int sourceId() const { return sourceId_; }

    protected:
        UnitParams* params_ = nullptr;
        int sourceId_;                 ///< The unit that created the effect.
        int kind_;
        std::string paramName_;        ///< The parameter it changes.
        int durationMs_;               ///< -1 for permanent.
        double duration_;              ///< Seconds.
    };

    /// Adds a value to a parameter's base every frame. Damage is one with a
    /// negative value on HP.
    class ValueEffect : public AbilityEffect {
    public:
        ValueEffect(int sourceId = 0, std::string name = "", std::string paramName = "", int value = 0, int durationMs = 0);
        void setValue(int value) { value_ = value; }
        [[nodiscard]] int getValue() const { return value_; }
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;

    protected:
        int value_;
    };

    class DisciplineEffect : public AbilityEffect {
    public:
        explicit DisciplineEffect(int sourceId = 0, int durationMs = -1);
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;
    };

    /// Adds a value to a parameter's current value.
    class ParamModifier : public AbilityEffect {
    public:
        ParamModifier(int sourceId = 0, std::string name = "", std::string paramName = "", int value = 0,
                      int durationMs = -1, int kind = 1);
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;

    private:
        int value_;
    };

    class PoisonImmunityEffect : public AbilityEffect {
    public:
        explicit PoisonImmunityEffect(int sourceId = 0, int durationMs = -1);
        bool makeAddPropertyCollision(IProperty& added) override;
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
    };

    /// Reduces incoming damage by a percentage.
    class DamageResistEffect : public AbilityEffect {
    public:
        DamageResistEffect(int sourceId = 0, int percent = 50, int durationMs = -1);
        bool makeAddPropertyCollision(IProperty& added) override;
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;

    private:
        int percent_;
    };

    /// Adds a percentage of a parameter's value.
    class PercentModifier : public AbilityEffect {
    public:
        PercentModifier(int sourceId = 0, std::string name = "", std::string paramName = "", int percent = 0,
                        int durationMs = -1, int kind = 1);
        /// int(value * percent / 100 + 0.5).
        static int percentOf(int value, int percent) { return static_cast<int>(value * percent / 100.0 + 0.5); }
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;

    private:
        int percent_;
    };

    /// One hit: damage on HP, reported to the attacker.
    class AttackEffect : public ValueEffect {
    public:
        AttackEffect(int sourceId = 0, std::string name = "", int damage = 0, int durationMs = 0);
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;
    };

    /// Applies a value effect every `period` seconds (poison, regeneration).
    /// Doesn't stack with an effect of the same name.
    class PeriodicEffect : public ValueEffect {
    public:
        PeriodicEffect(int sourceId = 0, std::string name = "", std::string paramName = "", double period = 0,
                       int value = 0, int durationMs = 0);
        bool makeAddPropertyCollision(IProperty& added) override;
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;

    private:
        double period_;
        double timer_ = 0;
    };

    /// Reduces arrow damage by a percentage.
    class ShieldWallEffect : public AbilityEffect {
    public:
        ShieldWallEffect(int sourceId = 0, int percent = 50, int durationMs = -1);
        bool makeAddPropertyCollision(IProperty& added) override;
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;

    private:
        int percent_;
    };

    /// Not affected by morale, can't be poisoned.
    class MechanismEffect : public AbilityEffect {
    public:
        explicit MechanismEffect(int sourceId = 0, int durationMs = -1);
        void setUnitParams(UnitParams* params) override;
        bool makeAddPropertyCollision(IProperty& added) override;
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;
    };

    /// Not affected by morale and poison.
    class UndeadEffect : public AbilityEffect {
    public:
        explicit UndeadEffect(int sourceId = 0, int durationMs = -1);
        bool makeAddPropertyCollision(IProperty& added) override;
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;
    };

    /// Lowers the base HP by a percentage of the maximum.
    class MaxHPPercentDamage : public AbilityEffect {
    public:
        MaxHPPercentDamage(int sourceId = 0, std::string name = "", int percent = 0, int durationMs = 0);
        void setValue(int value) { value_ = value; }
        [[nodiscard]] int getValue() const { return value_; }
        [[nodiscard]] std::shared_ptr<AbilityEffect> getCopy() const override;
        void customUpdate(double dt) override;

    private:
        int value_;
    };

    using EffectList = std::vector<std::shared_ptr<AbilityEffect>>;

} // namespace takeover
