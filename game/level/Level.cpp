#include "game/level/Level.h"

#include "engine/assets/Symbols.h"
#include "engine/core/As3.h"
#include "engine/core/Trash.h"
#include "engine/display/MovieClip.h"
#include "engine/display/Shape.h"
#include "engine/display/Stage.h"
#include "engine/input/MouseDevice.h"
#include "engine/platform/Mouse.h"
#include "engine/raster/ResourceManager.h"
#include "game/gui/HintWindow.h"
#include "game/hud/GamePanel.h"
#include "game/media/SoundConst.h"
#include "game/resources/TOResManager.h"
#include "game/sim/abilities/Abilities.h"
#include "game/sim/abilities/AbilityEffects.h"
#include "game/sim/base/ClipTimes.h"
#include "game/sim/battle/ArmyStat.h"
#include "game/sim/spells/SpellInfo.h"
#include "game/sim/units/Unit.h"

#include <cmath>
#include <map>

namespace takeover {


    // /----- STATIC HELPERS -----/

    Point2D Level::getPosition(const kiln::DisplayObject& marker) {
        const kiln::Point p = marker.localToGlobal({0, 0});
        return {p.x, p.y * Y_KOEFF};
    }

    std::vector<Point2D> Level::resamplePath(const std::vector<Point2D>& points, double distance) {
        std::vector<Point2D> result;
        Point2D p = points[0];
        Point2D current = p;
        double d = 0, carried = 0;
        result.push_back(p);

        for (std::size_t i = 1; i < points.size(); ++i) {
            const Point2D next = points[i];
            d = current.getDistanceTo(next);
            while (d >= distance - carried) {
                // flash.geom.Point.interpolate(current, next, f) = next + (current - next) * f
                const double f = (d - distance + carried) / d;
                current = Point2D(next.x + (current.x - next.x) * f, next.y + (current.y - next.y) * f);
                d = current.getDistanceTo(next);
                result.push_back(current);
                carried = 0;
            }

            current = next;
            carried = d + carried;
        }

        if (d > distance / 2)
            result.push_back(current);

        return result;
    }

    Point2D Level::convertToLandPoint(const Point2D& position) { return {position.x, position.y * Y_KOEFF}; }
    Point2D Level::convertToScreenPoint(const Point2D& position) { return {position.x, position.y / Y_KOEFF}; }

    int Level::raceIconIndex(Race race) {
        switch (race) {
        case Race::Westaria: return 1;
        case Race::TheKhaganate: return 2;
        case Race::TheCult: return 3;
        default: return 0;
        }
    }

    int Level::getRaceID(Race race) {
        switch (race) {
        case Race::Westaria: return 0;
        case Race::TheKhaganate: return 1;
        case Race::TheCult: return 2;
        case Race::TheEmpire: return 3;
        default: return 4;
        }
    }

    // /----- SETUP -----/

    Level& Level::initVisual(const BattleDef& def) {
        def_ = def;
        addPlayers();
        initVisualBlock(def_.hintLayer);

        return *this;
    }

    void Level::initVisualBlock(HintLayer* hintLayer) {
        land_ = std::make_shared<LevelLand>();
        rasterLayer_ = std::make_shared<kiln::RasterGraphicLayer>(800, 600);
        view_ = std::make_shared<kiln::Sprite>();
        debugSprite_ = std::make_shared<kiln::Sprite>();
        iconLayer_ = std::make_shared<kiln::Sprite>();
        cursorLayer_ = std::make_shared<kiln::Sprite>();
        frontLayer_ = std::make_shared<kiln::Sprite>();
        topLayer_ = std::make_shared<kiln::Sprite>();
        hitMask_ = std::make_shared<kiln::BitmapData>(800, 600);
        hitMask_->draw(*kiln::symbols::create("Level" + std::to_string(def_.levelUID) + "HitMaskClass"));

        std::vector<std::uint32_t> colors;
        colors.reserve(static_cast<std::size_t>(hitMask_->width() * hitMask_->height()));

        for (int y = 0; y < hitMask_->height(); ++y)
            for (int x = 0; x < hitMask_->width(); ++x)
                colors.push_back(hitMask_->getPixel(x, y));

        battle_->setHitMask(hitMask_->width(), hitMask_->height(), std::move(colors));
        hintLayer_ = hintLayer;

        auto addHint = [&](const char* className, DockSide side, DockAlign align, bool autoWidth) {
            auto hint = std::make_shared<HintWindow2>(kiln::symbols::create(className));
            hint->dockSide = side;
            hint->dockAlign = align;

            if (!autoWidth)
                hint->setAutoWidth(false);

            return hintLayer_->addHintWindow(hint);
        };

        hintBottom_ = addHint("Hint2", DockSide::Bottom, DockAlign::LeftTop, true);
        hintOverPanel_ = addHint("HintOverPanel", DockSide::Top, DockAlign::RightBottom, false);
        hintUnit_ = addHint("HintUnit", DockSide::Bottom, DockAlign::LeftTop, false);
        hintUnit2_ = addHint("HintUnit2Class", DockSide::Top, DockAlign::RightBottom, false);
        hintSpell_ = addHint("HintSpell", DockSide::Bottom, DockAlign::Center, false);
    }

    void Level::disposeVisualBlock() {
        for (auto* sprite : {&topLayer_, &frontLayer_, &debugSprite_, &iconLayer_})
            if (*sprite && (*sprite)->parent() != nullptr)
                (*sprite)->parent()->removeChild(sprite->get());
        if (land_)
            land_->dispose();

        if (rasterLayer_)
            rasterLayer_->dispose();

        hintLayer_ = nullptr;
    }

    void Level::drawWay(const std::vector<Point2D>& wayPoints) {
        kiln::Graphics& g = graphics();
        g.moveTo(wayPoints[0].x, wayPoints[0].y / Y_KOEFF);

        for (std::size_t i = 1; i < wayPoints.size(); ++i)
            g.lineTo(wayPoints[i].x, wayPoints[i].y / Y_KOEFF);

        for (const Point2D& p : wayPoints)
            g.drawCircle(p.x, p.y / Y_KOEFF, 3);
    }

