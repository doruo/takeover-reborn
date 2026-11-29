#include "game/level/NodeViews.h"

#include "engine/assets/Symbols.h"
#include "game/level/Level.h"
#include "game/media/SoundConst.h"
#include "game/resources/TOResManager.h"
#include "game/sim/battle/Combatant.h"

#include "engine/display/MovieClip.h"
#include "engine/display/TextField.h"

#include <algorithm>
#include <cmath>

namespace takeover {

    namespace {

        /// A building picture: library class, optional animation on top, and the
        /// delay before the animation starts.
        struct Look {
            const char* picture;
            const char* animation;
            double delay;
        };

        BuildingViewDef makeView(TOResManager& resources, const Look& look, const Point2D& pos) {
            BuildingViewDef def;
            def.view = resources.createRasterObject(look.picture, pos.x, pos.y);

            if (look.animation != nullptr)
                def.topAnimation = std::make_shared<kiln::RasterAnimation>(resources.getCachedData(look.animation),
                                                                     resources.animTransitions(look.animation)[0], 0, 0, look.delay);
            return def;
        }

    } // namespace

    // /----- BUILDING VIEW -----/

    BuildingView::BuildingView(BuildingViewDef def) : view_(std::move(def.view)), animation_(std::move(def.topAnimation)) {
        if (animation_)
            attached_.attach(animation_, true);
    }

    void BuildingView::update(double timeElapsed) {
        if (animation_)
            animation_->update(timeElapsed);

        kiln::UpdatableObject::update(timeElapsed);
    }

    void BuildingView::drawTo(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color) {
        if (!visible_)
            return;

        attached_.drawBelow(place, x + getX(), y + getY(), yScale, color);
        view_->drawTo(place, x, y, yScale, color);
        attached_.drawAbove(place, x + getX(), y + getY(), yScale, color);
    }

    void BuildingView::customDispose() {
        attached_.clear();

        if (animation_)
            animation_->dispose();

        animation_.reset();

        if (view_)
            view_->dispose();

        view_.reset();
        kiln::UpdatableObject::customDispose();
    }

    // /----- KEY NODE VIEW -----/

    namespace {

        // [kind: castle, tower, town, camp][color: red, green, blue, purple][intact, ruined]
        const Look KEY_NODE_LOOKS[4][4][2] = {
            {{{"CastleRedClass", "CastleRedAnimClass", 6}, {"CastleRedRazeClass", "CastleRedRazeAnimClass", 0}},
             {{"CastleGreenClass", "CastleGreenAnimClass", 0}, {"CastleGreenRazeClass", "CastleGreenRazeAnimClass", 0}},
             {{"CastleBlueClass", "CastleBlueAnimClass", 6}, {"CastleBlueRazeClass", "CastleBlueRazeAnimClass", 0}},
             {{"CastlePurpleClass", "CastlePurpleAnimClass", 6}, {"CastlePurpleRazeClass", "CastlePurpleRazeAnimClass", 0}}},
            {{{"MageTowerRedClass", nullptr, 0}, {"MageTowerRedRazedClass", nullptr, 0}},
             {{"MageTowerGreenClass", nullptr, 0}, {"MageTowerGreenRazedClass", nullptr, 0}},
             {{"MageTowerBlueClass", nullptr, 0}, {"MageTowerBlueRazedClass", nullptr, 0}},
             {{"MageTowerPurpleClass", nullptr, 0}, {"MageTowerPurpleRazedClass", nullptr, 0}}},
            {{{"TownRedClass", "TownRedAnimClass", 4}, {"TownRedRazeClass", "TownRedRazeAnimClass", 0}},
             {{"TownGreenClass", "TownGreenAnimClass", 0}, {"TownGreenRazeClass", "TownGreenRazeAnimClass", 0}},
             {{"TownBlueClass", "TownBlueAnimClass", 6}, {"TownBlueRazeClass", "TownBlueRazeAnimClass", 0}},
             {{"TownPurpleClass", "TownPurpleAnimClass", 6}, {"TownPurpleRazeClass", nullptr, 0}}},
            {{{"WarcampRedClass", nullptr, 0}, {"WarcampRedRazeClass", nullptr, 0}},
             {{"WarcampGreenClass", nullptr, 0}, {"WarcampGreenRazeClass", nullptr, 0}},
             {{"WarcampBlueClass", nullptr, 0}, {"WarcampBlueRazeClass", nullptr, 0}},
             {{"WarcampPurpleClass", nullptr, 0}, {"WarcampPurpleRazeClass", nullptr, 0}}},
        };

