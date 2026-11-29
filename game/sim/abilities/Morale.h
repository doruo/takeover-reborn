// Morale.h - the morale of a squad.
//
// Morale goes down when the squad is hit (more if the attacker is
// intimidating) and up when it strikes. At the top it turns into Heroism,
// at the bottom into Fear, each lasting 10 seconds. Otherwise it drifts
// back towards the base value. Undead and mechanisms ignore morale
// (locked). Disciplined squads can't be frightened.
#pragma once

#include "game/sim/abilities/Property.h"

#include <map>
#include <string>

namespace takeover {

    class ArmyStat;
    struct ArmyStatBonus;
    enum class MoraleStatus;

    class Morale : public BaseObject {
    public:
        static constexpr int MODE_FEARED = -1;
        static constexpr int MODE_NORMAL = 0;
        static constexpr int MODE_HEROIC = 1;
        static constexpr double MODE_DURATION = 10;
        static constexpr double RECOVERY_PERIOD = 0.5;

        /// Dispatched with the MoraleStatus, every frame in normal mode.
        static const int EVENT_MORALE_CHANGED;

        Morale(const ArmyStat& stat, const ArmyStatBonus& bonus) { init(stat, bonus); }

        /// Locks from the squad's abilities, refreshed every frame.
        void setLocks(bool moraleLocked, bool fearLocked, int attackBonus);
        void setNormalMode();
        void setHeroicMode();
        void setFearedMode();
        void setJustAboveHalf();
        void resetParams();

        /// Hit by a squad with that morale.
        void onHitBy(Morale& attacker);

        /// Drifts towards the base morale.
        void recover();
        [[nodiscard]] bool isNormal() const { return getParamCurValue("PRP_MORALE_MODE") == MODE_NORMAL; }
        [[nodiscard]] bool isHeroic() const { return getParamCurValue("PRP_MORALE_MODE") == MODE_HEROIC; }
        [[nodiscard]] bool isFeared() const { return getParamCurValue("PRP_MORALE_MODE") == MODE_FEARED; }
        void init(const ArmyStat& stat, const ArmyStatBonus& bonus);
        [[nodiscard]] int getParamCurValue(const std::string& name) const { return params_.at(name).getValue(); }
        [[nodiscard]] BoundedValue& getParam(const std::string& name) { return params_.at(name); }
        [[nodiscard]] MoraleStatus getStatus() const;

        /// Current / base.
        [[nodiscard]] double ratio() const;
        [[nodiscard]] double modeTimeLeft() const { return modeTimeLeft_; }
        [[nodiscard]] bool isLocked() const { return moraleLocked_; }
        void customUpdate(double dt) override;
        void setStatus(MoraleStatus status);

        /// The squad struck an enemy.
        void onAttack();
        [[nodiscard]] std::string toString() const;

    private:
        int attackBonus_ = 0;
        double modeTimeLeft_ = 0;
        bool moraleLocked_ = false;
        bool fearLocked_ = false;
        int status_ = 2;             ///< MoraleStatus, unset (Neutral) at first.
        bool hasStatus_ = false;
        double recoveryTimer_ = 0;
        std::map<std::string, BoundedValue> params_;
    };

} // namespace takeover
