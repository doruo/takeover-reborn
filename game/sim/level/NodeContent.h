// NodeContent.h - something standing on a crossing of the map, with the
// incomes it gives its owner.
//
// Strongholds (KeyNode) and chests (Chest) derive from it, build places use it as is.
#pragma once

#include "game/sim/base/BaseObject.h"
#include "game/sim/level/LevelKeys.h"
#include "game/sim/level/SupplyBuildingType.h"

#include <memory>
#include <string>

namespace takeover {

    class Combatant;
    class Squad;

    class NodeContent : public BaseObject {
    public:
        /// What the display wants to know about a stronghold, a build place or
        /// a chest. Nothing in here may change the game.
        class Observer {
        public:
            virtual ~Observer() = default;
            virtual void onUpdate(double /*dt*/) {}      ///< Before the content updates.
            virtual void onBuilt(SupplyBuildingType /*type*/) {}
            virtual void onLevelChanged() {}
            virtual void onHPChanged() {}
            virtual void onRuined() {}
            virtual void onRebuilt() {}
            virtual void onCollected() {}
            virtual void onDispose() {}
        };

        NodeContent(std::shared_ptr<NodeContentKey> description, std::shared_ptr<NodeKey> nodeDescription);

        /// The observer must outlive the content or detach.
        void setObserver(Observer* observer) { observer_ = observer; }

        /// Tells the observer, if any.
        template <typename... Params, typename... Args>
        void notify(void (Observer::*event)(Params...), Args... args) {
            if (observer_ != nullptr)
                (observer_->*event)(args...);
        }

        /// Sets the incomes and the name of a supply building. The cost is the
        /// combatant's price for it.
        void initBySupplyBuilding(SupplyBuildingType type, const Combatant* combatant);

        void customUpdate(double dt) override;
        void customDispose() override;

        std::shared_ptr<NodeContentKey> description;
        std::shared_ptr<NodeKey> nodeDescription; ///< The crossing it stands on.
        std::string name;
        SupplyBuildingType building = SupplyBuildingType::Empty; ///< What is built here.
        int goldIncome = 0;
        int manaIncome = 0;
        int supplyIncome = 0;
        int ultimateIncome = 0; ///< Charge of the ultimate power.
        int cost = 0;

    private:
        Observer* observer_ = nullptr;
    };

    /// A treasure chest: the first squad to reach it brings 500 gold to its
    /// owner.
    class Chest : public NodeContent {
    public:
        static constexpr int GOLD = 500;

        using NodeContent::NodeContent;
        [[nodiscard]] bool isCollected() const { return collected_; }
        /// Gives the gold once to the owner of `squad`. Returns true the first time.
        bool collect(Squad& squad, Combatant& combatant);

    protected:
        bool collected_ = false;
    };

} // namespace takeover
