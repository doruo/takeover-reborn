// EdictIcon.h - one edict on the throne room screen.
#pragma once

#include "game/gui/Button.h"
#include "game/sim/battle/Edicts.h"

namespace takeover {

    class EdictIcon : public kiln::Disposable {
    public:
        EdictIcon(Edict& edict, kiln::MovieClip* icon, int iconFrame);

        kiln::Signal<EdictIcon*> signalClick;
        [[nodiscard]] Edict& edict() const { return *edict_; }

        /// Shows the levels bought, buyable or locked. `edictCount` is the
        /// number of points spent in the campaign.
        void updateIconView(int edictCount);

    protected:
        void customDispose() override;

    private:
        void showLevel(kiln::MovieClip* icon, bool enabled, bool canBuy, int id, bool present, const std::string& hint,
                       const std::string& prefix);
        void onClick(Button*);

        Edict* edict_;
        std::shared_ptr<kiln::MovieClip> icon_;
        int iconFrame_;
        std::shared_ptr<Button> button_;
    };

} // namespace takeover
