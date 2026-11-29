// NodeViews.h - what stands on the crossings of a battle map, as drawn on
// the battlefield, strongholds, build places and chests. Each view owns the
// simulation object it shows and observes it.
//
// Each of them keeps a picture for every look it can take (kind of
// building x owner color x intact/ruined) and draws the current one.
#pragma once

#include "engine/raster/RasterAnimation.h"
#include "engine/raster/RasterLayer.h"
#include "game/sim/level/KeyNode.h"
#include "game/sim/level/NodeContent.h"
#include "game/sim/battle/Race.h"

#include <memory>
#include <optional>
#include <vector>

namespace kiln {
    class MovieClip;
    class Sprite;
}

namespace takeover {

    class TOResManager;

    /// A building picture with its optional animation on top.
    struct BuildingViewDef {
        std::shared_ptr<kiln::RasterObject> view;
        std::shared_ptr<kiln::RasterAnimation> topAnimation;
    };

    /// One look of a building.
    class BuildingView : public kiln::UpdatableObject, public kiln::ILayerObject {
    public:
        explicit BuildingView(BuildingViewDef def);

        void update(double timeElapsed) override;
        [[nodiscard]] double getX() const { return view_->x; }
        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        [[nodiscard]] double getY() const override { return view_->y; }
        void setY(double) override {}
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { attached_.attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { attached_.detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return visible_; }
        void setVisible(bool visible) override { visible_ = visible; }
        [[nodiscard]] bool isHighlighted() const override { return highlighted_; }
        void setHighlighted(bool highlighted) override { highlighted_ = highlighted; }
        [[nodiscard]] bool hitTest(double x, double y, double yScale = 1) const override {
            return kiln::RasterSprite::hitTestRaster(*view_, x, y, yScale);
        }

    protected:
        void customDispose() override;

    private:
        std::shared_ptr<kiln::RasterObject> view_;
        std::shared_ptr<kiln::RasterAnimation> animation_;
        kiln::RenderableObjectsContainer attached_;
        bool visible_ = true;
        bool highlighted_ = false;
    };

    /// The looks of a stronghold: kind x color x intact/ruined.
    class KeyNodeView : public kiln::ILayerObject {
    public:
        KeyNodeView(TOResManager& resources, const GraphNode& node, KeyNodeType type);
        ~KeyNodeView() override;

        /// Is the marker a stronghold, of which kind and race?.
        static bool isKeyNodeMarker(const kiln::DisplayObject& marker);
        static KeyNodeType markerType(const kiln::DisplayObject& marker);
        static Race markerRace(const kiln::DisplayObject& marker);

        void update(double timeElapsed) { current().update(timeElapsed); }
        void setLocationType(int locationType) { color_ = locationType; }
        void changeType(KeyNodeType type);
        void showRuined() { state_ = 1; }
        void showActive() { state_ = 0; }
        /// Within the central disc of the building?.
        [[nodiscard]] bool isInside(double x, double y) const;
        [[nodiscard]] double getX() const { return current().getX(); }

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        [[nodiscard]] double getY() const override { return current().getY(); }
        void setY(double y) override { current().setY(y); }
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { current().attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { current().detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return current().isVisible(); }
        void setVisible(bool visible) override { current().setVisible(visible); }
        [[nodiscard]] bool isHighlighted() const override { return current().isHighlighted(); }
        void setHighlighted(bool highlighted) override { current().setHighlighted(highlighted); }
        [[nodiscard]] bool hitTest(double x, double y, double yScale = 1) const override { return current().hitTest(x, y, yScale); }

    private:
        [[nodiscard]] BuildingView& current() const {
            return *views_[static_cast<std::size_t>(kind_)][static_cast<std::size_t>(color_)][static_cast<std::size_t>(state_)];
        }

        int color_ = 0;
        int state_ = 0; ///< Intact or ruined.
        int kind_ = 0;
        std::vector<std::vector<std::vector<std::shared_ptr<BuildingView>>>> views_;
        kiln::ColorTransform selectedColor_;
    };

    /// A stronghold on the battlefield, with its health bar and the icons of
    /// the squads inside. Owns the simulation's KeyNode it shows.
    class StrongholdView : public kiln::ILayerObject, public NodeContent::Observer {
    public:
        StrongholdView(TOResManager& resources, const GraphNode& node, const Combatant& owner, KeyNodeType type);
        ~StrongholdView() override;

        [[nodiscard]] KeyNode& node() const { return *node_; }
        [[nodiscard]] const std::shared_ptr<KeyNode>& nodePtr() const { return node_; }

        /// The sprite holding the icons of the squads inside.
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& iconPlace() const { return iconPlace_; }

        /// Where the HUD points at the building.
        [[nodiscard]] const Point2D& anchor() const { return anchor_; }

        void updateIconView();

        /// Puts the icons and the health bar in `place`.
        void addViewsTo(kiln::DisplayObjectContainer& place);
        void addIcon(std::shared_ptr<kiln::DisplayObject> icon);

