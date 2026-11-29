// KeyNode.h - a stronghold: town, castle, camp or magic tower.
//
// A stronghold has hit points that grow with its level (upgrades), gives
// incomes to its owner and recruits squads. Its life is a small state
// machine:
//
//     Active --(HP reach 0)--> Ruined --(repair)--> Rebuilding --(full HP)--> Active
//
// Damage and repairs are accumulated during the frame and applied by the
// strongest event of the frame (see postEvent).
#pragma once

#include "game/sim/base/TypedKey.h"
#include "game/sim/fsm/StateMachine.h"
#include "game/sim/level/KeyNodeType.h"
#include "game/sim/level/NodeContent.h"
#include "game/sim/level/RoadGraph.h"
#include "game/sim/units/ITarget.h"

#include <memory>
#include <vector>

namespace takeover {

    class CombatantKey;
    class KeyNode;
    class Squad;

    /// A state of a stronghold.
    class KeyNodeState : public FsmState {
    public:
        explicit KeyNodeState(KeyNode* node) : node_(node) {}
        void customDispose() override { node_ = nullptr; }

    private:
        KeyNode* node_;
    };

    class KeyNode : public NodeContent, public ITarget {
    public:
        // Events, shared by every stronghold.
        static const PriorityEvent EV_REPAIR;    ///< Priority 1000.
        static const PriorityEvent EV_DAMAGE;    ///< Priority 1000.
        static const PriorityEvent EV_FULL_HP;   ///< Priority 9999.
        static const PriorityEvent EV_DESTROYED; ///< Priority 9999.

        KeyNode(std::shared_ptr<NodeContentKey> description, std::shared_ptr<NodeKey> nodeDescription,
                const Combatant& owner, KeyNodeType type, const Point2D& position);

        // /----- I TARGET -----/

        void onTargetedBy(Unit& attacker) override;
        void onMeleeHitBy(Unit& attacker) override;
        void onMissileHitBy(Unit& attacker) override;
        [[nodiscard]] bool isDestroyed() const override { return isRuined(); }
        [[nodiscard]] TargetType getTargetType() const override { return TargetType::Building; }
        [[nodiscard]] double getHitRadius() const override { return 50; }
        [[nodiscard]] Point2D getPosition() const override { return position_; }

        // /----- HIT POINTS AND LEVEL -----/

        void setLevel(int level);
        void setHP(int hp);
        [[nodiscard]] int getHP() const { return hp_; }
        [[nodiscard]] int getMaxHP() const;
        [[nodiscard]] double getHPFactor() const { return static_cast<double>(getHP()) / getMaxHP(); }
        [[nodiscard]] int getLevel() const { return level_; }
        [[nodiscard]] bool isMaxLevel() const { return level_ >= 2; }
        /// Gold to reach the next level, -1 at the top.
        [[nodiscard]] int getUpgradeCost(int level) const;

        /// Damage of a percentage of the maximum HP (Stone worms).
        void damagePercent(int percent);

        /// Adds damage for this frame.
        void addDamage(int damage);

        /// Adds repairs for this frame.
        void activate(int repair);

        // /----- STATE -----/

        [[nodiscard]] bool isActive() const { return fsm_->getState() == stateActive_.get(); }
        [[nodiscard]] bool isRuined() const { return hp_ <= 0; }
        [[nodiscard]] FsmState* getFSMState() const { return fsm_->getState(); }
        [[nodiscard]] bool isRebuilding() const { return fsm_->getState() == stateRebuilding_.get(); }
        /// Became ruined or active again during this frame.
        [[nodiscard]] bool hasStateChanged() const { return stateChanged_; }
        [[nodiscard]] KeyNodeType getType() const { return type_; }
        /// The other strongholds, by their content key.
        [[nodiscard]] KeyedStorage<NodeLink>& getLinks() { return links_; }
        /// How much the AI wants to send troops here.
        [[nodiscard]] double getThreat() const { return threat_; }
        /// The squad that hit the stronghold this frame, or -1.
        [[nodiscard]] int getLastAttackerSquadId() const { return lastAttackerSquadId_; }
        /// Sets incomes, base HP, name and recruitable units of a stronghold
        /// kind, with the owner's edicts.
        void initByType(KeyNodeType type, const Combatant& owner);

        void customUpdate(double dt) override;
        void customDispose() override;
        void applyHP(int hp);

        // /----- PRESENTATION HOOKS -----/


        std::shared_ptr<CombatantKey> owner;

        /// Unit types this stronghold recruits.
        std::vector<int> recruitableTypes;

        /// The AI sends defenders away beyond this count.
        int aiDefendersWanted = 1;

        /// Squads inside, refreshed every frame.
        std::vector<Squad*> defenders;
        std::vector<Squad*> attackers;

    protected:
        void updateFSM(double dt);
        void applyDamage() { setHP(hp_ - pendingDamage_); }
        void applyRepair() { setHP(hp_ + pendingRepair_); }
        void initLinks();
        void initFSM();
        void disposeLinks();
        void disposeFSM();
        void onRuined();
        void onRebuilt();

        /// Keeps the strongest event of the frame. Returns true if `event` is it.
        bool postEvent(const PriorityEvent& event);

        KeyNodeType type_;
        std::shared_ptr<KeyNodeState> stateRuined_;
        std::shared_ptr<KeyNodeState> stateRebuilding_;
        std::shared_ptr<KeyNodeState> stateActive_;
        int pendingRepair_ = 0;
        Point2D position_;
        KeyedStorage<NodeLink> links_;
        int baseHP_ = 0;
        int level_ = 0;
        bool stateChanged_ = false;
        int hp_ = 0;
        std::unique_ptr<StateMachine> fsm_;
        double threat_ = 0;
        int pendingDamage_ = 0;
        const PriorityEvent* pendingEvent_ = nullptr;
        int lastAttackerSquadId_ = -1;
    };

} // namespace takeover
