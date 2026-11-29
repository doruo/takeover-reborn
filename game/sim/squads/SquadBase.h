// SquadBase.h - a group of soldiers sharing morale, experience and a
// formation.
#pragma once

#include "game/sim/abilities/Morale.h"
#include "game/sim/base/BaseObject.h"
#include "game/sim/base/Point2D.h"
#include "game/sim/battle/ArmyStatBonus.h"
#include "game/sim/battle/Race.h"
#include "game/sim/squads/MoraleStatus.h"
#include "game/sim/units/Unit.h"

#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace takeover {

    class ArmyStat;
    class CombatantKey;
    class KeyNode;

    class SquadBase : public BaseObject {
    public:
        /// What the display wants to know about a squad. Nothing in here may
        /// change the game.
        class Observer {
        public:
            virtual ~Observer() = default;
            virtual void onUnitCreated(int /*index*/, const std::shared_ptr<Unit>& /*unit*/) {} ///< Before its init.
            virtual void onUnitReady(int /*index*/) {}  ///< After its init.
            virtual void onUpdated(double /*dt*/) {}
            virtual void onActionChanged() {}
            virtual void onMoraleChanged() {}
            virtual void onLevelUp(int /*level*/) {}
            virtual void onStateChange(int /*state*/) {} ///< Before the squad enters `state`.
            virtual void onStartBattle() {}
            virtual void onAllDead() {}
            virtual void onAtPosition() {}
            virtual void onDispose() {}
        };

        /// Set before init(). The observer must outlive the squad or detach.
        void setObserver(Observer* observer) { observer_ = observer; }

        /// Tells the observer, if any.
        template <typename... Params, typename... Args>
        void notify(void (Observer::*event)(Params...), Args... args) {
            if (observer_ != nullptr)
                (observer_->*event)(args...);
        }

        static constexpr double UNIT_SPACING = 14;

        // Formations: offsets of the soldiers behind the leader (x back, y side).
        static const std::vector<Point2D> FORMATION_3x3;
        static const std::vector<Point2D> FORMATION_3x4;
        static const std::vector<Point2D> FORMATION_3x2;
        static const std::vector<Point2D> FORMATION_5;
        static const std::vector<Point2D> FORMATION_7;
        static const std::vector<Point2D> FORMATION_3;
        static const std::vector<Point2D> FORMATION_1;

        static const std::vector<Point2D>& formationFor(int unitCount);
        static int levelForXp(double xp);
        static double xpForLevel(int level);

        SquadBase() = default;

        // /----- IDENTITY AND STATS -----/

        [[nodiscard]] Race getRace() const;
        [[nodiscard]] const ArmyStat* getArmyStat() const { return stat_; }
        [[nodiscard]] const ArmyStatBonus& getArmyStatBonus() const { return bonus_; }
        [[nodiscard]] UnitType getUnitType() const;
        [[nodiscard]] const std::shared_ptr<CombatantKey>& getOwner() const { return owner_; }
        [[nodiscard]] KeyNode* getKeyNode() const { return keyNode_; }
        [[nodiscard]] SquadRole getRole() const;
        [[nodiscard]] bool isMechanism() const { return getMainUnit()->isMechanism(); }

        // /----- UNITS -----/

        [[nodiscard]] const std::map<int, std::shared_ptr<Unit>>& getUnits() const { return units_; }
        [[nodiscard]] int getUnitCount() const { return static_cast<int>(formation_.size()); }
        /// The first living soldier, or the first one.
        [[nodiscard]] Unit* getMainUnit() const;
        [[nodiscard]] int getMaxHP() const { return maxHP_; }
        [[nodiscard]] int getHP() const { return currentHP_; }
        [[nodiscard]] double hpFactor() const { return static_cast<double>(currentHP_) / maxHP_; }
        [[nodiscard]] bool hpChanged() const { return previousHP_ != currentHP_; }
        void stopAll();
        void moveTo(double x, double y);       ///< Teleports every soldier.
        void increaseSpeed(double factor, double seconds);

        /// Puts the soldiers' destinations in formation around `point`.
        void setFormationTarget(const Point2D& point);

        /// Pulls the soldiers back into formation around the leader.
        void keepFormation();
        [[nodiscard]] bool isNear(const Point2D& point, double radius) const;

        // /----- MORALE -----/

        [[nodiscard]] Morale& getMorale() const { return *morale_; }
        [[nodiscard]] MoraleStatus getMoraleStatus() const { return morale_->getStatus(); }
        [[nodiscard]] double moraleRatio() const { return morale_->ratio(); }
        [[nodiscard]] const std::shared_ptr<CombatantKey>& getLastAttackerOwner() const { return lastAttackerOwner_; }
        [[nodiscard]] std::optional<SquadState> getActionState() const { return actionState_; }
        virtual void moraleChanged(MoraleStatus) {}

        // /----- EXPERIENCE -----/

        [[nodiscard]] int getLevel() const { return levelForXp(xp_); }
        [[nodiscard]] double getXp() const { return xp_; }
        void addXP(double xp);
        void levelUp(int level);

        // /----- SPELLS -----/

        /// Heals wounded soldiers, then brings dead ones back.
        void heal(int amount);
        bool enchant(const Point2D& point, double radius, double seconds, int resistPercent);
        void killAll();
        void terrify();
        bool setSpellDefence(const Point2D& point, double radius);
        void makeHeroic();
        bool setDamageFactor(const Point2D& point, double radius, double factor);
        [[nodiscard]] bool isKilledBySpell() const { return killed_; }

        void customUpdate(double dt) override;
        void customDispose() override;

    protected:
        SquadBase& init(std::shared_ptr<CombatantKey> owner, const ArmyStat& stat, const ArmyStatBonus& bonus);

        /// Creates soldier `index`.
        std::shared_ptr<Unit> createUnit(int index);
        virtual void registryUnitEvents(Unit& unit);
        void updateMorale(double dt);
        void initMorale();
        void disposeMorale();
        void initXp(int unitCount);
        [[nodiscard]] Unit* findDeadUnit() const;
        [[nodiscard]] Unit* findWoundedUnit() const;
        static void moveUnitTowards(Unit& unit, double x, double y, double step);
        static std::vector<Point2D> toPolar(const std::vector<Point2D>& formation, int count);
        [[nodiscard]] Unit* unitAt(int index) const { return units_.at(index).get(); }

        // Event handlers.
        void onUnitAttacks(int, BaseObject*, const std::any&);
        void onUnitHit(int, BaseObject*, const std::any& attackerId);
        void onAttackDone(int, BaseObject*, const std::any&);
        void forwardEvent(int type, BaseObject*, const std::any& data);
        void onChangeMorale(int, BaseObject*, const std::any& status);

        Observer* observer_ = nullptr;
        double xpPerAttack_ = 0;
        double xp_ = 0;
        std::map<int, std::shared_ptr<Unit>> units_;
        int maxHP_ = 0;
        double targetY_ = 0;
        double targetX_ = 0;
        double direction_ = 0;
        int previousHP_ = 0;
        std::optional<SquadState> previousActionState_;
        KeyNode* keyNode_ = nullptr; ///< Its stronghold.
        std::shared_ptr<CombatantKey> owner_;
        std::shared_ptr<CombatantKey> lastAttackerOwner_;
        std::shared_ptr<Morale> morale_;
        std::vector<Point2D> formation_; ///< Polar offsets (angle, distance).
        int currentHP_ = 0;
        std::optional<SquadState> actionState_;
        ArmyStatBonus bonus_;
        const ArmyStat* stat_ = nullptr;
        bool killed_ = false;
    };

} // namespace takeover
