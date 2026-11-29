// ChooseProfileScreen.h - the three save slots.
#pragma once

#include "game/gui/GameScreen.h"
#include "game/gui/ProfileIcon.h"
#include "game/gui/TitleScreen.h"

namespace takeover {

    class GameStorage;

    class ChooseProfileScreen : public GameScreen {
    public:
        static constexpr int BUT_SELECT = 100;
        static constexpr int BUT_QUIT = 101;

        ChooseProfileScreen(std::shared_ptr<ScreenDef> def, GameStorage& storage);

    protected:
        void customDispose() override;
        void initButtonsBlock() override;

    private:
        [[nodiscard]] kiln::MovieClip* window() const { return static_cast<kiln::MovieClip*>(image_.get()); }
        [[nodiscard]] kiln::MovieClip* panel() const { return clip("mcBackPanel"); }
        void createIcons();
        void disposeIcons();
        void onIconClick(ProfileIcon* icon);
        void onIconDelete(ProfileIcon* icon, bool yes);

        GameStorage* storage_;
        std::unique_ptr<TitleScreenBack> background_;
        std::vector<std::shared_ptr<ProfileIcon>> icons_;
    };

} // namespace takeover
