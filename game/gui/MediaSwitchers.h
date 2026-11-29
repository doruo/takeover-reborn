// MediaSwitchers.h - the music and sound buttons in the corner of the
// screens, with their glowing backlight and hint.
#pragma once

#include "engine/display/MovieClip.h"
#include "engine/core/Disposable.h"
#include "game/gui/HintWindow.h"

#include <memory>

namespace takeover {

    class MediaSwitchers : public kiln::Disposable {
    public:
        explicit MediaSwitchers(kiln::MovieClip* block);

    protected:
        void customDispose() override;

    private:
        [[nodiscard]] kiln::MovieClip* butMusic() const;
        [[nodiscard]] kiln::MovieClip* butSound() const;
        static kiln::MovieClip* backlight(kiln::DisplayObject* icon);
        void attachBacklight(kiln::MovieClip* icon);
        void detachBacklight(kiln::MovieClip* icon);
        void onMusicRollOver(kiln::MouseEvent& event);
        void onSoundRollOver(kiln::MouseEvent& event);
        void showHint(kiln::MovieClip* button, const char* text);
        void onRollOut(kiln::MouseEvent& event);
        void onBacklightFrame(kiln::Event& event);

        std::shared_ptr<kiln::MovieClip> block_;
        std::unique_ptr<HintWindow> hint_;
    };

} // namespace takeover