    void Level::drawGraph() {
        kiln::Graphics& g = graphics();
        g.lineStyle(2, 0, 1);

        for (const auto& [index, road] : battle_->getRoads().objects())
            drawWay(road->wayPoints);

        g.lineStyle(1, 0xFF0000, 1);

        for (const auto& [index, road] : battle_->getRoads().objects())
            for (std::size_t i = 1; i + 1 < road->wayPoints.size(); ++i)
                g.drawCircle(road->wayPoints[i].x, road->wayPoints[i].y / Y_KOEFF, 3);
        g.lineStyle(1, 0, 1);
        g.beginFill(0x00FF00);

        for (const auto& [index, node] : battle_->getGraphNodes().objects())
            g.drawRect(node->pos.x - 5, node->pos.y / Y_KOEFF - 5, 10, 10);

        g.endFill();
    }

    void Level::assembleView() {
        view_->addChild(land_->groundBitmap());
        view_->addChild(debugSprite_);
        view_->addChild(std::make_shared<kiln::Bitmap>(rasterLayer_->bitmap()));
        view_->addChild(iconLayer_);

        if (isModeOn(ST_SHOW_HIT_LAYER)) {
            auto mask = std::make_shared<kiln::Bitmap>(hitMask_);
            mask->setAlpha(0.2);
            view_->addChild(mask);
        }

        view_->addChild(frontLayer_);
    }

    void Level::setLocationView(int location, int locationType) {
        land_->setLocationView(location, locationType);
        land_->redraw();

        for (const auto& [index, node] : battle_->getKeyNodes().objects())
            if (battle_->getGraphNodes().getObject(node->nodeDescription.get())->locationNum == location)
                viewOf<StrongholdView>(node.get())->setLocationType(locationType);
        for (const auto& [index, place] : battle_->getBuildPlaces().objects())
            if (battle_->getGraphNodes().getObject(place->nodeDescription.get())->locationNum == location)
                viewOf<BuildPlaceView>(place.get())->setLocationType(locationType);
    }

    // /----- PLAYERS -----/

    void Level::addPlayers() {
        battle_->setPlayerKey(def_.player->description);
        battle_->addCombatant(def_.player);

        for (const auto& enemy : def_.enemyPlayers)
            battle_->addCombatant(enemy);

        setPlayer(def_.player->description);
        playerRaceIndex_ = raceIconIndex(player().getRace());
        statsDirty_ = true;
    }

    void Level::setPlayer(const std::shared_ptr<CombatantKey>& key) { battle_->setPlayerKey(key); }

    bool Level::isPlayerRace(Race race) const {
        return race == def_.player->getRace();
    }

    bool Level::isPlayer(const CombatantKey* key) const {
        return key != nullptr && def_.player->description->compare(*key);
    }

    Point2D Level::mouseLandPosition() const { return {def_.mouse->x(), def_.mouse->y() * Y_KOEFF}; }

    // /----- SQUADS -----/

    void Level::onSquadMade(const std::shared_ptr<Squad>& squad) {
        auto view = std::make_shared<SquadView>(squad, *def_.resources, *this);
        view->signalIcon.addListener(this, &Level::onSquadIconEvent);
        squadViews_[squad->getId()] = view;
    }

    void Level::onSquadReady(Squad& squad) { viewOf(squad)->ready(); }

    void Level::onSquadBought(Squad& squad) {
        SquadView& view = *viewOf(squad);
        signalSquadBought.dispatch(&view);
        listenSquad(view);
        statsDirty_ = true;
    }

    SquadView* Level::viewOf(const Squad& squad) const {
        const auto found = squadViews_.find(squad.getId());
        return found == squadViews_.end() ? nullptr : found->second.get();
    }

    void Level::forgetSquad(const Squad& squad) {
        const auto found = squadViews_.find(squad.getId());

        if (found == squadViews_.end())
            return;

        kiln::releaseLater(found->second);
        squadViews_.erase(found);
    }

    void Level::listenSquad(SquadView& squad) {
        squad.signalLeftNode.addListener(this, &Level::onSquadLeftNode);
    }

    void Level::onSquadLeftNode(SquadView* squad) {
        if (squad->icon() != nullptr)
            iconLayer_->addChild(squad->iconPtr());
    }

    void Level::disposeSignals() {
        signalSquadBought.dispose();
        signalSquadKilled.dispose();
        signalUnitAttack.dispose();
        signalNodeCaptured.dispose();
        signalSupplyBuilt.dispose();
        signalUltimateCast.dispose();
        signalHealBanner.dispose();
        signalNodeChecked.dispose();
    }

    // /----- EFFECTS -----/

    void Level::addEffect(const std::shared_ptr<TimedEffect>& effect, int layer) {
        rasterLayer_->addRGLObject(effect->layerObject(), layer);
        battle_->getLevelObjects().addObject(effect, effect->getKey());
    }

    void Level::playEffect(const std::string& key, double x, double y, int layer, int repeatCounter, double delay) {
        (void)delay;
        AnimEffectDef def;
        def.anim = std::make_shared<kiln::RasterAnimation>(def_.resources->getCachedData(key), def_.resources->animTransitions(key)[0],
                                                     x, y, 0, repeatCounter);
        def.time = def.anim->transition().mscDuration / 1000 * (repeatCounter > 0 ? repeatCounter : 1);
        addEffect(std::make_shared<AnimEffect>(def), layer);
    }

    void Level::showRazeEffect(const Point2D& position) {
        playEffect("BuildingRizeEffectClass", position.x, position.y, kiln::RasterGraphicLayer::LAYER_UNIT);
    }

    // /----- OVERRIDES OF THE RULES -----/

    void Level::onNodeCaptured(KeyNode& node) {
        Combatant* owner = battle_->getCombatants().getObject(node.owner.get());
        GraphNode* crossing = battle_->getGraphNodes().getObject(node.nodeDescription.get());
        setLocationView(crossing->locationNum, Combatant::raceTableIndex(owner->getRace()));
        signalNodeCaptured.dispatch(&node);
    }

