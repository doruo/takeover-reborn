// Abilities.h - the abilities, effects and parameters of one soldier.
//
// Built from an ArmyStat: its ability string becomes permanent effects,
// and attacks the soldier makes are produced here as effect lists that the
// victim's Abilities receive.
#pragma once

#include "game/sim/abilities/AbilityEffects.h"
#include "game/sim/abilities/UnitParams.h"
#include "game/sim/battle/ArmyStatBonus.h"
#include "game/sim/battle/Race.h"

#include <memory>
#include <string>
#include <vector>

namespace takeover {

    class ArmyStat;
    enum class MoraleStatus;

    /// Body size of a unit.
    enum class UnitSize { Normal = 0, Middle = 1, Giant = 2 };

    class Abilities : public PropertyContainer {
    public:
        static const int EVENT_PROPERTY_ADDED;
        static const int EVENT_PROPERTY_REMOVED;
        static const int EVENT_ATTACK_DONE;      ///< On the attacker's abilities.
        static const int EVENT_HIT;              ///< On the victim's abilities.

        Abilities(const ArmyStat& stat, const ArmyStatBonus& bonus, int ownerId = -1);

        static std::vector<std::string> splitAbilities(const std::string& abilities) ;
        static std::vector<std::string> splitAbility(const std::string& ability);
        static bool hasAbility(const std::string& ability, const std::string& abilities);

        /// Freezing slows movement and attacks.
        static void addFreezeEffects(EffectList& effects, int durationMs, int sourceId = -1, int percent = -110);
        static UnitSize sizeOf(const ArmyStat& stat);
        static int massOf(UnitSize size);

        double x = 0;
        double y = 0;
        UnitType type = UnitType::Infantry;
        double speed = 30;
        UnitSize size = UnitSize::Normal;
        double power = 0;
        int mass = 1;
        double scale = 1;

        /// Frames during which negative magic can't touch the unit (banner of
        /// liberation).
        void setSpellDefence(int frames = 2) { spellDefence_ = frames; }
        [[nodiscard]] bool hasSpellDefence() const { return spellDefence_ > 0; }
        void setHealth(int hp);
        void setType(const ArmyStat& stat);

        void removeProperty(std::shared_ptr<IProperty> property) override;
        bool addProperty(std::shared_ptr<IProperty> property) override;

        /// Adds attack effects, unless magic is blocked.
        void addEffects(const EffectList& effects);

        /// Heroism / fear modify the morale bonus for a while.
        void addMoraleEffect(MoraleStatus status, double seconds);

        [[nodiscard]] UnitParams& getUnitParams() { return *params_; }
        [[nodiscard]] int getSplashDamageRadius() const { return params_->getParamCurValue("SplashDamage"); }
        [[nodiscard]] int getMaxHP() const { return params_->getParam(UnitParams::HP).getMax(); }
        [[nodiscard]] int getHP() const { return params_->getParamCurValue(UnitParams::HP); }
        [[nodiscard]] int freezeDurationMs() const;
        [[nodiscard]] int getDamageForFortress() const;

        /// Seconds between attacks.
        [[nodiscard]] double attackPeriod() const { return params_->getParamCurValue(UnitParams::ATTACK_SPEED) / 10.0; }
        /// Melee contact distance.
        [[nodiscard]] double meleeRadius() const;
        [[nodiscard]] const ArmyStat* getArmyStat() const { return stat_; }
        [[nodiscard]] const ArmyStatBonus& getBonus() const { return bonus_; }

        EffectList createMeleeAttack();
        EffectList createDistanceAttack();

        void customUpdate(double dt) override;
        void customDispose() override;

    private:
        void addAbilities(const std::string& abilities, const ArmyStatBonus& bonus);
        void onEffectAttack(int eventType, BaseObject* sender, const std::any& attackerId);

        /// Poison, freeze, charge and spear effects that come with a hit.
        void addSecondaryEffects(EffectList& effects, int damage);
        static int chargeBonus(int charge, const ArmyStatBonus& bonus);

        const ArmyStat* stat_ = nullptr;
        ArmyStatBonus bonus_;
        std::unique_ptr<UnitParams> params_;
        int ownerId_ = -1;               ///< The unit.
        int spellDefence_ = 0;
    };

} // namespace takeover