        constexpr double INNER_RAD = 40;
        constexpr double INNER_RAD2 = INNER_RAD * INNER_RAD;

        // Stronghold markers of the map clips, by kind and race.
        struct Marker {
            const char* className;
            KeyNodeType type;
            Race race;
        };

        const Marker MARKERS[] = {
            {"NodeCastleRedClass", KeyNodeType::Castle, Race::TheKhaganate},
            {"NodeCastleGreenClass", KeyNodeType::Castle, Race::Westaria},
            {"NodeCastleBlueClass", KeyNodeType::Castle, Race::TheCult},
            {"NodeCastlePurpleClass", KeyNodeType::Castle, Race::TheEmpire},
            {"NodeTownRedClass", KeyNodeType::Town, Race::TheKhaganate},
            {"NodeTownGreenClass", KeyNodeType::Town, Race::Westaria},
            {"NodeTownBlueClass", KeyNodeType::Town, Race::TheCult},
            {"NodeTownPurpleClass", KeyNodeType::Town, Race::TheEmpire},
            {"NodeCampRedClass", KeyNodeType::Camp, Race::TheKhaganate},
            {"NodeCampGreenClass", KeyNodeType::Camp, Race::Westaria},
            {"NodeCampBlueClass", KeyNodeType::Camp, Race::TheCult},
            {"NodeCampPurpleClass", KeyNodeType::Camp, Race::TheEmpire},
            {"NodeMageTowerRedClass", KeyNodeType::MagicTower, Race::TheKhaganate},
            {"NodeMageTowerGreenClass", KeyNodeType::MagicTower, Race::Westaria},
            {"NodeMageTowerBlueClass", KeyNodeType::MagicTower, Race::TheCult},
            {"NodeMageTowerPurpleClass", KeyNodeType::MagicTower, Race::TheEmpire},
        };

        const Marker* findMarker(const kiln::DisplayObject& marker) {
            for (const Marker& m : MARKERS)
                if (kiln::symbols::isInstance(marker, m.className))
                    return &m;
            return nullptr;
        }

    } // namespace

    KeyNodeView::KeyNodeView(TOResManager& resources, const GraphNode& node, KeyNodeType type)
        : selectedColor_(kiln::RasterSprite::DEFAULT_SELECTED_COLOR) {
        views_.resize(4);

        for (int kind = 0; kind < 4; ++kind) {
            views_[kind].resize(4);

            for (int color = 0; color < 4; ++color)
                for (int state = 0; state < 2; ++state)
                    views_[kind][color].push_back(
                        std::make_shared<BuildingView>(makeView(resources, KEY_NODE_LOOKS[kind][color][state], node.pos)));
        }

        changeType(type);
    }

    KeyNodeView::~KeyNodeView() {
        for (auto& kind : views_)
            for (auto& color : kind)
                for (auto& view : color)
                    view->dispose();
    }

    bool KeyNodeView::isKeyNodeMarker(const kiln::DisplayObject& marker) { return findMarker(marker) != nullptr; }

    KeyNodeType KeyNodeView::markerType(const kiln::DisplayObject& marker) {
        const Marker* m = findMarker(marker);
        return m != nullptr ? m->type : KeyNodeType::Town;
    }

    Race KeyNodeView::markerRace(const kiln::DisplayObject& marker) {
        const Marker* m = findMarker(marker);
        return m != nullptr ? m->race : Race::TheEmpire;
    }

    void KeyNodeView::changeType(KeyNodeType type) {
        switch (type) {
        case KeyNodeType::Castle: kind_ = 0; break;
        case KeyNodeType::MagicTower: kind_ = 1; break;
        case KeyNodeType::Town: kind_ = 2; break;
        case KeyNodeType::Camp: kind_ = 3; break;
        }
    }

    bool KeyNodeView::isInside(double x, double y) const {
        const double dx = x - current().getX(), dy = y - current().getY();
        return dx * dx + dy * dy < INNER_RAD2;
    }

