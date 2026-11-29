// WindowBase.h - the window that opens on a building.
//
// A window has a center ring with the building's name and incomes, and
// buttons: recruit units, upgrade, build a farm/mine/obelisk, destroy,
// unleash the ultimate power. The content manager prices the buttons and
// enables those the player can afford.
#pragma once

#include "engine/core/Disposable.h"
#include "engine/core/Signal.h"
#include "game/gui/Button.h"
#include "game/sim/base/Point2D.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace kiln {
    class MovieClip;
    class Sprite;
}

namespace takeover {

    class Combatant;
    class Level;
    class NodeContent;
    class USpellButton;
    class WindowBase;

    /// The ring in the middle of a window.
    struct CenterPanelDef {
        bool active = true;
        std::string caption;
        int frame = 1;               ///< Owner color.
        int goldIncome = 0;
        int supplyIncome = 0;
        int manaIncome = 0;
        bool statsOnRightSide = true;
    };

    /// Fills the center ring.
    void showCenterPanel(kiln::MovieClip& panel, const CenterPanelDef& def);

    /// Prices and enables a window's buttons.
    class IWindowContent {
    public:
        virtual ~IWindowContent() = default;
        virtual void dispose() = 0;

        /// The portrait of a unit button.
        virtual std::shared_ptr<kiln::DisplayObject> unitIcon(int buttonId) = 0;
        [[nodiscard]] virtual int price(int buttonId) = 0;
        [[nodiscard]] virtual double ultimateFactor() = 0;
        virtual void refreshButtons(WindowBase& window) = 0;
    };

    /// The usual content manager.
    class WindowContentManager : public IWindowContent {
    public:
        // Tutorial locks.
        static inline bool UNLOCK_VILAGE = true;
        static inline bool UNLOCK_MINE = true;
        static inline bool UNLOCK_OBELISK = true;
        static inline int LOCK_UNIT_ABOVE = 999;

        WindowContentManager(Level& level, NodeContent& node) : level_(&level), node_(&node) {}

        void dispose() override { level_ = nullptr, node_ = nullptr; }
        std::shared_ptr<kiln::DisplayObject> unitIcon(int buttonId) override;
        [[nodiscard]] int price(int buttonId) override;
        [[nodiscard]] double ultimateFactor() override;
        void refreshButtons(WindowBase& window) override;

    private:
        [[nodiscard]] Combatant* owner();
        Level* level_;
        NodeContent* node_;
    };

    /// What a window is made from.
    struct WindowDef {
        CenterPanelDef center;
        std::string windowClass;
        int panelColorFrame = 1;
        std::string text;

        /// Frame label by x position: the window opens to the free side.
        std::vector<std::pair<std::string, double>> positions;
        Point2D position;
        std::shared_ptr<IWindowContent> content;
    };

    class WindowBase : public kiln::UpdatableObject {
    public:
        static constexpr int BUT_ID_UNIT_0 = 0;
        static constexpr int BUT_ID_UNIT_1 = 1;
        static constexpr int BUT_ID_UNIT_2 = 2;
        static constexpr int BUT_ID_UNIT_3 = 3;
        static constexpr int BUT_ID_UNIT_4 = 4;
        static constexpr int BUT_ID_UPGRADE = 5;
        static constexpr int BUT_ID_BUILD_FARM = 6;
        static constexpr int BUT_ID_BUILD_MINE = 7;
        static constexpr int BUT_ID_BUILD_OBELISK = 8;
        static constexpr int BUT_ID_DESTROY = 9;
        static constexpr int BUT_ID_ULTIMATE_SPELL = 10;

        explicit WindowBase(WindowDef def);

        kiln::Signal<int> signalAction; ///< A button id.

        [[nodiscard]] const std::shared_ptr<kiln::MovieClip>& image() const { return window_; }
        [[nodiscard]] const std::vector<std::shared_ptr<Button>>& buttons() const { return buttons_; }
        [[nodiscard]] USpellButton* ultimateButton() const { return ultimate_.get(); } ///< butSpell
        /// Updates prices, availability and the ultimate charge.
        void refresh();

        /// Adds the button of a unit slot.
        Button& addUnitButton(int slot, int typeId);
        void addUpgradeButton();

        /// Shows "max level" instead of the price.
        void showLocked(Button& button, bool locked);
        USpellButton& addUltimateButton();
        Button& addBuildButton(int slot, int typeId);
        Button& addDestroyButton();

    protected:
        void customDispose() override;

    private:
        static void showGold(kiln::MovieClip* clip, int gold);
        void placeWindow();
        void decorate();
        Button& addButton(kiln::MovieClip* movie, int id);
        void onButtonClick(Button* button);

        WindowDef def_;
        std::shared_ptr<kiln::MovieClip> window_;
        std::vector<std::shared_ptr<Button>> buttons_;
        std::shared_ptr<USpellButton> ultimate_;
    };

} // namespace takeover
