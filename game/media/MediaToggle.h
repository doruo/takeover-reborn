// MediaToggle.h - what MusicConst and SoundConst share: a SoundManager that
// can be muted, and the on/off switch clip of the screens (frames "lbOn" /
// "lbOff", children "butMusicOn"/"butMusicOff" or "butSoundOn"/"butSoundOff").
#pragma once

#include "engine/display/MovieClip.h"
#include "engine/audio/SoundManager.h"

#include <memory>
#include <string>

namespace takeover {

    class MediaToggle {
    public:
        MediaToggle(std::string onButtonName, std::string offButtonName);
        virtual ~MediaToggle() = default;

        [[nodiscard]] kiln::SoundManager& manager() { return *manager_; }

        [[nodiscard]] bool enabled() const;
        void setEnabled(bool enable);

        /// Binds / unbinds a switch clip.
        void attachSwitch(kiln::MovieClip* target);
        void detachSwitch(kiln::MovieClip* target);

    private:
        void onMouseClick(kiln::MouseEvent& event);

        /// Muting sets the volume to a tiny value instead of 0, as the original.
        static constexpr double kMinVolume = 1e-7;
        std::shared_ptr<kiln::SoundManager> manager_;
        std::weak_ptr<kiln::DisplayObject> switch_;
        std::string onButtonName_, offButtonName_;
    };

} // namespace takeover