    void KeyNodeView::drawTo(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color) {
        if (isHighlighted())
            color = &selectedColor_;

        current().drawTo(place, x, y, yScale, color);
    }

    // /----- STRONGHOLD VIEW -----/

    StrongholdView::StrongholdView(TOResManager& resources, const GraphNode& node, const Combatant& owner, KeyNodeType type)
        : node_(std::make_shared<KeyNode>(std::make_shared<NodeContentKey>(), node.description, owner, type, node.pos.getCopy())),
          view_(std::make_unique<KeyNodeView>(resources, node, type)), iconPlace_(std::make_shared<kiln::Sprite>()),
          healthBar_(kiln::symbols::create("KeyNodeHealthBarClass")), anchor_(node.pos.getCopy()) {
        anchor_.y /= Level::Y_KOEFF;

        switch (type) {
        case KeyNodeType::MagicTower: anchor_.y -= 35; break;
        case KeyNodeType::Castle: anchor_.y -= 20; break;
        case KeyNodeType::Town: anchor_.y -= 10; break;
        default: break;
        }

        healthBar_->setX(anchor_.x);
        healthBar_->setY(anchor_.y - 60);
        updateHealthBar();
        node_->setObserver(this);
        node_->setLevel(node_->getLevel());
    }

    StrongholdView::~StrongholdView() { node_->setObserver(nullptr); }

    void StrongholdView::onDispose() {
        if (iconPlace_ && iconPlace_->parent() != nullptr)
            iconPlace_->parent()->removeChild(iconPlace_.get());

        iconPlace_.reset();
    }

    void StrongholdView::onLevelChanged() {
        if (auto* star = kiln::symbols::child(*healthBar_, "mcStarIcon"))
            star->gotoAndStop(3 - node_->getLevel());
    }

    void StrongholdView::updateIconView() {
        const int count = iconPlace_->numChildren();
        double gap = 4;
        double iconsWidth = count * 30 + gap * (count - 1);
        if (iconsWidth > 120) {
            iconsWidth = 120;
            gap = (iconsWidth - count * 30) / (count - 1);
        }

        int x = static_cast<int>(anchor_.x - iconsWidth / 2 + 30.0 / 2);
        const int y = static_cast<int>(anchor_.y - 85);

        for (int i = 0; i < count; ++i) {
            kiln::DisplayObject* icon = iconPlace_->getChildAt(i);
            icon->setX(x);
            icon->setY(y);
            x = static_cast<int>(x + 30 + gap);
        }
    }

    void StrongholdView::addViewsTo(kiln::DisplayObjectContainer& place) {
        place.addChild(iconPlace_);
        place.addChild(healthBar_);
    }

    void StrongholdView::addIcon(std::shared_ptr<kiln::DisplayObject> icon) {
        iconPlace_->addChild(std::move(icon));
        updateIconView();
    }

    Point2D StrongholdView::viewPosition() const { return {view_->getX(), view_->getY() / Level::Y_KOEFF}; }

    void StrongholdView::setLocationType(int locationType) {
        view_->setLocationType(locationType);

        if (auto* color = kiln::symbols::child(*healthBar_, "mcColor"))
            color->gotoAndStop(locationType + 1);

        locationType_ = locationType;
        updateHealthBar();
    }

    void StrongholdView::onHPChanged() { updateHealthBar(); }

    void StrongholdView::updateHealthBar() {
        const int hp = node_->getHP(), maxHP = node_->getMaxHP();
        healthBar_->gotoAndStop(static_cast<int>(std::floor(static_cast<double>(healthBar_->totalFrames() - 1) * hp / maxHP)) + 1);

        if (hp <= 0)
            showStatus(2);
        else if (hp == maxHP || node_->isActive())
            showStatus(1);
        else if (node_->isRebuilding())
            showStatus(2);

        if (auto* text = kiln::symbols::find<kiln::TextField>(*healthBar_, "mcStatusIcon.txtStatus"))
            text->setText(std::to_string(static_cast<int>(std::ceil(hp / 100.0))));
    }

