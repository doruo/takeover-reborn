// LevelLand.h - the ground of a battle map.
//
// A map clip ("Level3Class") has, per location (a stronghold and its
// surroundings), an area, roads and objects (trees, houses...), each with
// one frame per owner color. The ground (areas and roads) is drawn once
// into a bitmap, redrawn when a location changes hands. The objects are
// raster objects of the battlefield layer, so that soldiers walk behind
// them.
#pragma once

#include "engine/raster/RasterLayer.h"

#include <string>
#include <vector>

namespace kiln {
    class Bitmap;
    class DisplayObject;
    class Sprite;
}

namespace takeover {

    /// What a LevelLand is made from.
    struct LevelLandDef {
        double width = 800;
        double height = 600;
        std::string mapClass;               ///< The map clip.
        std::vector<int> locationViews;     ///< Color frame of each location.
    };

    /// A map object of one location, in each owner color.
    class LevelLandObject : public kiln::Disposable, public kiln::ILayerObject {
    public:
        explicit LevelLandObject(int maxObjectIndex = 4);

        [[nodiscard]] const std::vector<std::shared_ptr<kiln::RasterObject>>& objects() const { return objects_; }
        [[nodiscard]] int currentIndex() const { return index_; }
        /// Shows the picture of `index`, rendering `source` for it the first time.
        void setView(int index, kiln::DisplayObject* source = nullptr);

        void drawTo(kiln::BitmapData& place, double x = 0, double y = 0, double yScale = 1,
                    const kiln::ColorTransform* color = nullptr) override;
        [[nodiscard]] double getX() const { return objects_[static_cast<std::size_t>(index_)]->x; }
        [[nodiscard]] double getY() const override { return objects_[static_cast<std::size_t>(index_)]->y; }
        void setY(double) override {}
        void attach(std::shared_ptr<kiln::IRasterDrawable> drawable, bool above = true) override { attached_.attach(std::move(drawable), above); }
        void detach(const kiln::IRasterDrawable* drawable) override { attached_.detach(drawable); }
        [[nodiscard]] bool isVisible() const override { return visible_; }
        void setVisible(bool visible) override { visible_ = visible; }
        [[nodiscard]] bool isHighlighted() const override { return highlighted_; }
        void setHighlighted(bool highlighted) override { highlighted_ = highlighted; }
        [[nodiscard]] bool hitTest(double, double, double = 1) const override { return false; }

    protected:
        void customDispose() override;

    private:
        static constexpr double TRANSFORM_Y = 0.5;
        std::vector<std::shared_ptr<kiln::RasterObject>> objects_;
        int index_ = 0;
        kiln::RenderableObjectsContainer attached_;
        bool visible_ = true;
        bool highlighted_ = false;
    };

    class LevelLand : public kiln::Disposable {
    public:
        LevelLand() = default;
        LevelLand& init(LevelLandDef def);

        /// The ground picture.
        [[nodiscard]] const std::shared_ptr<kiln::Bitmap>& groundBitmap() const { return groundBitmap_; }
        /// Objects by location.
        [[nodiscard]] const std::vector<std::vector<std::shared_ptr<LevelLandObject>>>& allObjectsMatrix() const { return objects_; }
        [[nodiscard]] const LevelLandDef& def() const { return def_; }
        void setLocationView(int location, int view) {
            if (location >= static_cast<int>(def_.locationViews.size()))
                def_.locationViews.resize(static_cast<std::size_t>(location) + 1, 0);

            def_.locationViews[static_cast<std::size_t>(location)] = view;
        }

        /// The color of a location, 0 for a location without a stronghold (an
        /// undefined array entry in the original).
        [[nodiscard]] int locationView(int location) const {
            if (location < 0 || location >= static_cast<int>(def_.locationViews.size()))
                return 0;

            return def_.locationViews[static_cast<std::size_t>(location)];
        }

        /// Redraws the ground and switches the objects to the current colors.
        void redraw();

    protected:
        void customDispose() override;

    private:
        void showLocation(kiln::Sprite& map, int location, int view);

        std::shared_ptr<kiln::BitmapData> ground_;
        std::shared_ptr<kiln::Bitmap> groundBitmap_;
        std::vector<std::vector<std::shared_ptr<LevelLandObject>>> objects_;
        LevelLandDef def_;
    };

} // namespace takeover
