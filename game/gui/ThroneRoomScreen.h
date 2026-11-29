// ThroneRoomScreen.h - spending rank points on edicts. Shows the edicts tree, the unit tiers and spells
// it unlocks, with hints.
#pragma once

#include "game/gui/EdictIcon.h"
#include "game/gui/GameScreen.h"
#include "game/gui/PlayerStatPanel.h"

namespace takeover {

    class ArmyStat;

    class ThroneRoomScreen : public GameScreen {
    public:
        static constexpr int BUT_OK = 0;
        static constexpr int BUT_UNDO = 1;

        explicit ThroneRoomScreen(std::shared_ptr<GameScreenDef> def);

    protected:
        void customDispose() override;
        void initVisualBlock() override;
        void disposeVisualBlock() override;
        void initButtonsBlock() override;
        void disposeButtonsBlock() override;
        void onButtonClick(Button* button) override;

    private:
        [[nodiscard]] EdictTree& edicts() const;
        void createIcons();
        void disposeIcons();
        void refresh();
        void onEdictClick(EdictIcon* icon);
        std::shared_ptr<Button> createUnitButton(kiln::MovieClip* icon, const ArmyStat& stat, int id);
        static void setGrayed(bool enabled, kiln::DisplayObject* clip);
        void refreshUnlocks();
        void onUnitRollOver(Button* button);
        void onSpellRollOver(Button* button);
        void hideHint(Button* button = nullptr);

        GameScreenDef* def() const { return static_cast<GameScreenDef*>(def_.get()); }

        Profile* profile_ = nullptr;
        HintLayer* hintLayer_ = nullptr;
        std::unique_ptr<PlayerStatPanel> statPanel_;
        Button* resetButton_ = nullptr;
        std::vector<std::shared_ptr<EdictIcon>> edictIcons_;
        std::vector<std::vector<std::shared_ptr<Button>>> unitButtons_;
        std::vector<std::shared_ptr<Button>> spellButtons_;
        int unitHintId_ = 0;
        int spellHintId_ = 0;
    };

} // namespace takeover
