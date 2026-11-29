// CampaignScreens.h - choosing a campaign and its map.
#pragma once

#include "game/gui/GameScreen.h"
#include "game/gui/PlayerStatPanel.h"

namespace takeover {

    class ChooseCampaignScreen : public GameScreen {
    public:
        // The campaign buttons report CompanyInfo ids (0..2).
        static constexpr int BUT_QUIT = 3;
        static constexpr int BUT_DEEDS = 4;
        static constexpr int BUT_TALES = 5;

        explicit ChooseCampaignScreen(std::shared_ptr<GameScreenDef> def);

    protected:
        void initButtonsBlock() override;

    private:
        Button* addCampaignButton(kiln::MovieClip* clip, int companyId);
        GameScreenDef* def() const { return static_cast<GameScreenDef*>(def_.get()); }
    };

    class GlobalMapScreen : public GameScreen {
    public:
        static constexpr int BUT_QUIT = 0;
        static constexpr int BUT_EDICTS = 1;
        static constexpr int BUT_BADGES = 2;
        static constexpr int BUT_TALES = 3;

        explicit GlobalMapScreen(std::shared_ptr<GameScreenDef> def);

        /// The mission chosen with "TO BATTLE".
        kiln::Signal<int> signalLevel;

    protected:
        void customDispose() override;
        void initVisualBlock() override;
        void disposeVisualBlock() override;
        void initButtonsBlock() override;

    private:
        GameScreenDef* def() const { return static_cast<GameScreenDef*>(def_.get()); }
        kiln::MovieClip* mapClip() const { return clip("_-Lt"); } ///< The campaign's map.
        void createLevelButtons();
        void disposeLevelButtons();
        void onLevelClick(Button* button);
        void showLevelInfo(double x, double y, int levelNum);
        void onToBattle(Button* button);
        void onInfoBackClick(kiln::MouseEvent&);
        void hideLevelInfo();

        Profile* profile_ = nullptr;
        std::unique_ptr<PlayerStatPanel> statPanel_;
        std::vector<std::shared_ptr<Button>> levelButtons_;
        std::shared_ptr<kiln::MovieClip> infoPanel_; ///< LevelInfoPanelClass
        std::shared_ptr<Button> toBattle_;
    };

} // namespace takeover
