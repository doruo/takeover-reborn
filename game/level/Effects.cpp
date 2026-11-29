#include "game/level/Effects.h"


namespace takeover {

    // /----- RASTER ANIM SPRITE -----/

    const kiln::ColorTransform RasterAnimSprite::DEFAULT_SELECTED_COLOR{0.1f, 0.6f, 0.1f, 1, 0, 110, 0, 0};

    RasterAnimSprite::RasterAnimSprite(std::shared_ptr<kiln::RasterAnimation> animation)
        : animation_(std::move(animation)), selectedColor_(DEFAULT_SELECTED_COLOR) {}

    void RasterAnimSprite::update(double timeElapsed) {
        animation_->update(timeElapsed);
        kiln::UpdatableObject::update(timeElapsed);
    }

    void RasterAnimSprite::drawTo(kiln::BitmapData& place, double x, double y, double yScale,
                                  const kiln::ColorTransform* color) {
        if (!visible_)
            return;

        if (highlighted_)
            color = &selectedColor_;

        attached_.drawBelow(place, x + getX(), y + getY(), yScale, color);
        animation_->drawTo(place, x, y, yScale, color);
        attached_.drawAbove(place, x + getX(), y + getY(), yScale, color);
    }

    bool RasterAnimSprite::hitTest(double x, double y, double yScale) const {
        return kiln::RasterSprite::hitTestRaster(animation_->rasterObject(), x, y, yScale);
    }

    void RasterAnimSprite::customDispose() {
        attached_.clear();

        if (animation_)
            animation_->dispose();

        kiln::UpdatableObject::customDispose();
    }

    // /----- TIMED EFFECT -----/

    TimedEffect::TimedEffect(std::shared_ptr<kiln::ILayerObject> object, double showTime)
        : object_(std::move(object)), timeLeft_(showTime) {}

    void TimedEffect::update(double timeElapsed) {
        kiln::UpdatableObject::update(timeElapsed);
        object_->setHighlighted(false);

        if (timeLeft_ < 0)
            finished_ = true;

        timeLeft_ -= timeElapsed;
    }

    void TimedEffect::customDispose() {
        kiln::DeadObject::kill(*object_);
        kiln::UpdatableObject::customDispose();
    }

    // /----- ANIM EFFECT -----/

    AnimEffect::AnimEffect(const AnimEffectDef& def)
        : TimedEffect(std::make_shared<RasterAnimSprite>(def.anim), def.time) {
        sprite_ = std::static_pointer_cast<RasterAnimSprite>(object_);
    }

    void AnimEffect::update(double timeElapsed) {
        sprite_->update(timeElapsed);
        TimedEffect::update(timeElapsed);
    }

    void AnimEffect::customDispose() { TimedEffect::customDispose(); }

} // namespace takeover
