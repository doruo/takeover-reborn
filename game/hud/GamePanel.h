// GamePanel.h - the battle HUD's bottom panel.
//
// Gold, supply and mana with their tooltips, the spell bar (three spells
// and the ultimate power), the menu, help and speed buttons, and the clock
// with the rank the time is worth.
#pragma once

#include "engine/core/Disposable.h"
#include "engine/core/Signal.h"
#include "game/level/InputProcess.h"
#include "game/gui/ButtonSet.h"

#include <memory>

namespace kiln {
    class Event;
    class MouseEvent;
    class MovieClip;
}

namespace takeover {

    class HintWindow2;
    class Level;
    class Spell;

    /// What the panel shows.
    class IResourceSource {
    public:
        virtual ~IResourceSource() = default;
        [[nodiscard]] virtual int getGold() const = 0;
        [[nodiscard]] virtual int getGoldSpeed() const = 0;
        [[nodiscard]] virtual int getArmyPower() const = 0;
        [[nodiscard]] virtual int getSupplyPower() const = 0;
        [[nodiscard]] virtual int getGoldForSupply() const = 0;
        [[nodiscard]] virtual int getMana() const = 0;
        [[nodiscard]] virtual int getManaSpeed() const = 0;
        [[nodiscard]] virtual double getUltimateFactor() const = 0;
    };

    /// The ultimate power button, filling up while the power charges.
    class USpellButton : public Button {
    public:
        explicit USpellButton(ButtonDef def);

        /// Shows the charge, 0..1. Clickable when full.
        void setReadyFactor(double factor);

    private:
        kiln::MovieClip* iconBack_ = nullptr;
    };

    class GamePanel : public kiln::UpdatableObject, public IInputProcess {
    public:

        static constexpr double GOLD_TIME = 5 * 60 + 30;   ///< Under it: "PERFECT".
        static constexpr double SILVER_TIME = 9 * 60 + 30; ///< Under it: "GREAT".

        static constexpr int BUT_MENU = 0;
        static constexpr int BUT_HELP = 1;
        static constexpr int BUT_FAST = 2;
        static constexpr int BUT_FAST_ON = 3;
        static constexpr int BUT_COUNT = 3;
        static constexpr int BUT_USPELL = BUT_COUNT + 2;

        static constexpr int BUT_CHEAT_0 = BUT_COUNT;
        static constexpr int BUT_CHEAT_1 = BUT_COUNT + 1;

        /// Fills the spell hint for a spell bar button.
        static void showSpellHint(int spellId, Level& level);

        /// Fills a spell hint window.
        static void fillSpellHint(const Spell& spell, HintWindow2& hint);

        GamePanel& init(Level& level); ///< initGamePanel

        kiln::Signal<int> signalSpellButton;
        kiln::Signal<int> signalMenuButton;
        kiln::Signal<int> signalUltimate;

        [[nodiscard]] const std::shared_ptr<kiln::MovieClip>& image() const { return panel_; }
        void update(double timeElapsed) override;

        /// Turns every spell button off.
        void releaseSpellButtons();

        /// Lays out the available spell buttons.
        void layoutSpellButtons();
        void setUltimateVisible(bool visible);

        /// Shows the player's resources.
        void showResources(const IResourceSource& source);

        // IInputProcess
        [[nodiscard]] bool isEnabled() const override {
            return enabled_;
        }

        void setEnabled(bool enabled) override {
            enabled_ = enabled;
        }

        bool process(double timeElapsed, bool locked) override;

        void reset() override {
            releaseSpellButtons();
        }

    protected:
        void customDispose() override;

    private:

        void createPanel();
        void destroyPanel();

        std::shared_ptr<Button> makeButton(kiln::MovieClip* movie, int id);
        std::shared_ptr<SwitchButton> makeSpellButton(int id);

        void toggleSpellButton(int pressedId);
        void swapSpeedButtons();
        void onMenuClick(Button* button);
        void onMenuOver(Button* button);
        void onSpellOver(Button* button);      ///< onButtonsOver2
        void onButtonOut(Button* button);
        void onSpellClick(Button* button);
        void onUltimateClick(Button* button);

        [[nodiscard]] Spell spellOf(int buttonId) const;

        void listenResourceHints();
        void unlistenResourceHints();
        void onResourceOver(kiln::MouseEvent& event);
        void onResourceOut(kiln::MouseEvent& event);

        [[nodiscard]] int hintTypeOf(kiln::DisplayObject* object) const;

        void fadeIn(kiln::DisplayObject* hint, bool enable);
        void fadeOut(kiln::DisplayObject* hint, bool enable);
        void onFadeIn(kiln::Event& event);
        void onFadeOut(kiln::Event& event);

        Level* level_ = nullptr;
        bool enabled_ = true;

        std::shared_ptr<kiln::MovieClip> panel_;  ///< GamePanelClass.

        std::shared_ptr<ButtonSet> menuButtons_;
        int pendingMenuButton_ = -1;

        std::shared_ptr<ButtonSet> spellButtons_;
        int pendingSpellButton_ = -1;

        std::shared_ptr<USpellButton> ultimateButton_;
        int pendingUltimate_ = -1;

        // The layout of the spell bar, measured on the clip (static in the original).
        int ultimateX_ = 0, centerX_ = 0, buttonSpacing_ = 0;
    };

} // namespace takeover