    void Level::onSupplyBuilt(Combatant& owner, SupplyBuildingType type) {
        SoundConst::playBuild(type, owner.getRace());
        signalSupplyBuilt.dispatch(&owner, type);
    }

    void Level::onBuildingRazed(NodeContent& place) {
        if (auto* buildPlace = viewOf<BuildPlaceView>(&place).get())
            showRazeEffect(convertToLandPoint(buildPlace->anchor()));
    }

    void Level::onNodeChecked(KeyNode& node, bool changed) {
        if (changed && node.isRuined()) {
            Point2D position = node.getPosition();
            position.y += 3;
            showRazeEffect(position);
        }

        signalNodeChecked.dispatch(&node);
    }

    // /----- CACHING -----/

    void Level::precache(int levelNum) {
        forEachObject(battle_->getCombatants(), [&](const std::shared_ptr<Combatant>& combatant) {
            // Creating a squad renders its animations. The squad is dropped.
            for (int i = 0; i < 5; ++i) {
                const ArmyStat* stat = combatant->getArmyStat(unit_types::fromInt(i));
                battle_->makeSquad(combatant->description, *stat, combatant->getArmyStatBonus(*stat))->dispose();
            }

            if (levelNum != 0 && combatant->getRace() == Race::Westaria) {
                const ArmyStat& avatar = ArmyStat::get("avatar");
                battle_->makeSquad(combatant->description, avatar, combatant->getArmyStatBonus(avatar))->dispose();
            }

            for (const auto& spell : combatant->getSpells()) {
                if (spell == nullptr)
                    continue;

                for (const std::string& key : spellEffectKeys(spell->id))
                    def_.resources->getCachedData(key);
            }
        });
    }

    std::vector<std::string> Level::spellEffectKeys(int spellId) {
        const SpellInfo* spell = Spell::byId(spellId);
        return spell ? spell->clips : std::vector<std::string>{};
    }


    namespace {

        /// The node a view of the map shows, nullptr for anything else.
        NodeContent* nodeOf(kiln::ILayerObject* view) {
            if (auto* stronghold = dynamic_cast<StrongholdView*>(view))
                return &stronghold->node();

            if (auto* place = dynamic_cast<BuildPlaceView*>(view))
                return &place->node();

            if (auto* chest = dynamic_cast<ChestView*>(view))
                return &chest->chest();

            return nullptr;
        }

        // Cursor icons, by spell id * 2 (+1 when the spell can't be cast there).
        const char* const ICON_LIST[3][8] = {
            {"CursorOn_LordsJudgementClass", "CursorOff_LordsJudgementClass", "CursorOn_HealClass", "CursorOff_HealClass",
            "CursorOn_HeroismClass", "CursorOff_HeroismClass", "", ""},
            {"CursorOn_StoneWormClass", "CursorOff_StoneWormClass", "CursorOn_DisentombClass", "CursorOff_DisentombClass",
            "CursorOn_BloodlustClass", "CursorOff_BloodlustClass", "", ""},
            {"CursorOn_IceBlastClass", "CursorOff_IceBlastClass", "CursorOn_MistyClonesClass", "CursorOff_MistyClonesClass",
            "CursorOn_LiberationClass", "CursorOff_LiberationClass", "", ""},
        };


    } // namespace

    const SpellInfo* Level::spellInfo(int spellNum, Race race) {
        return Spell::byId(spellNum + getRaceID(race) * 4);
    }

    Level& Level::init(const BattleDef& def) {

        auto result = std::make_shared<MissionResult>();
        result->levelNum = def.levelNum;

        battle_->init(result);
        initVisual(def);
        initProcesses();

        updater_ = std::make_shared<kiln::ObjectUpdater>();
        return *this;
    }

    void Level::customDispose() {
        if (updater_)
            updater_->dispose();

        updater_.reset();
        signalStatsChanged.dispose();

        disposeProcesses();
        disposeSignals();
        battle_->dispose();
        disposeVisualBlock();
    
    }

    void Level::update(double dt) {
        battle_->update(dt);
        rasterLayer_->render();

        // The screen shakes (Cataclysm) calm down. as3::round rounds halves
        // up like Math.round, where std::round(-0.5) gives -1 and the view
        // would swing between -1 and 1 forever.
        if (view_->x() != 0)
            view_->setX(-kiln::as3::round(view_->x() / 2));

        if (view_->y() != 0)
            view_->setY(-kiln::as3::round(view_->y() / 2));
    

        updater_->update(dt);
        battle_->lateUpdate(dt);
    }

    void Level::playSpellSound(const SpellInfo& spell) { SoundConst::playSpell(&spell); }

    void Level::onSplash(const SplashArea& area, const ArmyStat* attacker) {
        if (attacker->unitType == UnitType::Siege)
            explosion("ExplosionClass", static_cast<int>(area.position.x), static_cast<int>(area.position.y));
    }

    void Level::explosion(const std::string& key, int x, int y, int repeatCount) {
        auto crater = std::make_shared<kiln::RasterSprite>(def_.resources->createRasterObject("CraterFromExplosionClass", x, y));
        addEffect(std::make_shared<TimedEffect>(crater, 7), kiln::RasterGraphicLayer::LAYER_GROUND);
        AnimEffectDef anim;
        anim.anim = std::make_shared<kiln::RasterAnimation>(def_.resources->getCachedData(key), def_.resources->animTransitions(key)[0],
                                                    x, y, 0, repeatCount);
        anim.time = anim.anim->transition().mscDuration / 1000 * repeatCount;
        addEffect(std::make_shared<AnimEffect>(anim), kiln::RasterGraphicLayer::LAYER_UNIT);
    }

    // /----- CASTING -----/


    // /----- SPELL DISPLAY -----/

    void Level::showEffect(const std::string& clip, const Point2D& at, bool onGround) {
        playEffect(clip, at.x, at.y, onGround ? kiln::RasterGraphicLayer::LAYER_GROUND : kiln::RasterGraphicLayer::LAYER_UNIT);
    }

