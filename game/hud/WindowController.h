// WindowController.h - opens the window of the building the player clicks.
//
// Own strongholds get a recruiting window (castle, town, camp, magic tower),
// own build places a building or destroying window, enemy places an
// information window. The controller turns the window's buttons into
// actions (buy a squad, upgrade, build...) and fills their tooltips.
#pragma once

#include "engine/core/Signal.h"
#include "game/level/InputProcess.h"
#include "game/hud/WindowBase.h"

#include <memory>
#include <string>

namespace kiln {
    class MouseEvent;
    class SoundChannel;
    class Sprite;
}

namespace takeover {

    class ArmyStat;
    class CombatantKey;
    class KeyNode;
    class NodeKey;
    class BuildPlaceView;
    class StrongholdView;
    class FsmState;
    class HintWindow2;
    class Level;
    class NodeContent;
    struct ArmyStatBonus;
    enum class SupplyBuildingType;

    /// An open window and what it is about.
    struct WindowInfo {
        explicit WindowInfo(NodeContent* content) : node(content) { stateChanged(); }
        void dispose();

        /// Did the stronghold change state since last time?.
        bool stateChanged();

        std::shared_ptr<WindowBase> window;
        NodeContent* node;
        std::shared_ptr<CombatantKey> owner;
        int openSound = -1;
        int level = 0;

    private:
        FsmState* lastState_ = nullptr;
    };

    class WindowController : public kiln::UpdatableObject, public IInputProcess {
    public:
        /// Colors a text by squad level: blue for veterans, yellow for elites.
        static std::string levelColored(int squadLevel, const std::string& text) {
            if (squadLevel == 1)
                return "<FONT COLOR='#00CBFF'>" + text + "</FONT>";

            if (squadLevel == 2)
                return "<FONT COLOR='#FFFF00'>" + text + "</FONT>";

            return text;
        }

        /// "Regular", "Veteran" or "Elite".
        static std::string levelName(int squadLevel) {
            if (squadLevel == 1)
                return "Veteran";

            if (squadLevel >= 2)
                return "Elite";

            return "Regular";
        }

        /// What the rank gives.
        static std::string levelBonusText(int squadLevel);

        /// Fills a unit hint window: name, HP, damage, abilities....
        static void fillUnitHint(const ArmyStat& stat, const ArmyStatBonus& bonus, HintWindow2& hint, int squadLevel = 0);

        explicit WindowController(Level& level);

        kiln::Signal<WindowInfo*> signalWindowOpened;
        kiln::Signal<WindowInfo*> signalWindowClosed;

        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& image() const { return image_; }
        void update(double timeElapsed) override;

        /// Opens (or closes) the window of a building.
        void openWindow(NodeContent* node, Combatant* player);
        void closeWindow();

        // IInputProcess
        [[nodiscard]] bool isEnabled() const override { return enabled_; }
        void setEnabled(bool enabled) override { enabled_ = enabled; }
        bool process(double timeElapsed, bool locked) override;
        void reset() override { closeWindow(); }

    protected:
        void customDispose() override;

    private:
        void stopSound();
        void listenWindow(WindowBase* window, bool enable);
        void onWindowRollOut(kiln::MouseEvent&);
        void onWindowRollOver(kiln::MouseEvent&);
        void show(std::unique_ptr<WindowInfo> info);
        [[nodiscard]] int frameColorOf(const NodeKey& node);
        static bool statsOnRight(double x) { return x < 700; }
        std::unique_ptr<WindowInfo> keyNodeWindow(StrongholdView& node, Combatant& owner);
        std::unique_ptr<WindowInfo> buildPlaceWindow(BuildPlaceView& place, Combatant& owner);
        void build(SupplyBuildingType type);
        void buyUnit(int unitId);
        void upgrade();
        void doAction();
        std::shared_ptr<WindowBase> enemyWindow(NodeContent& node, const Point2D& position, const std::string& text);
        std::shared_ptr<WindowBase> castleWindow(KeyNode& node, const Point2D& position);
        std::shared_ptr<WindowBase> townWindow(KeyNode& node, const Point2D& position);
        std::shared_ptr<WindowBase> towerWindow(KeyNode& node, const Point2D& position);
        std::shared_ptr<WindowBase> buildWindow(NodeContent& node, const Point2D& position);
        std::shared_ptr<WindowBase> destroyWindow(NodeContent& node, const Point2D& position);
        CenterPanelDef centerOf(NodeContent& node, bool active, int frame, const Point2D& position);
        void listenButtons(WindowBase& window);
        void onButtonOver(Button* button);
        void onButtonOut(Button* button);
        void showHintNear(int hintId, kiln::DisplayObject* buttonImage);
        static std::string upgradeText(int toLevel);
        static std::string buildingText(const Combatant& combatant, SupplyBuildingType type);
        void showUnitHint(Combatant& combatant, int unitId, int level);

        Level* level_;
        std::shared_ptr<kiln::Sprite> image_;
        std::unique_ptr<WindowInfo> current_;
        std::shared_ptr<kiln::SoundChannel> sound_;
        bool mouseOverWindow_ = true;
        bool enabled_ = false;
        int pendingAction_ = -1;
    };

} // namespace takeover