    void StrongholdView::showStatus(int id) {
        auto* status = kiln::symbols::child(*healthBar_, "mcStatusIcon");
        if (status == nullptr)
            return;

        status->gotoAndStop(id);

        if (id == 1) {
            if (auto* shield = kiln::symbols::child(*status, "mcShield"))
                shield->gotoAndStop(locationType_ + 1);
        } else if (id == 2) {
            if (auto* rebuild = kiln::symbols::child(*status, "mcRebuild"))
                rebuild->gotoAndStop(locationType_ + 1);
        }
    }

    void StrongholdView::onRebuilt() {
        view_->showActive();
        updateHealthBar();
    }

    void StrongholdView::onRuined() {
        view_->showRuined();
        SoundConst::play(SoundId::DESTRUCTION_STRONGHOLD);
    }

    // /----- BUILD PLACE -----/

    namespace {

        // [kind: empty, village, mine, obelisk][color: red, green, blue, purple]
        const Look BUILD_PLACE_LOOKS[4][4] = {
            {{"BuildHereTopClass", nullptr, 0}, {"BuildHereTopClass", nullptr, 0}, {"BuildHereTopClass", nullptr, 0},
             {"BuildHereTopClass", nullptr, 0}},
            {{"VillageRedClass", "VillageRedAnimClass", 0}, {"VillageGreenClass", "VillageGreenAnimClass", 1},
             {"VillageBlueClass", "VillageBlueAnimClass", 0}, {"VillagePurpleClass", "VillagePurpleAnimClass", 2.5}},
            {{"MineRedClass", "MineRedAnimClass", 0}, {"MineGreenClass", "MineGreenAnimClass", 0.5},
             {"MineBlueClass", "MineBlueAnimClass", 0}, {"MinePurpleClass", "MinePurpleAnimClass", 0}},
            {{"ObeliskRedClass", "ObeliskRedAnimClass", 1}, {"ObeliskGreenClass", "ObeliskGreenAnimClass", 1},
             {"ObeliskBlueClass", "ObeliskBlueAnimClass", 1}, {"ObeliskPurpleClass", "ObeliskPurpleAnimClass", 1}},
        };

    } // namespace

    BuildPlaceView::BuildPlaceView(TOResManager& resources, const GraphNode& node)
        : node_(std::make_shared<NodeContent>(std::make_shared<NodeContentKey>(), node.description)),
          selectedColor_(kiln::RasterSprite::DEFAULT_SELECTED_COLOR) {
        views_.resize(4);

        for (int kind = 0; kind < 4; ++kind)
            for (int color = 0; color < 4; ++color)
                views_[kind].push_back(std::make_shared<BuildingView>(makeView(resources, BUILD_PLACE_LOOKS[kind][color], node.pos)));

        node_->setObserver(this);
        node_->initBySupplyBuilding(SupplyBuildingType::Empty, nullptr);
    }

    BuildPlaceView::~BuildPlaceView() { node_->setObserver(nullptr); }

    void BuildPlaceView::onDispose() {
        for (auto& kind : views_)
            for (auto& view : kind)
                view->dispose();
    }

    void BuildPlaceView::drawTo(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color) {
        if (isHighlighted())
            color = &selectedColor_;

        current().drawTo(place, x, y, yScale, color);
    }

    void BuildPlaceView::onBuilt(SupplyBuildingType type) {
        anchor_ = Point2D(current().getX(), current().getY() / Level::Y_KOEFF);
        anchor_.y -= 11;
        anchor_.x -= 5;
        kind_ = static_cast<int>(type);
    }

    // /----- CHEST VIEW -----/

    ChestView::ChestView(const GraphNode& node)
        : chest_(std::make_shared<Chest>(std::make_shared<NodeContentKey>(), node.description)) {
        std::shared_ptr<kiln::MovieClip> clip = kiln::symbols::create("ChestClass");
        sprite_ = std::make_shared<kiln::RasterSprite>(kiln::RasterObject::fromDisplayObject(*clip, node.pos.x, node.pos.y));
        chest_->setObserver(this);
    }

    ChestView::~ChestView() { chest_->setObserver(nullptr); }

    void ChestView::onCollected() {
        kiln::DeadObject::kill(*this);
        SoundConst::play(SoundId::CHEST_OPEN);
        SoundConst::play(SoundId::CHEST_GOLD);
    }

    kiln::Rectangle ChestView::area() const {
        return {sprite_->getX() - 15, sprite_->getY() / Level::Y_KOEFF - 25, 35, 35};
    }

} // namespace takeover