    void Level::showExplosion(const std::string& clip, const Point2D& at) {
        explosion(clip, static_cast<int>(at.x), static_cast<int>(at.y));
    }

    void Level::showAnimation(const std::string& clip, const Point2D& at, double seconds) {
        addEffect(std::make_shared<AnimEffect>(animDef(clip, seconds, static_cast<int>(at.x), static_cast<int>(at.y))),
                  kiln::RasterGraphicLayer::LAYER_UNIT);
    }

    void Level::showBanner(const Spell& spell) {
        const int x = static_cast<int>(spell.position.x), y = static_cast<int>(spell.position.y);
        groundAura(spell.bannerAura, spell.time, x, y);
        addEffect(std::make_shared<AnimEffect>(animDef(spell.bannerFlag, spell.time, x, y)), kiln::RasterGraphicLayer::LAYER_UNIT);
    }

    void Level::onBannerRaised(const Spell& spell) {
        if (spell.key == "banner_of_consecration")
            signalHealBanner.dispatch();
    }

    void Level::showFireball(const Point2D& at, double delay, double seconds) {
        AnimEffectDef anim;
        anim.anim = std::make_shared<kiln::RasterAnimation>(def_.resources->getCachedData("FireballEffectClass"),
                                                      def_.resources->animTransitions("FireballEffectClass")[0], at.x, at.y, delay);
        anim.time = seconds;
        addEffect(std::make_shared<AnimEffect>(anim), kiln::RasterGraphicLayer::LAYER_UNIT);
    }

    void Level::showFireballLanded(const Point2D& at) {
        auto crater = std::make_shared<kiln::RasterSprite>(def_.resources->createRasterObject("CraterFromExplosionClass", at.x, at.y));
        addEffect(std::make_shared<TimedEffect>(crater, 7), kiln::RasterGraphicLayer::LAYER_GROUND);
        playEffect("FireBallExplosionClass", at.x, at.y, kiln::RasterGraphicLayer::LAYER_UNIT);

        // The screen shakes.
        view_->setY(view_->y() + kiln::as3::cosmeticRandom() * 20 + 5);
        view_->setX(view_->x() + kiln::as3::cosmeticRandom() * 20 - 10);
    }

    void Level::showIceBlast(const Spell& spell, double seconds) {
        AnimEffectDef anim;
        anim.anim = std::make_shared<kiln::RasterAnimation>(def_.resources->getCachedData("IceBlastEffectClass"),
                                                      def_.resources->animTransitions("IceBlastEffectClass")[0],
                                                      spell.position.x, spell.position.y, 0);
        anim.time = seconds;
        addEffect(std::make_shared<AnimEffect>(anim), kiln::RasterGraphicLayer::LAYER_UNIT);
        SoundConst::play(SoundId::SPELL_ICE_BLAST_LAUNCH);
    }

    void Level::announceUltimate(Combatant& caster, const SpellInfo& ultimate) {
        std::shared_ptr<kiln::MovieClip> message = kiln::symbols::create(ultimate.announcement);
        kiln::Stage* stage = view_->stage();
        auto target = std::make_shared<kiln::MovieClipTarget>(message);
        auto animation = std::make_shared<kiln::SpriteAnimation>(target, message->totalFrames() / stage->frameRate(), 1, 0, true);
        stage->addChild(message);
        updater_->addObject(animation);
        animation->signalDisposed().addListener([message](auto*) {
            if (message->parent() != nullptr)
                message->parent()->removeChild(message.get());
        });

        SoundConst::playUltimate(caster.getRace());
    }

    void Level::onUltimateReleased(const SpellInfo* ultimate) { signalUltimateCast.dispatch(ultimate); }

    void Level::onSquadSpawned(Squad& squad) {
        SquadView& view = *viewOf(squad);
        iconLayer_->addChild(view.iconPtr());
        listenSquad(view);
    }

    void Level::showAvatar(Squad& avatar) {
        UnitView& view = *viewOf(avatar)->viewOf(avatar.getMainUnit());
        attachLight(view, "AvatarFrontLightEffectClass", true);
        attachLight(view, "AvatarBackLightEffectClass", false);
    }

    void Level::attachLight(UnitView& view, const std::string& key, bool above) {
        view.attach(def_.resources->createRasterObject(key, 0, 0), above);
    }

    AnimEffectDef Level::animDef(const std::string& key, double spellTime, int x, int y) {
        AnimEffectDef def;
        def.anim = std::make_shared<kiln::RasterAnimation>(def_.resources->getCachedData(key), def_.resources->animTransitions(key)[0], x, y, 0);
        def.time = spellTime;

        return def;
    }

    void Level::groundAura(const std::string& key, double spellTime, int x, int y) {
        auto effect = std::make_shared<AnimEffect>(animDef(key, spellTime, x, y));
        addEffect(effect, kiln::RasterGraphicLayer::LAYER_GROUND);
        effect->signalDisposed().addListener(this, &Level::onAuraRemoved);
    }

    void Level::onAuraRemoved(kiln::Disposable*) { SoundConst::play(SoundId::BANNER_REMOVE); }

    // /----- INPUT PROCESSES -----/

    void Level::initProcesses() {
        initCursor();
        initSelection();
        initSpells();
        initOrders();
    }

    void Level::disposeProcesses() {
        disposeOrders();
        disposeSpells();
        disposeSelection();
        disposeCursor();
    }

    // Cursor ------------------------------------------------------------------------------------------------

    void Level::initCursor() {
        cursorHitColor_ = 0;
        cursorProcess_ = std::make_shared<FunctionProcess>([this](double dt, bool locked) { return processCursor(dt, locked); });
        cursorIconId_ = -1;
        cursorIcons_.clear();
    }

    void Level::disposeCursor() {
        showCursorIcon(-1);

        for (auto& icon : cursorIcons_)
            if (icon)
                icon->dispose();
        cursorIcons_.clear();

        if (cursorProcess_)
            cursorProcess_->dispose();

        cursorProcess_.reset();
    }

