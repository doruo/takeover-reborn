// BattleScreen.h - the screen hosting a battle.
//
// It builds the GameBattle for the chosen mission, shows the tutorial panel
// on the first two missions, opens the pause menu (resume, restart, quit
// with a confirmation), and reports the end of the mission after the
// closing transition. It also feeds the badges' metrics as the battle goes.
#pragma once

#include "game/gui/GameScreen.h"

#include <memory>

namespace kiln {
    class TextField;
}

namespace takeover {

    class GameBattle;
    class Level;

    /// The pause menu.
    class BattlePauseScreen : public GameScreen {
    public:
        explicit BattlePauseScreen(std::shared_ptr<ScreenDef> def);

        kiln::Signal<> signalResume;
        kiln::Signal<> signalRestart;
        kiln::Signal<> signalQuit;

    protected:
        void customDispose() override;
        void initButtonsBlock() override;
        void disposeButtonsBlock() override;

    private:
        void initQuestion();
        void disposeQuestion();

        /// Asks "really?". Yes dispatches `onYes`.
        void ask(const std::string& message, kiln::Signal<>* onYes);
        void closeQuestion();

        std::shared_ptr<kiln::MovieClip> question_; ///< scrYesVsNoClass.
        std::shared_ptr<Button> no_;
        std::shared_ptr<Button> yes_;
        kiln::Signal<>* pendingYes_ = nullptr;
    };

    /// The tutorial panel of missions 1 and 2.
    class HelpScreen : public GameScreen {
    public:
        static constexpr int BUT_SWITCH = 1;

        HelpScreen(GameBattle& battle, int levelId);

        void update(double timeElapsed) override;

    protected:
        void initVisualBlock() override;
        void disposeVisualBlock() override;
        void initButtonsBlock() override;
        void disposeButtonsBlock() override;
        void onButtonClick(Button* button) override;

    private:
        void showPanel(bool show);
        void onTutorialEvent(const std::string& eventId);
        void onTutorial1Event(const std::string& eventId);
        void onTutorial2Event(const std::string& eventId);

        int levelId_;
        kiln::MovieClip* panel_ = nullptr;          ///< scrTutorialClass.
        std::shared_ptr<kiln::MovieClip> text_;     ///< Tutorial<N>TextClass.
        kiln::TextField* switchText_ = nullptr;
        bool shown_ = false;
    };

    class BattleScreen : public GameScreen {
    public:
        BattleScreen(int levelNum, std::shared_ptr<GameScreenDef> def);
        ~BattleScreen() override;

        kiln::Signal<BattleScreen*> signalReady;                         ///< The battle is over.
        kiln::Signal<std::shared_ptr<MissionResult>> signalMissionOver;  ///< After the delay.
        kiln::Signal<> signalRestart;
        kiln::Signal<> signalQuit;
        kiln::Signal<bool> signalEnableLogo;                             ///< Paused or not.

        /// Reports the end of the mission after `seconds`.
        void setStartDelay(double seconds) { endDelay_ = seconds; }

        void update(double timeElapsed) override;

    protected:
        void customDispose() override;
        void initVisualBlock() override;
        void disposeVisualBlock() override;

    private:
        void createBattle();
        void destroyBattle();
        void onMenu();
        void onRestart() { signalRestart.dispatch(); }
        void onQuit();
        void onResume();
        void closePause();
        void onStatsChanged(Level* level);
        void onMissionOver(std::shared_ptr<MissionResult> result);

        int levelNum_;
        std::shared_ptr<GameScreenDef> gameDef_;
        double playTime_ = 0;
        std::shared_ptr<kiln::Sprite> content_;
        std::shared_ptr<GameBattle> battle_;
        std::shared_ptr<HelpScreen> help_;
        std::shared_ptr<BattlePauseScreen> pause_;
        std::shared_ptr<MissionResult> result_;
        double endDelay_ = 0;
        int enemiesDestroyed_ = 0;
        int strongholdsCaptured_ = 0;
    };

} // namespace takeover
