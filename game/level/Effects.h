// Effects.h - timed pictures on the battlefield, animations of spells and
// buildings.
//
// A TimedEffect shows a layer object for some seconds. The level removes it
// once it is finished. What a spell does to the game is timed by the
// simulation (SpellTimer), these only show it.
#pragma once

#include "engine/raster/RasterAnimation.h"
#include "engine/raster/RasterLayer.h"
#include "game/sim/base/TypedKey.h"
#include "game/sim/level/LevelLogic.h"

#include <memory>

namespace takeover {

    /// A RasterAnimation on the battlefield.
    class RasterAnimSprite : public kiln::UpdatableObject, public kiln::ILayerObject {
    public:
        static const kiln::ColorTransform DEFAULT_SELECTED_COLOR;

        explicit RasterAnimSprite(std::shared_ptr<kiln::RasterAnimation> animation);

        [[nodiscard]] kiln::RasterAnimation& animation() { return *animation_; } ///< rasterObject
        void update(double timeElapsed) override;
        [[nodiscard]] double getX() const { return animation_->getX(); }

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        [[nodiscard]] double getY() const override { return animation_->getY(); }
        void setY(double y) override { animation_->setY(y); }
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { attached_.attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { attached_.detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return visible_; }
        void setVisible(bool visible) override { visible_ = visible; }
        [[nodiscard]] bool isHighlighted() const override { return highlighted_; }
        void setHighlighted(bool highlighted) override { highlighted_ = highlighted; }
        [[nodiscard]] bool hitTest(double x, double y, double yScale = 1) const override;

    protected:
        void customDispose() override;

    private:
        std::shared_ptr<kiln::RasterAnimation> animation_;
        kiln::ColorTransform selectedColor_;
        kiln::RenderableObjectsContainer attached_;
        bool visible_ = true;
        bool highlighted_ = false;
    };

    /// Shows a layer object for a while.
    class TimedEffect : public kiln::UpdatableObject, public ILevelObject {
    public:
        TimedEffect(std::shared_ptr<kiln::ILayerObject> object, double showTime);

        [[nodiscard]] const std::shared_ptr<kiln::ILayerObject>& layerObject() const { return object_; }
        void update(double timeElapsed) override;
        [[nodiscard]] bool isFinished() const override { return finished_; }
        [[nodiscard]] const TypedKey& getKey() const override { return key_; }
        void dispose() override { kiln::UpdatableObject::dispose(); }

    protected:
        void customDispose() override;

        std::shared_ptr<kiln::ILayerObject> object_;
        double timeLeft_;
        TypedKey key_{"vsleff"};
        bool finished_ = false;
    };

    /// An animation definition and how long it shows.
    struct AnimEffectDef {
        std::shared_ptr<kiln::RasterAnimation> anim;
        double time = 0;
    };

    /// A TimedEffect playing an animation.
    class AnimEffect : public TimedEffect {
    public:
        explicit AnimEffect(const AnimEffectDef& def);

        [[nodiscard]] RasterAnimSprite& rglAnim() { return *sprite_; }
        void update(double timeElapsed) override;

    protected:
        void customDispose() override;

        std::shared_ptr<RasterAnimSprite> sprite_;
    };

} // namespace takeover