    bool Level::processCursor(double dt, bool locked) {
        if (locked)
            return locked;

        kiln::MouseDevice& mouse = *def_.mouse;
        if (mouse.wasMoved()) {
            objectUnderMouse_ = rasterLayer_->findFirstHitTest(mouse.x(), mouse.y() * Y_KOEFF, kiln::RasterGraphicLayer::LAYER_UNIT);
            cursorHitColor_ = battle_->hitColorAt(static_cast<int>(mouse.x()), static_cast<int>(mouse.y()));
        }

        if (hasCursorIcon()) {
            cursorIcon().update(dt);

            if (mouse.wasMoved())
                moveCursorIconToMouse();
        }

        return locked;
    }

    void Level::showCursorIcon(int id) {
        if (hasCursorIcon() && cursorIcons_[static_cast<std::size_t>(cursorIconId_)] != nullptr) {
            const auto& sprite = cursorIcon().image().sprite();
            if (sprite->parent() != nullptr)
                sprite->parent()->removeChild(sprite.get());
        }

        cursorIconId_ = id;
        if (cursorIconId_ >= 0 && cursorIcons_[static_cast<std::size_t>(cursorIconId_)] != nullptr) {
            cursorLayer_->addChild(cursorIcon().image().sprite());
            moveCursorIconToMouse();
        }
    }

    int Level::addCursorIcon(const std::string& key) {
        cursorIcons_.push_back(key.empty() ? nullptr : def_.resources->createAnimation(key));
        return static_cast<int>(cursorIcons_.size()) - 1;
    }

    void Level::moveCursorIconToMouse() { moveCursorIcon(def_.mouse->x(), def_.mouse->y()); }

    void Level::moveCursorIcon(double x, double y) {
        if (!hasCursorIcon() || cursorIcons_[static_cast<std::size_t>(cursorIconId_)] == nullptr)
            return;

        cursorIcon().image().setX(x);
        cursorIcon().image().setY(y);
    }

    // Selection ---------------------------------------------------------------------------------------------

    void Level::initSelection() {
        objectUnderMouse_ = nullptr;
        selectedObject_ = nullptr;
        selectionProcess_ = std::make_shared<FunctionProcess>([this](double dt, bool locked) { return processSelection(dt, locked); },
                                                            [this] { resetSelection(); });
    }

    void Level::disposeSelection() {
        if (selectionProcess_)
            selectionProcess_->dispose();

        selectionProcess_.reset();
        objectUnderMouse_ = nullptr;
        selectedObject_ = nullptr;
        signalNodeSelected.dispose();
    }

    bool Level::processSelection(double, bool locked) {
        if (locked) {
            objectUnderMouse_ = nullptr;
            selectedObject_ = nullptr;

            return locked;
        }

        kiln::MouseDevice& mouse = *def_.mouse;
        if (mouse.wasMoved()) {
            rasterLayer_->allHighLightsOff(kiln::RasterGraphicLayer::LAYER_UNIT);

            if (objectUnderMouse_ != nullptr) {
                if (auto* chest = dynamic_cast<ChestView*>(objectUnderMouse_)) {
                    showChestHint(*chest);
                } else {
                    hideChestHint();
                    kiln::Mouse::cursor = kiln::Mouse::Cursor::Button;
                }

                objectUnderMouse_->setHighlighted(true);
            } else {
                hideChestHint();
                kiln::Mouse::cursor = highlightedIcon_ != nullptr ? kiln::Mouse::Cursor::Hand : kiln::Mouse::Cursor::Auto;
            }

            if (selectedObject_ != nullptr)
                selectedObject_->setHighlighted(true);
        }

        if (mouse.buttonWasClicked()) {
            if (selectedObject_ != nullptr)
                selectedObject_->setHighlighted(false);

            selectedObject_ = nodeOf(objectUnderMouse_) != nullptr ? objectUnderMouse_ : nullptr;
            signalNodeSelected.dispatch(nodeOf(selectedObject_));
        }

        return locked;
    }

    void Level::resetSelection() {
        if (selectedObject_ != nullptr)
            selectedObject_->setHighlighted(false);

        selectedObject_ = nullptr;
        kiln::Mouse::cursor = kiln::Mouse::Cursor::Auto;
    }

    // Spells ---------------------------------------------------------------------------------------------

    void Level::initSpells() {
        stopAiming();
        spellProcess_ = std::make_shared<FunctionProcess>([this](double dt, bool locked) { return processSpells(dt, locked); },
                                                        [this] { stopAiming(); }, aiming_,
                                                        [this](bool value) { aiming_ = value; }, [this] { return aiming_; });
        for (const auto& row : ICON_LIST)
            for (const char* key : row)
                addCursorIcon(key);
        isCursorUnderButton = false;
    }

    void Level::disposeSpells() {
        signalSpellModeOff.dispose();
        currentSpell_.reset();

        if (spellProcess_)
            spellProcess_->dispose();

        spellProcess_.reset();
    }

    bool Level::processSpells(double, bool locked) {
        if (locked) {
            showCursorIcon(-1);
            return locked;
        }

        if (!aiming_)
            return false;

        kiln::MouseDevice& mouse = *def_.mouse;
        if (mouse.wasMoved())
            aimAtMouse();

        if (mouse.buttonWasClicked() && canCast()) {
            battle_->castSpell(currentSpell_.get(), &player());
            stopAiming();
        }

        if (isCursorUnderButton)
            showCursorIcon(-1);

        return true;
    }

    void Level::selectSpellButton(int buttonId) {
        if (!hasSpell(buttonId))
            return;

        const std::shared_ptr<Spell> spell = player().getSpells()[static_cast<std::size_t>(buttonId)];
        if (spell != nullptr)
            startAiming(std::make_shared<Spell>(*spell, &player().bonuses));
    }

    bool Level::hasSpell(int buttonId) {
        // AS3 arrays answer undefined beyond their end.
        const auto& spells = player().getSpells();
        return buttonId >= 0 && buttonId < static_cast<int>(spells.size()) && spells[static_cast<std::size_t>(buttonId)] != nullptr;
    }