        /// Position of the building picture, in screen coordinates.
        [[nodiscard]] Point2D viewPosition() const;
        void setLocationType(int locationType);
        [[nodiscard]] bool isInside(double x, double y) const { return view_->isInside(x, y); }

        // /----- NODE OBSERVER -----/

        void onUpdate(double dt) override { view_->update(dt); }
        void onLevelChanged() override;
        void onHPChanged() override;
        void onRuined() override;
        void onRebuilt() override;
        void onDispose() override;

        // /----- I LAYER OBJECT -----/

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override { view_->drawTo(place, x, y, yScale, color); }
        [[nodiscard]] double getY() const override { return view_->getY(); }
        void setY(double y) override { view_->setY(y); }
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { view_->attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { view_->detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return view_->isVisible(); }
        void setVisible(bool visible) override { view_->setVisible(visible); }
        [[nodiscard]] bool isHighlighted() const override { return view_->isHighlighted(); }
        void setHighlighted(bool highlighted) override { view_->setHighlighted(highlighted); }
        [[nodiscard]] bool hitTest(double x, double y, double yScale = 1) const override { return view_->hitTest(x, y, yScale); }

    private:
        void updateHealthBar();
        void showStatus(int id);

        std::shared_ptr<KeyNode> node_;
        std::unique_ptr<KeyNodeView> view_;
        std::shared_ptr<kiln::Sprite> iconPlace_;
        std::shared_ptr<kiln::MovieClip> healthBar_;
        Point2D anchor_;
        int locationType_ = 0;
    };

    /// A place for a farm, mine or obelisk. Owns the simulation's
    /// NodeContent it shows.
    class BuildPlaceView : public kiln::ILayerObject, public NodeContent::Observer {
    public:
        BuildPlaceView(TOResManager& resources, const GraphNode& node);
        ~BuildPlaceView() override;

        [[nodiscard]] NodeContent& node() const { return *node_; }
        [[nodiscard]] const std::shared_ptr<NodeContent>& nodePtr() const { return node_; }
        [[nodiscard]] SupplyBuildingType getType() const { return node_->building; }
        [[nodiscard]] const Point2D& anchor() const { return anchor_; }
        void setLocationType(int locationType) { color_ = locationType; }

        // /----- NODE OBSERVER -----/

        void onUpdate(double dt) override { current().update(dt); }
        void onBuilt(SupplyBuildingType type) override;
        void onDispose() override;

        // /----- I LAYER OBJECT -----/

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        [[nodiscard]] double getY() const override { return current().getY(); }
        void setY(double y) override { current().setY(y); }
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { current().attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { current().detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return current().isVisible(); }
        void setVisible(bool visible) override { current().setVisible(visible); }
        [[nodiscard]] bool isHighlighted() const override { return current().isHighlighted(); }
        void setHighlighted(bool highlighted) override { current().setHighlighted(highlighted); }
        [[nodiscard]] bool hitTest(double x, double y, double yScale = 1) const override { return current().hitTest(x, y, yScale); }

    private:
        [[nodiscard]] BuildingView& current() const {
            return *views_[static_cast<std::size_t>(kind_)][static_cast<std::size_t>(color_)];
        }

        std::shared_ptr<NodeContent> node_;
        std::vector<std::vector<std::shared_ptr<BuildingView>>> views_; ///< By kind, then color.
        int kind_ = 0;
        int color_ = 0;
        kiln::ColorTransform selectedColor_;
        Point2D anchor_;
    };

    /// A chest on the battlefield. Owns the simulation's Chest it shows.
    class ChestView : public kiln::ILayerObject, public NodeContent::Observer {
    public:
        explicit ChestView(const GraphNode& node);
        ~ChestView() override;

        [[nodiscard]] Chest& chest() const { return *chest_; }
        [[nodiscard]] const std::shared_ptr<Chest>& chestPtr() const { return chest_; }

        /// The clickable area, in screen coordinates.
        [[nodiscard]] kiln::Rectangle area() const;

        void onCollected() override;

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override { sprite_->drawTo(place, x, y, yScale, color); }
        [[nodiscard]] double getY() const override { return sprite_->getY(); }
        void setY(double y) override { sprite_->setY(y); }
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { sprite_->attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { sprite_->detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return sprite_->isVisible(); }
        void setVisible(bool visible) override { sprite_->setVisible(visible); }
        [[nodiscard]] bool isHighlighted() const override { return sprite_->isHighlighted(); }
        void setHighlighted(bool highlighted) override { sprite_->setHighlighted(highlighted); }
        [[nodiscard]] bool hitTest(double x, double y, double yScale = 1) const override { return sprite_->hitTest(x, y, yScale); }

    private:
        std::shared_ptr<Chest> chest_;
        std::shared_ptr<kiln::RasterSprite> sprite_;
    };

} // namespace takeover
