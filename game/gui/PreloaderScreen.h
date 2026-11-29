// PreloaderScreen.h - the loading screen and its "start" button. The port has nothing to load: Main shows it at 100%,
// waiting for the click that starts the splash screens, as the original
// did once its resources were cached.
#pragma once

#include "engine/display/MovieClip.h"
#include "engine/display/TextField.h"
#include "engine/core/Disposable.h"
#include "engine/display/MovieClipButton.h"
#include "game/gui/Branding.h"

#include <memory>

namespace takeover {

    class PreloaderScreen : public kiln::Disposable {
    public:
        PreloaderScreen(int statusTextNum = 0, bool showButtonAfterComplete = false);

        /// Loading finished and the player clicked start.
        kiln::Signal<> signalStart;

        [[nodiscard]] const std::shared_ptr<kiln::MovieClip>& image() const { return clip_; }
        void setProgress(double fraction);
        void complete();

    protected:
        void customDispose() override;

    private:
        void onStartClick(kiln::MouseEvent&);
        [[nodiscard]] kiln::TextField* text(std::string_view name) const;
        [[nodiscard]] kiln::MovieClip* clip(std::string_view name) const;

        static constexpr int FRAME_LOADING = 1;
        static constexpr int FRAME_COMPLETE = 10;

        std::shared_ptr<kiln::MovieClip> clip_;
        std::unique_ptr<kiln::MovieClipButton> startButton_;
        std::unique_ptr<Branding> branding_;
        bool showButton_ = false;
    };

    /// The "ver. 1.1.5" label.
    std::shared_ptr<kiln::MovieClip> createVersionLabel();

} // namespace takeover