    void Level::startAiming(std::shared_ptr<Spell> spell) {
        if (aiming_) {
            stopAiming();

            if (currentSpell_->id == spell->id)
                return;
        }

        spellCursorActive_ = false;
        currentSpell_ = std::move(spell);
        showSpellCursor(*currentSpell_);
        aimAtMouse();
        aiming_ = true;
    }

   // /----- CASTING AIM -----/

    void Level::stopAiming() {
        showCursorIcon(-1);
        aiming_ = false;
        spellCursorActive_ = false;
        signalSpellModeOff.dispatch();
    }

    void Level::aimAtMouse() {
        currentSpell_->position.x = def_.mouse->x();
        currentSpell_->position.y = def_.mouse->y() * 2;
        setSpellCursor(!cursorOnForbidden());
    }

    void Level::setSpellCursor(bool enable) {
        showSpellCursor(*currentSpell_, enable);
        spellCursorActive_ = enable;
    }

    void Level::showSpellCursor(const Spell& spell, bool active) { showCursorIcon(spell.id * 2 + (active ? 0 : 1)); }

    void Level::setUltimateIcon(USpellButton& button) {
        if (auto* icons = kiln::symbols::find(*button.image(), "mcIconBack.mcIconSet"))
            icons->gotoAndStop(playerSpell(3)->id + 1);
    }

    const SpellInfo* Level::playerSpell(int buttonId) { return spellInfo(buttonId, player().getRace()); }


    void Level::onSquadKilled(Squad& squad) {
        if (hintSquad_ != nullptr && &hintSquad_->squad() == &squad)
            hideSquadHint();

        if (draggedSquad_ == &squad.getKey())
            draggedSquad_ = nullptr;

        if (iconEventSquad_ == &squad.getKey())
            clearIconEvent();

        signalSquadKilled.dispatch(&squad);
    }

    // Orders ---------------------------------------------------------------------------------------------

    void Level::initOrders() {
        clearIconEvent();
        highlightedIcon_ = nullptr;
        savedIconFilters_.clear();
        draggedSquad_ = nullptr;
        ordersEnabled_ = true;
        orderProcess_ = std::make_shared<FunctionProcess>([this](double dt, bool locked) { return processOrders(dt, locked); },
                                                        [this] { resetOrders(); }, ordersEnabled_,
                                                        [this](bool value) { ordersEnabled_ = value; },
                                                        [this] { return ordersEnabled_; });
        iconGoPath_ = addCursorIcon("IconGoPathClass");
        iconGoPathOff_ = addCursorIcon("IconGoPathOffClass");
        iconGoPathOff_ = addCursorIcon("IconGoPathOffClass"); // (registered twice in the original)
        iconGoIn_ = addCursorIcon("IconGoInClass");
        iconAttack_ = addCursorIcon("IconAttackClass");
        initPathPoints();

        // The glows of selected and hovered squad icons are taken from a sample clip.
        std::shared_ptr<kiln::MovieClip> sample = kiln::symbols::create("IconsHighligtSetClass");

        const auto filtersOf = [&](const char* name) {
            auto* clip = kiln::symbols::child<kiln::DisplayObject>(*sample, name);
            return clip ? clip->filters() : std::vector<swf::Filter>{};
        };

        switch (player().getRace()) {
        case Race::Westaria: selectionFilters_ = filtersOf("_-bS"); break;
        case Race::TheCult: selectionFilters_ = filtersOf("_-Zg"); break;
        case Race::TheKhaganate: selectionFilters_ = filtersOf("_-t-"); break;
        default: break;
        }

        overFilters_ = filtersOf("_-F");
        draggingOrder_ = false;
        stopFrame();
    }

    void Level::disposeOrders() {
        disposePathPoints();
        clearIconEvent();
        draggedSquad_ = nullptr;
        highlightIcon(false);
        highlightedIcon_ = nullptr;

        if (orderProcess_)
            orderProcess_->dispose();

        orderProcess_.reset();
    }

    bool Level::processOrders(double, bool locked) {
        kiln::MouseDevice& mouse = *def_.mouse;

        if (locked) {
            if (isDragging()) {
                hidePathPoints();
                stopDrag();
            }

            stopFrame();
            highlightIcon(false);

            return locked;
        }

        if (!ordersEnabled_)
            return false;

        if (hasIconEvent()) {
            if (SquadView* squad = viewByKey(iconEventSquad_))
                handleIconEvent(*squad);

            clearIconEvent();
        }

        SquadView* squad = isDragging() ? draggedSquad() : nullptr;

        if (mouse.buttonWasReleased()) {
            if (squad != nullptr && cursorIconId_ != iconGoPathOff_) {
                const Point2D position = convertToLandPoint(targetPosition_);
                sendSquad(squad, position);
                sendSelected(position, *squad);
                SoundConst::playSend(squad->squad().getArmyStat());
                unselectAll();
            }

            hidePathPoints();
            stopDrag();

            return false;
        }

        if (mouse.wasMoved() && squad != nullptr) {
            frontLayer_->graphics().clear();
            const NodeKey* nodeKey = nullptr;

            if (auto* node = dynamic_cast<StrongholdView*>(objectUnderMouse_))
                nodeKey = node->node().nodeDescription.get();

            if (auto* chest = dynamic_cast<ChestView*>(objectUnderMouse_))
                nodeKey = chest->chest().nodeDescription.get();

            Point2D goTarget;

            if (nodeKey != nullptr) {
                goTarget = graphNodeOf(nodeKey)->pos;
                targetPosition_ = convertToScreenPoint(goTarget);
            } else {
                goTarget = mouseLandPosition();
                targetPosition_ = Point2D(mouse.x(), mouse.y());
            }

            const std::optional<std::vector<Point2D>> path = showPath(*squad, goTarget);
            if (path) {
                if (nodeKey == nullptr)
                    targetPosition_ = convertToScreenPoint(path->back());

                if (cursorIconId_ != iconGoPath_)
                    showCursorIcon(iconGoPath_);
            } else {
                if (cursorIconId_ != iconGoPathOff_)
                    showCursorIcon(iconGoPathOff_);

                hidePathPoints();
            }

            if (auto* node = dynamic_cast<KeyNode*>(nodeOf(objectUnderMouse_))) {
                if (Combatant* owner = battle_->getLocationOwner(*node->nodeDescription))
                    showCursorIcon(isPlayer(owner->description.get()) ? iconGoIn_ : iconAttack_);
            }
        }

        draggingOrder_ = squad != nullptr && squad->icon() != nullptr;
        if (draggingOrder_) {
            kiln::Graphics& g = frontLayer_->graphics();
            g.clear();
            aimPosition_.x += (targetPosition_.x - aimPosition_.x) * 0.4;
            aimPosition_.y += (targetPosition_.y - aimPosition_.y) * 0.4;
            drawArrow(g, Point2D(squad->icon()->x(), squad->icon()->y()), aimPosition_);
            drawOrderArrows(g, *squad, aimPosition_);
            moveCursorIcon(aimPosition_.x, aimPosition_.y);
        }

        if (mouse.buttonIsDown()) {
            if (draggedSquad_ == nullptr && !framing_)
                startFrame();
        } else if (framing_) {
            stopFrame();
        }

        if (mouse.buttonWasPressed() && draggedSquad_ == nullptr)
            unselectAll();

        if (framing_)
            updateFrame();

        return locked;
    }

