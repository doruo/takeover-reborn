// PlayerStatPanel.h - rank, XP bar and free edicts of the selected campaign.
#pragma once

#include "engine/display/MovieClip.h"

#include <memory>

namespace takeover {

    class Profile;

    class PlayerStatPanel {
    public:
        PlayerStatPanel(kiln::MovieClip* panel, Profile& profile);
        void refresh();

    private:
        std::shared_ptr<kiln::MovieClip> panel_;
        Profile* profile_;
    };

} // namespace takeover
