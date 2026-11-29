// TOResManager.h - Take Over's resource manager.
//
// At startup it renders the few clips of XMLData::preloadClips (the
// preloader shows the progress) and computes the animation ranges of every
// battle clip. The battle clips themselves are rendered the first time a
// battle needs them.
#pragma once

#include "engine/raster/ResourceManager.h"

namespace takeover {

    class TOResManager : public kiln::ResourceManager {
    public:
        /// With `addXMLData`, every battle clip is rendered at startup too
        /// (the game passes false).
        /// (The original also raised the stage frame rate to 120 while
        /// loading, to render more per second. The budget here is per frame.)
        explicit TOResManager(int gameFps, bool addXMLData = true);

    private:
        /// Fills ArmyStat::attackSeconds and the clip times from the clips.
        void measureClips();
    };

} // namespace takeover