    void Level::resetOrders() {
        hidePathPoints();
        stopDrag();
    }

    // /----- FRAMES -----/

    void Level::startFrame() {
        framing_ = true;
        frame_.x = def_.mouse->x();
        frame_.y = def_.mouse->y();
    }

    void Level::stopFrame() {
        framing_ = false;
        topLayer_->graphics().clear();
    }

    void Level::updateFrame() {
        frame_.width = def_.mouse->x() - frame_.x;
        frame_.height = def_.mouse->y() - frame_.y;
        kiln::Graphics& g = topLayer_->graphics();
        g.clear();
        g.lineStyle(2, 0x00FF00);
        g.drawRect(frame_.x, frame_.y, frame_.width, frame_.height);
        selectInFrame(frame_);
    }

   // /----- SELECTION -----/

    void Level::selectInFrame(const kiln::Rectangle& rect) {
        const kiln::Rectangle frame{std::min(rect.x, rect.x + rect.width), std::min(rect.y, rect.y + rect.height),
                                    std::abs(rect.width), std::abs(rect.height)};
        forEachObject(battle_->getSquads(), [&](const std::shared_ptr<Squad>& squad) {
            SquadView* view = viewOf(*squad);
            if (view == nullptr || squad->getRace() != player().getRace() || view->icon() == nullptr)
                return;

            SquadView& fsquad = *view;

            const double x = fsquad.icon()->x(), y = fsquad.icon()->y();
            const bool inside = x >= frame.x && x < frame.x + frame.width && y >= frame.y && y < frame.y + frame.height;
            fsquad.setIconHighlight(inside, inside ? selectionFilters_ : std::vector<swf::Filter>{});
        });
    }

    void Level::unselectAll() {
        forEachObject(battle_->getSquads(), [&](const std::shared_ptr<Squad>& squad) {
            if (SquadView* view = viewOf(*squad); view != nullptr && squad->getRace() == player().getRace())
                view->setIconHighlight(false, {});
        });
    }

    void Level::sendSelected(const Point2D& position, SquadView& squad) {
        std::vector<SquadView*> selected{&squad};

        forEachObject(battle_->getSquads(), [&](const std::shared_ptr<Squad>& other) {
            SquadView* fsquad = viewOf(*other);
            if (fsquad != nullptr && other->getRace() == player().getRace() && fsquad->isIconHighlighted() && fsquad != &squad)
                selected.push_back(fsquad);
        });

        // Squads standing at the same place leave one after the other.
        std::vector<std::vector<SquadView*>> groups;

        for (SquadView* candidate : selected) {
            std::size_t k = 0;
            for (; k < groups.size(); ++k) {
                const double d2 = groups[k][0]->squad().getMainUnit()->getPosition().getDistanceTo(candidate->squad().getMainUnit()->getPosition(), true);
                if (d2 < 3) {
                    groups[k].push_back(candidate);
                    break;
                }
            }

            if (k == groups.size())
                groups.push_back({candidate});
        }

        for (auto& group : groups) {
            for (std::size_t k = 0; k < group.size(); ++k) {
                group[k]->squad().commandGotoPoint(position);
                group[k]->squad().increaseSpeed(-1, static_cast<double>(k) * 4);
            }
        }
    }

    void Level::drawOrderArrows(kiln::Graphics& graphics, SquadView& squad, const Point2D& aim) {
        forEachObject(battle_->getSquads(), [&](const std::shared_ptr<Squad>& other) {
            SquadView* fsquad = viewOf(*other);
            if (fsquad != nullptr && other->getRace() == player().getRace() && fsquad->isIconHighlighted() && fsquad != &squad)
                drawArrow(graphics, Point2D(fsquad->icon()->x(), fsquad->icon()->y()), aim);
        });
    }

    void Level::onSquadIconEvent(const SquadKey* squad, int type) {
        iconEventSquad_ = squad;
        iconEventType_ = type;
    }

    void Level::clearIconEvent() {
        iconEventSquad_ = nullptr;
        iconEventType_ = -1;
    }

    void Level::handleIconEvent(SquadView& squad) {
        switch (iconEventType_) {
        case SquadView::ICON_EVENT_DOWN:
            if (isPlayerRace(squad.squad().getRace()))
                startDrag(&squad);
            break;
        case SquadView::ICON_EVENT_OUT:
            highlightIcon(false);
            hideSquadHint();
            break;
        case SquadView::ICON_EVENT_OVER:
            highlightIcon(true, &squad);
            showSquadHint(squad);
            break;
        default:
            break;
        }
    }

    // /----- HIGHLIGHT -----/

    void Level::highlightIcon(bool enable, SquadView* squad) {
        if (highlightedIcon_ != nullptr) {
            highlightedIcon_->setFilters(savedIconFilters_);
            highlightedIcon_ = nullptr;
        }

        if (enable) {
            highlightedIcon_ = squad->icon();
            savedIconFilters_ = highlightedIcon_->filters();
            highlightedIcon_->setFilters(overFilters_);
        }
    }

