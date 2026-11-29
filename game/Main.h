// Main.h - the game's root sprite: boot sequence, screen flow, music and
// achievement popups.
//
//   loading screen -> Armor Games intro -> IriySoft intro -> GameIntro
//   -> Title -> ChooseProfile -> ChooseCampaign -> GlobalMap
//   GlobalMap -> ThroneRoom / BadgesRoom / Battle -> MissionOver
//   -> GlobalMap / Victory / ThroneRoom
#pragma once

#include "engine/display/DisplayObjectContainer.h"
#include "game/GameStorage.h"
#include "engine/input/KeyboardDevice.h"
#include "engine/input/MouseDevice.h"
#include "game/StateManager.h"
#include "game/gui/Button.h"
#include "game/gui/HintWindow.h"
#include "game/gui/ScreenDefs.h"

#include <deque>
#include <memory>
#include <optional>
#include <utility>

namespace takeover {

    class Badge;
    class BattleScreen;
    class GameScreen;
    class IntroScreen;
    class PreloaderScreen;
    class TOResManager;

    class Main : public kiln::Sprite {
    public:
        Main();
        ~Main() override;

        /// Builds the scene once Main is on the stage.
        void init();

        /// Skips the intros and menus and starts this battle with a fresh
        /// profile once loaded (--level).
        void quickStart(int campaign, int level) { quickStart_ = {campaign, level}; }

    private:
        [[nodiscard]] Profile& profile();
        void showVersion(bool enable);
        void createLogoPanel();
        void showPreloader();
        void onPreloaderStart();
        void onLoadingFrame(kiln::Event& event);
        void onFinishCaching();           ///< onFinishCaching
        std::shared_ptr<IntroScreen> playIntro(const std::string& introClass, void (Main::*then)(), const std::string& url);
        void onSponsorIntroDone();
        double playTransition(bool out);
        void start();
        void onEnterFrame(kiln::Event& event);
        void onBadgeUnlocked(Badge* badge, const std::string& key);

        std::shared_ptr<ScreenDef> screenDef();
        std::shared_ptr<GameScreenDef> gameScreenDef(std::shared_ptr<GameScreenDef> def = nullptr);
        void showScreen(std::shared_ptr<GameScreen> screen, bool lockSound = false);

        void showGameIntro();
        void onGameIntroButton(int id);
        void onIntroSkipped();
        void onLogoClick(Button*);
        void onLogoRollOut(Button*);
        void onLogoRollOver(Button*);
        void showTitle();
        void onStorageReady();
        void onTitleButton(int id);
        void showChooseProfile();
        void onChooseProfileButton(int id);
        void showChooseCampaign();
        void onChooseCampaignButton(int id);
        void showGlobalMap();
        void onGlobalMapButton(int id);
        void onLevelChosen(int levelNum);
        void onMissionOver(std::shared_ptr<MissionResult> result);
        void onMissionOverButton(int id);
        std::shared_ptr<MissionOverDef> missionOverDef(const MissionResult& result);
        void showVictory();
        void onVictoryButton(int id);
        void showThroneRoom();
        void onThroneRoomButton(int id);
        void enableLogo(bool enable);
        void startLevel(int levelNum);
        void createBattle();
        void onBattleReady(BattleScreen* battle);
        void onBattleEnableLogo(bool enable);
        void onBattleRestart();
        void onBattleQuit();
        void showBadgesRoom();
        void onBadgesRoomButton(int id);

        static constexpr int FRAME_RATE = 30;
        static constexpr double FRAME_TIME = 1.0 / FRAME_RATE; ///< Dt of every update

        std::shared_ptr<kiln::Sprite> screens_;
        std::shared_ptr<HintLayer> hintLayer_;
        std::shared_ptr<GameStorage> storage_;
        std::shared_ptr<kiln::MouseDevice> mouse_;
        std::shared_ptr<kiln::KeyboardDevice> keyboard_;
        std::shared_ptr<StateManager> states_;
        std::shared_ptr<TOResManager> resources_;
        std::shared_ptr<kiln::DisplayObject> version_;
        std::shared_ptr<Button> logoButton_;
        std::shared_ptr<PreloaderScreen> preloader_;
        std::deque<Badge*> badgeQueue_;
        std::shared_ptr<kiln::MovieClip> achievementPopup_;
        bool storageReady_ = false;
        int pendingLevel_ = 0;
        std::optional<std::pair<int, int>> quickStart_; ///< Campaign and level.
    };

} // namespace takeover
