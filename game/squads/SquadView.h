// SquadView.h - a squad on the battlefield.
//
// Shows the simulation's Squad it owns. Its soldiers are UnitViews drawn in
// the battlefield layer, it has a clickable icon, fills the unit tooltip,
// plays the battle cries and death sounds, and hides soldiers that walk
// under a building (red pixels of the level's hit mask).
#pragma once

#include "engine/core/Signal.h"
#include "game/sim/squads/Squad.h"
#include "game/units/UnitView.h"

#include <map>
#include <memory>
#include <string>

namespace kiln {
    class Event;
    class MouseEvent;
    class Sprite;
}

namespace takeover {

    class HintWindow2;
    class Level;
    class SquadIcon;
    class TOResManager;

    class SquadView : public Squad::Observer {
    public:
        static constexpr int ICON_EVENT_DOWN = 0;
        static constexpr int ICON_EVENT_UP = 1;
        static constexpr int ICON_EVENT_CLICK = 2;
        static constexpr int ICON_EVENT_OVER = 3;
        static constexpr int ICON_EVENT_OUT = 4;

        SquadView(std::shared_ptr<Squad> squad, TOResManager& resources, Level& level);
        ~SquadView() override;

        /// Creates the icon, once the squad is initialised.
        void ready() { createIcon(); }

        [[nodiscard]] Squad& squad() const { return *squad_; }
        [[nodiscard]] const std::shared_ptr<Squad>& squadPtr() const { return squad_; }

        // Tooltip words.
        static std::string attackSpeedText(double attackSpeed);
        static std::string rangeText(double range);
        static std::string speedText(double speed);
        static std::string moraleText(double morale, bool moraleNone);

        kiln::Signal<const SquadKey*, int> signalIcon; ///< ICON_EVENT_ on the icon.
        kiln::Signal<SquadView*> signalLeftNode; ///< Left its stronghold.
        kiln::Signal<SquadView*> signalAtPosition;

        [[nodiscard]] kiln::Sprite* icon() const;
        [[nodiscard]] std::shared_ptr<kiln::Sprite> iconPtr() const;

        /// Shows this squad's stats in the unit tooltip, or stops (nullptr).
        void fillHint(HintWindow2* hint, kiln::MovieClip* hintWindow);
        [[nodiscard]] bool isIconHighlighted() const { return iconHighlighted_; }
        void setIconHighlight(bool enable, std::vector<swf::Filter> filters);

        /// The view of one of this squad's units, or nullptr.
        [[nodiscard]] UnitView* viewOf(const Unit* unit) const;

        // /----- SQUAD OBSERVER -----/

        void onUnitCreated(int index, const std::shared_ptr<Unit>& unit) override;
        void onUnitReady(int index) override;
        void onUpdated(double dt) override;
        void onActionChanged() override;
        void onMoraleChanged() override;
        void onLevelUp(int level) override;
        void onStateChange(int state) override;
        void onStartBattle() override;
        void onAllDead() override;
        void onAtPosition() override { signalAtPosition.dispatch(this); }
        void onDispose() override;

    private:
        void createIcon();
        void disposeIcon();
        void updateIconAndHint(double timeElapsed);
        void listenIcon(kiln::Sprite& icon);
        void unlistenIcon(kiln::Sprite& icon);
        void onIconClick(kiln::MouseEvent&);
        void onIconUp(kiln::MouseEvent&);
        void onIconDown(kiln::MouseEvent&);
        void onIconOut(kiln::MouseEvent&);
        void onIconOver(kiln::MouseEvent&);

        /// Hides the soldiers under buildings.
        void hideUnitsUnderBuildings();
        void onUnitAnim(UnitView* view, int animId);

        std::shared_ptr<Squad> squad_;
        TOResManager* resources_ = nullptr;
        Level* level_ = nullptr;
        std::unique_ptr<SquadIcon> icon_;
        std::map<int, std::shared_ptr<UnitView>> views_; ///< By unit index, like units_.
        kiln::MovieClip* hintWindow_ = nullptr; ///< HintUnit2Class.
        bool iconHighlighted_ = false;
    };

} // namespace takeover