    // /----- DRAG -----/

    void Level::startDrag(SquadView* squad) {
        if (squad == nullptr)
            return;

        draggedSquad_ = &squad->squad().getKey();
        showCursorIcon(iconGoPath_);
        aimPosition_ = Point2D(squad->icon()->x(), squad->icon()->y());
        targetPosition_ = aimPosition_;
        SoundConst::play(-1); // the original plays the squad's "selected" sound: none
    }

    void Level::stopDrag() {
        frontLayer_->graphics().clear();
        draggedSquad_ = nullptr;
        showCursorIcon(-1);
    }

    SquadView* Level::draggedSquad() { return viewByKey(draggedSquad_); }

    SquadView* Level::viewByKey(const SquadKey* key) {
        Squad* squad = battle_->getSquads().getObject(key);
        return squad != nullptr ? viewOf(*squad) : nullptr;
    }

    void Level::drawArrow(kiln::Graphics& graphics, const Point2D& from, const Point2D& to) {
        std::uint32_t color = player().getColor();

        if (iconGoPathOff_ == cursorIconId_)
            color = 0xFF0000;

        const double length = from.getDistanceTo(to);
        const Point2D control((from.x + to.x) / 2, (from.y + to.y) / 2 - length * 0.7);
        graphics.lineStyle(6, 0, 0.8);
        graphics.moveTo(from.x, from.y);
        graphics.curveTo(control.x, control.y, to.x, to.y);
        graphics.lineStyle(5, color, 0.8);
        graphics.moveTo(from.x, from.y);
        graphics.curveTo(control.x, control.y, to.x, to.y);
    }

    bool Level::sendSquad(SquadView* squad, const Point2D& target) {
        if (squad == nullptr)
            return false;

        squad->squad().commandGotoPoint(target);
        return true;
    }

   // /----- PATH -----/

    void Level::initPathPoints() {
        pathPoints_.clear();
        pathPointCount_ = 0;
    }

    void Level::addPathPoint(const Point2D& point) {
        if (pathPointCount_ == static_cast<int>(pathPoints_.size())) {
            auto dot = std::make_shared<kiln::RasterSprite>(def_.resources->createRasterObject("PathPointGreenClass"));
            pathPoints_.push_back(dot);
            rasterLayer_->addRGLObject(dot, kiln::RasterGraphicLayer::LAYER_PATH);
        }

        kiln::RasterSprite& dot = *pathPoints_[static_cast<std::size_t>(pathPointCount_)];
        dot.setX(point.x);
        dot.setY(point.y);
        dot.setVisible(true);
        ++pathPointCount_;
    }

    void Level::hidePathPoints() {
        for (int i = 0; i < pathPointCount_; ++i) {
            if (!pathPoints_[static_cast<std::size_t>(i)]->isVisible())
                break;

            pathPoints_[static_cast<std::size_t>(i)]->setVisible(false);
        }

        pathPointCount_ = 0;
    }

    void Level::disposePathPoints() {
        for (auto& dot : pathPoints_)
            dot->dispose();

        pathPoints_.clear();
    }

    std::optional<std::vector<Point2D>> Level::showPath(SquadView& squad, const Point2D& target) {
        std::optional<std::vector<Point2D>> path = battle_->findRoadPath(squad.squad().getMainUnit()->getPosition(), target, 60 * 60);
        if (path) {
            *path = resamplePath(*path, 50);
            pathPointCount_ = 0;

            for (const Point2D& p : *path)
                addPathPoint(p);

            // The selected squads' paths too.
            forEachObject(battle_->getSquads(), [&](const std::shared_ptr<Squad>& other) {
                SquadView* fsquad = viewOf(*other);
                if (fsquad != nullptr && other->getRace() == player().getRace() && fsquad->isIconHighlighted() && fsquad != &squad) {
                    // Like the original, a failed path of a selected squad is not checked.
                    std::optional<std::vector<Point2D>> otherPath = battle_->findRoadPath(fsquad->squad().getMainUnit()->getPosition(), target, 60 * 60);
                    if (!otherPath)
                        return;

                    for (const Point2D& p : resamplePath(*otherPath, 50))
                        addPathPoint(p);
                }
            });

            for (std::size_t i = static_cast<std::size_t>(pathPointCount_); i < pathPoints_.size(); ++i) {
                if (!pathPoints_[i]->isVisible())
                    break;

                pathPoints_[i]->setVisible(false);
            }
        }

        return path;
    }

    // /----- HINTS -----/

    // Chests

    void Level::showChestHint(ChestView&) {

        if (hintSquad_ != nullptr)
            return;

        hintLayer_->getHintWindow(hintOverPanel_)
            ->setText("This <FONT COLOR='#FFFF00'>CHEST</FONT> contains <FONT COLOR='#FFFF00'>GOLD</FONT>!<br>"
                    "<FONT COLOR='#65FF00'>Bring your squad here </FONT> and it will be yours!");

        hintLayer_->showHintAtRect(hintRect(), hintOverPanel_);

        chestHintShown_ = true;
    }

    void Level::hideChestHint() {
        if (chestHintShown_) {
            hintLayer_->hideHint();
            chestHintShown_ = false;
        }
    }

    // Squads

    void Level::showSquadHint(SquadView& squad) {

        if (hintSquad_ == &squad)
            return;

        if (hintSquad_ != nullptr)
            hideSquadHint();

        hintSquad_ = &squad;
        HintWindow2* hint = hintLayer_->getHintWindow(hintUnit2_);

        hintSquad_->fillHint(hint, dynamic_cast<kiln::MovieClip*>(hint->image()));
        hintLayer_->showHintWindowAtRect(hintRect(), hint);

        chestHintShown_ = false;
    }

    void Level::hideSquadHint() {
        if (hintSquad_ != nullptr) {
            hintLayer_->hideHint();
            hintSquad_->fillHint(nullptr, nullptr);
            hintSquad_ = nullptr;
        }
    }

} // namespace takeover
