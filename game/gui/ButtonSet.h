// ButtonSet.h - a group of buttons with shared signals, and a two-state
// button.
#pragma once

#include "game/gui/Button.h"
#include "game/media/SoundConst.h"

#include <memory>
#include <vector>

namespace takeover {

    class ButtonSet : public kiln::Disposable {
    public:
        kiln::Signal<Button*> signalClick;
        kiln::Signal<Button*> signalRollOver;
        kiln::Signal<Button*> signalRollOut;

        void addButton(std::shared_ptr<Button> button) {
            button->signalClick.addListener(this, &ButtonSet::onClick);
            button->signalRollOver.addListener(this, &ButtonSet::onRollOver);
            button->signalRollOut.addListener(this, &ButtonSet::onRollOut);
            buttons_.push_back(std::move(button));
        }

        [[nodiscard]] Button* getButton(int index) const { return buttons_[static_cast<std::size_t>(index)].get(); }
        [[nodiscard]] int count() const { return static_cast<int>(buttons_.size()); }

    protected:
        void customDispose() override {
            for (auto& button : buttons_)
                if (button)
                    button->dispose();
            buttons_.clear();
            signalClick.dispose();
            signalRollOver.dispose();
            signalRollOut.dispose();
        }

    private:
        void onClick(Button* button) { signalClick.dispatch(button); }
        void onRollOver(Button* button) { signalRollOver.dispatch(button); }
        void onRollOut(Button* button) { signalRollOut.dispatch(button); }

        std::vector<std::shared_ptr<Button>> buttons_;
    };

    /// A button with a second look for its "on" state. The second clip
    /// replaces the first while on.
    class SwitchButton : public Button {
    public:
        SwitchButton(ButtonDef off, ButtonDef on) {
            init(std::move(off));
            onButton_ = std::make_shared<Button>(std::move(on));
            onButton_->signalClick.addListener([this](Button*) { forwardClick(); });
            onButton_->signalRollOver.addListener([this](Button*) { signalRollOver.dispatch(this); });
            onButton_->signalRollOut.addListener([this](Button*) { signalRollOut.dispatch(this); });
            setHidden(false);
        }

        /// Places both looks.
        void moveTo(int x, int y) {
            image()->setX(x), image()->setY(y);
            onButton_->image()->setX(x), onButton_->image()->setY(y);
        }

        /// Hides the button completely, or shows it "off".
        void setHidden(bool hidden) {
            if (!hidden) {
                show(*onButton_, false);
                show(*this, true);
                on_ = false;
            } else {
                show(*this, false);
                show(*onButton_, false);
            }
        }

        [[nodiscard]] bool isOn() const { return on_; }
        void setOn(bool on) {
            if (on_ == on)
                return;

            if (on_) {
                show(*onButton_, false);
                show(*this, true);
                on_ = false;
            } else {
                show(*onButton_, true);
                show(*this, false);
                on_ = true;
            }
        }

    protected:
        void customDispose() override {
            if (onButton_)
                onButton_->dispose();

            onButton_.reset();
            Button::customDispose();
        }

    private:
        void forwardClick() {
            signalClick.dispatch(this);
            SoundConst::play(clickSound);
        }

        static void show(Button& button, bool enable) {
            button.setEnabled(enable);
            button.image()->setVisible(enable);
        }

        std::shared_ptr<Button> onButton_;
        bool on_ = false;
    };

} // namespace takeover
