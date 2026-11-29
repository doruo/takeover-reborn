// MissionOverScreen.h - victory or defeat, the medal and the statistics of
// every side.
#pragma once

#include "engine/core/Tween.h"
#include "game/gui/GameScreen.h"
#include "game/gui/PlayerStatPanel.h"

#include <map>

namespace takeover {

    class LevelInfo;

    /// A bar that fills up to a statistic. Bars
    /// with the same key share their maximum, so the sides compare visually.
    class StripeIndicator : public kiln::UpdatableObject {
    public:
        StripeIndicator(std::string key, int value, kiln::MovieClip* stripe);
        static void resetMaxValues();
        void update(double timeElapsed) override;

    protected:
        void customDispose() override;

    private:
        static std::map<std::string, int>& maxValues();
        std::shared_ptr<kiln::MovieClip> stripe_;
        std::string key_;
        int value_;
        std::shared_ptr<kiln::Tween> tween_;
    };

    class MissionOverScreen : public GameScreen {
    public:
        static constexpr int BUT_OK = 0;

        explicit MissionOverScreen(std::shared_ptr<MissionOverDef> def);
        void update(double timeElapsed) override;

    protected:
        void customDispose() override;
        void initVisualBlock() override;
        void disposeVisualBlock() override;
        void initButtonsBlock() override;

    private:
        MissionOverDef* def() const { return static_cast<MissionOverDef*>(def_.get()); }
        void createStripes();
        void disposeStripes();
        void updateStripes(double timeElapsed);
        void applyStatusScale();
        void addStripe(int id, const MissionStats& stats);
        static std::string formatTime(double seconds);
        static std::string nextMedalText(int completeStatus, const LevelInfo& level);

        Profile* profile_ = nullptr;
        std::shared_ptr<MissionResult> result_;
        std::unique_ptr<PlayerStatPanel> statPanel_;
        std::shared_ptr<kiln::MovieClip> stripes_;
        std::vector<std::shared_ptr<StripeIndicator>> indicators_;
        std::shared_ptr<kiln::Tween> statusTween_;
    };

} // namespace takeover
