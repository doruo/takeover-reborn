// IntroScreen.h - plays a splash clip once, clickable to open the
// sponsor's site.
#pragma once

#include "engine/display/MovieClip.h"
#include "engine/core/Signal.h"

#include <memory>
#include <string>

namespace takeover {

    class IntroScreen : public std::enable_shared_from_this<IntroScreen> {
    public:
        /// Creates an intro and keeps it alive until its clip reaches the last
        /// frame (the original lived on through its ENTER_FRAME listener).
        static std::shared_ptr<IntroScreen> play(std::shared_ptr<kiln::MovieClip> intro, std::string url = "");
        IntroScreen(std::shared_ptr<kiln::MovieClip> intro, std::string url = "");
        ~IntroScreen();

        kiln::Signal<> signalFinish;
        [[nodiscard]] const std::shared_ptr<kiln::MovieClip>& clip() const { return clip_; }

    private:
        void onEnterFrame(kiln::Event& event);
        void onClick(kiln::MouseEvent& event);
        void dispose();

        std::shared_ptr<kiln::MovieClip> clip_;
        std::shared_ptr<kiln::Sprite> clickArea_;
        std::string url_;
        std::shared_ptr<IntroScreen> self_; ///< Keeps the intro alive while it plays.
    };

} // namespace takeover
