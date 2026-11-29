// MusicConst.h - the two music tracks.
#pragma once

#include "game/media/MediaToggle.h"

namespace takeover {

    class MusicConst : public MediaToggle {
    public:
        static MusicConst& instance();

        static inline bool MODE_MUTE = false;

        void playGameplayMusic();
        void playMenuMusic();
        void stopMusic();

    private:
        MusicConst();
    };

} // namespace takeover
