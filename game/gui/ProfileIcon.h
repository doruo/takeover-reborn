// ProfileIcon.h - one save slot on the profile screen, with its campaign
// progress and the delete confirmation.
#pragma once

#include "engine/display/MovieClip.h"
#include "game/gui/Button.h"

#include <memory>

namespace takeover {

    class GameStorage;
    class Profile;

    class ProfileIcon : public kiln::Disposable {
    public:
        ProfileIcon(kiln::MovieClip* slot, GameStorage& storage, int id);

        kiln::Signal<ProfileIcon*> signalClick;

        /// (icon, confirmed) after the delete question.
        kiln::Signal<ProfileIcon*, bool> signalDelete;

        [[nodiscard]] Profile& profile() const;
        [[nodiscard]] bool isEmpty() const;
        [[nodiscard]] int id() const { return id_; }

        void recreateSlot(bool enable = true);

    protected:
        void customDispose() override;

    private:
        void onIconClick(Button*);
        void showCompanyProgress(kiln::MovieClip* icon, int companyId);
        void onDeleteClick(Button*);
        void disposeConfirmButtons();
        void onDeleteNo(Button*);
        void onDeleteYes(Button*);

        std::shared_ptr<kiln::MovieClip> slot_;
        GameStorage* storage_;
        int id_;
        std::shared_ptr<Button> iconButton_, deleteButton_, yesButton_, noButton_;
    };

} // namespace takeover
