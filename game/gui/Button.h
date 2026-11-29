// Button.h - a game button, a MovieClipButton with signals, a caption and
// sounds.
#pragma once

#include "engine/core/Disposable.h"
#include "engine/display/MovieClipButton.h"

#include <memory>
#include <optional>
#include <string>

namespace takeover {

    /// What a Button is built from.
    struct ButtonDef {
        std::shared_ptr<kiln::MovieClip> movie;
        std::optional<std::string> caption;       ///< Shown in the clip's mcText.txt.
        int id = -1;

        static ButtonDef make(std::shared_ptr<kiln::MovieClip> movie, std::optional<std::string> caption, int id = -1) {
            return {std::move(movie), std::move(caption), id};
        }
    };

    class Button : public kiln::Disposable {
    public:
        Button() = default;
        explicit Button(ButtonDef def) { init(std::move(def)); }

        Button& init(ButtonDef def);

        kiln::Signal<Button*> signalClick;
        kiln::Signal<Button*> signalRollOver;
        kiln::Signal<Button*> signalRollOut;

        /// Sound ids played on roll over and click (media::SoundId).
        int overSound = 0;
        int clickSound = 0;

        [[nodiscard]] const ButtonDef& def() const { return def_; }
        [[nodiscard]] int id() const { return def_.id; }
        [[nodiscard]] bool enabled() const { return behavior_->isEnabled(); }
        void setEnabled(bool value) { behavior_->setEnabled(value); }
        [[nodiscard]] kiln::MovieClip* image() const { return behavior_ ? behavior_->image() : nullptr; }

        [[nodiscard]] std::string caption() const;
        void setCaption(const std::string& html);

        /// Read-only mode: the button can't be clicked but still lights up
        /// under the cursor, so its hint can be shown.
        void setReadOnly(bool readOnly = true);
        [[nodiscard]] bool isClickable() const { return clickable_; }

    protected:
        void customDispose() override;
        void onMouseClick(kiln::MouseEvent& event);
        void onRollOver(kiln::MouseEvent& event);
        void onRollOut(kiln::MouseEvent& event);

    private:
        void onReadOnlyRollOver(kiln::MouseEvent& event);
        void onReadOnlyRollOut(kiln::MouseEvent& event);

        ButtonDef def_;
        std::unique_ptr<kiln::MovieClipButton> behavior_;
        bool clickable_ = true;
    };

} // namespace takeover
