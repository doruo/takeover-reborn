// GameScreen.h - base of the menu and battle screens.
//
// A screen is a GameState whose view is a library clip. Building one runs
// three steps that subclasses extend: initVisualBlock (create the clip),
// the input devices, initButtonsBlock (wire the clip's buttons). Every
// button reports its id through signalButton.
//
// C++ note: AS3 constructors call virtual methods freely. C++ ones can't
// (the subclass isn't built yet). So subclass constructors call initScreen()
// as their last statement, which is what the AS3 code did too.
#pragma once

#include "engine/input/KeyboardDevice.h"
#include "engine/input/MouseDevice.h"
#include "game/StateManager.h"
#include "game/gui/Button.h"
#include "game/gui/ScreenDefs.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace takeover {

    class MediaSwitchers;

    class GameScreen : public GameState {
    public:
        GameScreen() = default;
        ~GameScreen() override;

        /// The id of the button clicked.
        kiln::Signal<int> signalButton;

        [[nodiscard]] kiln::Sprite* image() const { return image_.get(); }
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& imagePtr() const { return image_; }

        void update(double timeElapsed) override;

    protected:
        GameScreen& initScreen(std::shared_ptr<ScreenDef> def);

        void customDispose() override;

        virtual void initVisualBlock();
        virtual void disposeVisualBlock();
        virtual void initButtonsBlock() {}
        virtual void disposeButtonsBlock();
        void initDevices();
        void disposeDevices();
        void updateDevices(double timeElapsed);

        /// Per-frame work of the screen.
        virtual void updateScreen(double /*timeElapsed*/) {}

        [[nodiscard]] kiln::MouseDevice* mouse() const { return mouse_.get(); }
        [[nodiscard]] kiln::KeyboardDevice* keyboard() const { return keyboard_.get(); }

        /// A button on a child clip of the view, reporting `id`.
        Button* addButton(kiln::MovieClip* clip, std::optional<std::string> caption, int id);
        Button* addButton(std::string_view childName, std::optional<std::string> caption, int id);
        virtual void onButtonClick(Button* button);
        void sendButton(int id) { signalButton.dispatch(id); }

        /// The view's child clip by instance name.
        [[nodiscard]] kiln::MovieClip* clip(std::string_view name) const;

        std::shared_ptr<ScreenDef> def_;
        std::shared_ptr<kiln::Sprite> image_;
        std::shared_ptr<MediaSwitchers> mediaSwitchers_;
        std::vector<std::shared_ptr<Button>> buttons_;

    private:
        std::shared_ptr<kiln::KeyboardDevice> keyboard_;
        std::shared_ptr<kiln::MouseDevice> mouse_;
    };

    /// Shared pointer to a clip found in a view: Button needs ownership.
    std::shared_ptr<kiln::MovieClip> sharedClip(kiln::DisplayObject* clip);

} // namespace takeover
