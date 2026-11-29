// ScreenDefs.h - what screens are built from.
#pragma once

#include "game/sim/battle/MissionStats.h"

#include <memory>
#include <string>

namespace kiln {
    class KeyboardDevice;
    class MouseDevice;
}

namespace takeover {

    class HintLayer;
    class Profile;
    class TOResManager;

    struct ScreenDef {
        virtual ~ScreenDef() = default;

        /// Library class of the screen's view. Empty for a plain Sprite.
        std::string viewClass;
        virtual void dispose() { viewClass.clear(); }
    };

    /// A screen of a profile.
    struct GameScreenDef : ScreenDef {
        Profile* profile = nullptr;
        kiln::MouseDevice* mouse = nullptr;
        kiln::KeyboardDevice* keyboard = nullptr;
        TOResManager* resources = nullptr;
        HintLayer* hintLayer = nullptr;
    };

    struct MissionOverDef : GameScreenDef {
        std::shared_ptr<MissionResult> missionResult;
        double xpEarned = 0;
        int completeStatus = 0;                       ///< LevelProgress rank + 1.

        void dispose() override {
            missionResult.reset();
            GameScreenDef::dispose();
        }
    };

    /// Devices and profile without a view.
    struct InputDef {
        Profile* profile = nullptr;
        kiln::MouseDevice* mouse = nullptr;
        kiln::KeyboardDevice* keyboard = nullptr;
    };

} // namespace takeover
