// HintWindow.h - tooltip windows.
//
// A hint is a library clip with a "background" and a "text" field. The text
// field auto-sizes, the background is stretched around it with a margin,
// and the window docks to a side of a target rectangle, flipping to the
// other side when it would leave the allowed bounds.
#pragma once

#include "engine/display/MovieClip.h"
#include "engine/display/TextField.h"
#include "engine/core/Disposable.h"

#include <memory>
#include <string>
#include <vector>

namespace takeover {

    /// Which side of the target the hint goes.
    enum class DockSide { Left, Right, Top, Bottom };

    /// How it lines up along that side.
    enum class DockAlign { LeftTop, Center, RightBottom };

    DockSide opposite(DockSide side);

    class HintWindow {
    public:
        explicit HintWindow(std::shared_ptr<kiln::Sprite> window, std::string_view backgroundName = "background",
                            std::string_view textName = "text");
        virtual ~HintWindow() = default;

        [[nodiscard]] kiln::Sprite* image() const { return image_.get(); }
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& imagePtr() const { return image_; }
        [[nodiscard]] kiln::TextField* text() const { return text_; }
        [[nodiscard]] kiln::DisplayObject* background() const { return background_; }

        /// With auto width the text field grows with its content. Otherwise it
        /// keeps its authored width and wraps.
        [[nodiscard]] bool autoWidth() const { return autoWidth_; }
        void setAutoWidth(bool value);

        void setMargins(double horizontal, double vertical);
        void setText(const std::string& html);
        void setBounds(const kiln::Rectangle& bounds);

        /// Shows the hint docked to `target`.
        void show(const kiln::Rectangle& target, DockSide side, DockAlign align, double margin);
        void hide();

    protected:
        void resize();
        void place();
        void dock(kiln::Point& position, DockSide side) const;
        [[nodiscard]] bool isOutOfBounds(DockSide side) const;
        void align(kiln::Point& position, DockAlign alignment) const;

        std::shared_ptr<kiln::Sprite> image_;
        kiln::DisplayObject* background_ = nullptr;
        kiln::TextField* text_ = nullptr;
        double authoredTextWidth_ = 0;
        bool autoWidth_ = true;
        double marginX_ = 0, marginY_ = 0;
        kiln::Rectangle bounds_;
        kiln::Rectangle target_;
        DockSide side_ = DockSide::Bottom;
        DockAlign align_ = DockAlign::LeftTop;
        double targetMargin_ = 0;
    };

    /// The hint used by the game: bounded to the stage, docked below its
    /// target by default.
    class HintWindow2 : public HintWindow {
    public:
        explicit HintWindow2(std::shared_ptr<kiln::MovieClip> hint);

        DockSide dockSide = DockSide::Bottom;
        DockAlign dockAlign = DockAlign::LeftTop;
        double margin = 5;

        void showAt(const kiln::Rectangle& target) { show(target, dockSide, dockAlign, margin); }
        void dispose();
    };

    /// A sprite on top of everything that shows one hint at a time.
    class HintLayer : public kiln::Disposable {
    public:
        HintLayer();

        [[nodiscard]] kiln::Sprite* image() const { return image_.get(); }
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& imagePtr() const { return image_; }

        [[nodiscard]] HintWindow2* getHintWindow(int id) const { return windows_[static_cast<std::size_t>(id)].get(); }
        int addHintWindow(std::shared_ptr<HintWindow2> window);

        void showHintAtObject(kiln::DisplayObject* target, int hintId);
        void showWindowAtObject(kiln::DisplayObject* target, HintWindow2* window);
        void showHintAtRect(const kiln::Rectangle& rect, int hintId);
        void showHintWindowAtRect(const kiln::Rectangle& rect, HintWindow2* window);
        void hideHint();

    protected:
        void customDispose() override;

    private:
        std::vector<std::shared_ptr<HintWindow2>> windows_;
        std::shared_ptr<kiln::Sprite> image_;
    };

} // namespace takeover
