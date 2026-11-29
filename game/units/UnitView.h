// UnitView.h - a soldier on the battlefield.
//
// The simulation's Unit decides what the soldier does, and its UnitView
// shows it. It picks the animation (walk, attack, die) facing one of four
// directions, tints poisoned or frozen soldiers, and draws missiles in
// flight (arrows as lines, bullets and catapult stones as pictures). The
// view owns its unit, so a corpse can stay on the ground after its squad.
#pragma once

#include "engine/core/Signal.h"
#include "engine/raster/RasterAnimation.h"
#include "engine/raster/RasterLayer.h"
#include "game/sim/base/Flags.h"
#include "game/sim/units/Unit.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace kiln {
    class ResourceManager;
}

namespace takeover {


    /// The animations of a unit in its 4 directions.
    class Unit3DAnimation : public kiln::UpdatableObject, public kiln::IRasterDrawable {
    public:
        Unit3DAnimation(kiln::ResourceManager& resources, const std::string& unitId, const kiln::INameModifier& directions,
                        const kiln::INameModifier& phases);

        [[nodiscard]] kiln::RasterAnimation& current() { return *current_; }
        [[nodiscard]] int direction() const { return direction_; }    
        [[nodiscard]] int phase() const { return phase_; }            
        [[nodiscard]] int phaseCount() const { return phaseCount_; }  
        void setSpeedFactor(double factor);                          

        /// Plays `phase` facing `direction`.
        void show(int phase, int direction, int repeatCount = -1);

        /// Turns, keeping the phase and its progress.
        void turn(int direction);
        void setPhase(int phase) { show(phase, direction_); }
        [[nodiscard]] bool isRunning() const { return current_->running(); }
        void setRunning(bool running) { current_->setRunning(running); }

        double getX() const { return current_->getX(); }
        double getY() const { return current_->getY(); }
        void setX(double x) { current_->setX(x); }
        void setY(double y) { current_->setY(y); }

        void update(double timeElapsed) override;
        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override {
            current_->drawTo(place, x, y, yScale, color);
        }

    protected:
        void customDispose() override { current_ = nullptr; }

    private:
        void play(kiln::RasterAnimation& animation, int repeatCount = -1, double startTime = 0);

        std::vector<std::shared_ptr<kiln::UnitAnimation>> directions_;
        kiln::RasterAnimation* current_ = nullptr;
        int direction_ = 0;
        int phase_ = 0;
        int phaseCount_ = 0;
        double speed_ = 1;
    };

    class UnitView : public kiln::ILayerObject, public Unit::Observer {
    public:
        static constexpr int ANIM_FALL_DOWN = 0;
        static constexpr int ANIM_FALL_DOWN_FINISH = 1;
        static constexpr int ANIM_ATTACK = 2;
        static const kiln::ColorTransform COLOR_POISON;
        static const kiln::ColorTransform COLOR_FREEZE;

        /// Shows `unit`, which must be initialised right after (its first
        /// animation is chosen during init). Then call connect().
        UnitView(std::shared_ptr<Unit> unit, kiln::ResourceManager& resources, const std::string& unitId,
                 const kiln::INameModifier& phases);
        ~UnitView() override;

        /// Follows the unit's effects, once it is initialised.
        void connect();

        [[nodiscard]] Unit& unit() const { return *unit_; }

        kiln::Signal<UnitView*, int> signalAnim; ///< ANIM_ events.

        /// Hidden under a building.
        bool hidden = false;

        [[nodiscard]] kiln::RenderableObjectsContainer& attachments() { return attached_; }
        void stopAnimation() { animation_->setRunning(false); }

        // /----- UNIT OBSERVER -----/

        void onFrame(double dt) override;
        void onStand() override;
        void onGo() override;
        void onSpeedChanged() override;
        void onSpecial() override;
        void onFallDown() override;
        void onBuried() override { visible_ = false; }
        void onTurn(int facing) override { animation_->turn(facing); }
        void onAttack(int attack, double seconds) override;
        void onStrike() override;
        void onShot() override;
        void onMissileHit() override;
        void onDispose() override { signalAnim.dispose(); }

        // /----- I LAYER OBJECT -----/

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        [[nodiscard]] double getY() const override { return unit_->getY(); }
        void setY(double) override {} ///< Units are placed by the simulation.
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { attached_.attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { attached_.detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return visible_; }
        void setVisible(bool visible) override;
        [[nodiscard]] bool isHighlighted() const override { return highlighted_; }
        void setHighlighted(bool highlighted) override { highlighted_ = highlighted; }
        [[nodiscard]] bool hitTest(double, double, double = 1) const override { return false; }

    private:
        [[nodiscard]] bool isLyingDead() const;
        void onFallDownFinished(kiln::Tween* tween);

        /// Bresenham line.
        static void drawLine(kiln::BitmapData& place, int x1, int y1, int x2, int y2, std::uint32_t color = 0xFF000000);

        /// Height of an arc missile.
        [[nodiscard]] double arcHeight(double time) const;
        void onEffectAdded(int, BaseObject*, const std::any& data);  
        void onEffectRemoved(int, BaseObject*, const std::any& data);
        [[nodiscard]] const kiln::ColorTransform* tintFor(const kiln::ColorTransform* color) const;
        void drawCatapultStone(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color);
        void drawBullet(kiln::BitmapData& place, double x, double y, const std::string& className, double yScale,
                        const kiln::ColorTransform* color);
        void drawArrow(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color);

        std::shared_ptr<Unit> unit_;
        kiln::ResourceManager* resources_;
        std::shared_ptr<Unit3DAnimation> animation_;
        double healthBarWidth_ = 10;
        double healthBarHeight_ = 1;
        double healthBarOffset_ = -20;
        std::optional<Point2D> prevArrowPos1_, prevArrowPos2_;
        kiln::RenderableObjectsContainer attached_;
        bool visible_ = true;
        bool highlighted_ = false;
        BitSet magicMarks_;                          ///< Poisoned, frozen.
        std::shared_ptr<kiln::RasterObject> missilePicture_;
    };

} // namespace takeover
