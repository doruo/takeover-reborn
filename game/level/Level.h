// Level.h - the battle as seen on screen and played with the mouse.
//
// It owns the simulation (LevelAi, with the rules of LevelLogic) and shows it
// as its LevelObserver. It builds the ground, the battlefield raster layer,
// the squad icons, the HUD layers and the tooltips, shows the squads
// (SquadView) and the timed effects, turns the mouse into orders and spells,
// and announces the battle's events to the HUD and the tutorials through
// signals.
//
// The simulation works in "land" coordinates, where y is twice the screen y
// (Y_KOEFF) because the map is seen from an angle.
#pragma once

#include "engine/core/ObjectUpdater.h"
#include "engine/core/Signal.h"
#include "engine/raster/RasterLayer.h"
#include "engine/raster/ResourceManager.h"
#include "game/level/Effects.h"
#include "game/level/InputProcess.h"
#include "game/level/LevelLand.h"
#include "game/level/NodeViews.h"
#include "game/sim/base/Flags.h"
#include "game/sim/level/LevelAi.h"
#include "game/squads/SquadView.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace kiln {
    class DisplayObject;
    class KeyboardDevice;
    class MouseDevice;
    class Sprite;
}

namespace takeover {
    class SpellInfo;
    class USpellButton;


    class HintLayer;
    class TOResManager;

    /// What a battle is made from.
    struct BattleDef {
        TOResManager* resources = nullptr;
        kiln::MouseDevice* mouse = nullptr;
        kiln::KeyboardDevice* keyboard = nullptr;
        std::shared_ptr<Combatant> player;
        std::vector<std::shared_ptr<Combatant>> enemyPlayers;
        int levelNum = 0;
        int levelUID = 99;                    ///< Which map ("Level<UID>Class").
        HintLayer* hintLayer = nullptr;
    };

    class Level : public LevelObserver {
    public:
        // Debug modes.
        static constexpr int ST_CHEAT_MODE = 2;
        static constexpr int ST_SHOW_ICON_TEXT = 8;
        static constexpr int ST_SHOW_UNIT_HEALTH = 16;
        static constexpr int ST_SHOW_HIT_LAYER = 32;
        static inline Flags mode{0};

        /// The battlefield is stored twice as tall as it is shown.

        [[nodiscard]] static bool isModeOn(int bits) { return mode.test(bits); }
        /// Land position of a marker clip.
        static Point2D getPosition(const kiln::DisplayObject& marker);

        /// Points every `distance` pixels along a polyline.
        static std::vector<Point2D> resamplePath(const std::vector<Point2D>& points, double distance);
        static Point2D convertToLandPoint(const Point2D& position);
        static Point2D convertToScreenPoint(const Point2D& position);

        /// Frame of the race in the HUD icons.
        static int raceIconIndex(Race race);

        /// Race number used in spell ids and assets.
        static int getRaceID(Race race);

        /// The battlefield is drawn squashed vertically by this factor.
        static constexpr double Y_KOEFF = LevelLogic::Y_KOEFF;

        Level() : battle_(std::make_shared<LevelAi>()) { battle_->setDisplay(this); }
        ~Level() override { battle_->setDisplay(nullptr); }

        /// The simulation this view shows.
        [[nodiscard]] LevelAi& battle() const { return *battle_; }

        void dispose() { customDispose(); }
        Level& initVisual(const BattleDef& def);

        // /----- SIGNALS -----/

        kiln::Signal<SquadView*> signalSquadBought;
        kiln::Signal<Squad*> signalSquadKilled;
        kiln::Signal<UnitView*> signalUnitAttack;

        /// The view of a stronghold, build place or chest of this battle, or nullptr.
        template <typename View>
        [[nodiscard]] std::shared_ptr<View> viewOf(const NodeContent* node) const {
            const auto found = nodeViews_.find(node);
            return found == nodeViews_.end() ? nullptr : std::dynamic_pointer_cast<View>(found->second);
        }

        void addNodeView(const NodeContent& node, std::shared_ptr<kiln::ILayerObject> view) { nodeViews_[&node] = std::move(view); }

        /// The view of a squad of this battle, or nullptr.
        [[nodiscard]] SquadView* viewOf(const Squad& squad) const;

        /// Drops the view of a disposed squad.
        void forgetSquad(const Squad& squad);

        kiln::Signal<KeyNode*> signalNodeCaptured;
        kiln::Signal<Combatant*, SupplyBuildingType> signalSupplyBuilt;
        kiln::Signal<const SpellInfo*> signalUltimateCast;
        kiln::Signal<> signalHealBanner;
        kiln::Signal<KeyNode*> signalNodeChecked;

        // /----- DISPLAY -----/

        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& view() const { return view_; }
        [[nodiscard]] kiln::Graphics& graphics() { return debugSprite_->graphics(); }
        [[nodiscard]] LevelLand& land() { return *land_; }
        [[nodiscard]] kiln::RasterGraphicLayer& rasterLayer() { return *rasterLayer_; }
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& iconLayer() const { return iconLayer_; }
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& cursorLayer() const { return cursorLayer_; }
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& frontLayer() const { return frontLayer_; }
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& topLayer() const { return topLayer_; }
        [[nodiscard]] HintLayer& hintLayer() { return *hintLayer_; }
        // Tooltip windows of the hint layer.
        [[nodiscard]] int hintBottomId() const { return hintBottom_; }
        [[nodiscard]] int hintOverPanelId() const { return hintOverPanel_; }
        [[nodiscard]] int hintUnitId() const { return hintUnit_; }
        [[nodiscard]] int hintSpellId() const { return hintSpell_; }
        [[nodiscard]] int hintUnit2Id() const { return hintUnit2_; }
        /// Puts the ground, the battlefield and the icons in the view.
        void assembleView();

        /// Changes the color of a location.
        void setLocationView(int location, int locationType);

        /// Is the hit mask pixel at (x, y) of that color? White = free ground,
        /// red = under a building.

        /// Draws roads and crossings, for debugging.
        void drawGraph();

        // /----- PLAYERS -----/

        [[nodiscard]] Combatant& player() { return *def_.player; }
        [[nodiscard]] int playerRaceIndex() const { return playerRaceIndex_; }
        /// Something changed that the HUD should show.
        [[nodiscard]] bool isStatsDirty() const { return statsDirty_; }
        void setStatsDirty(bool dirty) { statsDirty_ = dirty; }
        /// Can the player give orders to this race?.
        [[nodiscard]] bool isPlayerRace(Race race) const;
        [[nodiscard]] bool isPlayer(const CombatantKey* key) const;

        /// The mouse in land coordinates.
        [[nodiscard]] Point2D mouseLandPosition() const;
        void setPlayer(const std::shared_ptr<CombatantKey>& player);

        // /----- SQUADS AND EFFECTS -----/

        /// Buys a squad for a combatant.

        /// Creates a squad for free.

        /// Shows a timed effect.
        void addEffect(const std::shared_ptr<TimedEffect>& effect, int layer);

        /// Plays an animation once at a place.
        void playEffect(const std::string& key, double x, double y, int layer, int repeatCounter = -1, double delay = 0);

        /// Renders the animations a battle needs, beforehand.
        void precache(int levelNum);

        // /----- OVERRIDES -----/

        void onNodeCaptured(KeyNode& node) override;
        void onIncomes() override { statsDirty_ = true; }

    protected:
        void onNodeChecked(KeyNode& node, bool changed) override;
        void onSupplyBuilt(Combatant& owner, SupplyBuildingType type) override;
        void onSquadMade(const std::shared_ptr<Squad>& squad) override;
        void onSquadReady(Squad& squad) override;
        void onSquadBought(Squad& squad) override;
        void onBuildingRazed(NodeContent& place) override;
        void initVisualBlock(HintLayer* hintLayer);
        void disposeVisualBlock();
        void onSquadLeftNode(SquadView* squad);
        void listenSquad(SquadView& squad);
        void disposeSignals();
        void addPlayers();
        void showRazeEffect(const Point2D& position);
        [[nodiscard]] GraphNode* graphNodeOf(const NodeKey* node) { return node ? battle_->getGraphNodes().getObject(node) : nullptr; }
        static std::vector<std::string> spellEffectKeys(int spellId);
        void drawWay(const std::vector<Point2D>& wayPoints);

        BattleDef def_;
        std::shared_ptr<kiln::Sprite> view_;
        std::shared_ptr<LevelLand> land_;
        std::shared_ptr<kiln::RasterGraphicLayer> rasterLayer_;
        std::shared_ptr<kiln::Sprite> iconLayer_;
        std::shared_ptr<kiln::Sprite> cursorLayer_;
        std::shared_ptr<kiln::Sprite> debugSprite_;
        std::shared_ptr<kiln::Sprite> frontLayer_;
        std::shared_ptr<kiln::Sprite> topLayer_;
        std::shared_ptr<kiln::BitmapData> hitMask_;
        HintLayer* hintLayer_ = nullptr;
        int hintBottom_ = 0, hintOverPanel_ = 0, hintUnit_ = 0, hintSpell_ = 0, hintUnit2_ = 0;
        int playerRaceIndex_ = 0;
        bool statsDirty_ = false;
        std::map<int, std::shared_ptr<SquadView>> squadViews_; ///< By squad id.
        std::shared_ptr<LevelAi> battle_;
        std::map<const NodeContent*, std::shared_ptr<kiln::ILayerObject>> nodeViews_;

    public:
        /// True while the cursor is over a HUD button, so clicks don't reach
        /// the battlefield.
        static inline bool isCursorUnderButton = false;

        /// The spell of a race by its position in the spell bar.
        static const SpellInfo* spellInfo(int spellNum, Race race);

        /// Where the HUD tooltips go.
        static kiln::Rectangle hintRect() { return {480, 560, 310, 30}; }

        Level& init(const BattleDef& def);

        kiln::Signal<NodeContent*> signalNodeSelected;
        kiln::Signal<> signalSpellModeOff;
        kiln::Signal<Level*> signalStatsChanged;

        // The input processes, for the battle's chain.
        [[nodiscard]] IInputProcess* cursorProcess() const { return cursorProcess_.get(); }
        [[nodiscard]] IInputProcess* selectionProcess() const { return selectionProcess_.get(); }
        [[nodiscard]] IInputProcess* spellProcess() const { return spellProcess_.get(); }
        [[nodiscard]] IInputProcess* orderProcess() const { return orderProcess_.get(); }

        /// Enters aiming mode with the player's spell of a spell bar button.
        void selectSpellButton(int buttonId);
        [[nodiscard]] bool hasSpell(int buttonId);
        void startAiming(std::shared_ptr<Spell> spell);
        void stopAiming();
        [[nodiscard]] bool canCast() const { return spellCursorActive_ && hasCursorIcon(); }
        [[nodiscard]] bool isDraggingOrder() const { return draggingOrder_; }
        /// Selecting with a frame on empty ground.
        [[nodiscard]] bool isFraming() const { return framing_ && objectUnderMouse_ == nullptr; }
        void setUltimateIcon(USpellButton& button);
        [[nodiscard]] const SpellInfo* playerSpell(int buttonId);
        void cancelSpell() { stopAiming(); }

        void update(double dt);
        void onSpellCast() override { statsDirty_ = true; }
        void onSquadKilled(Squad& squad) override;

    protected:
        void customDispose();
        void onSplash(const SplashArea& area, const ArmyStat* attacker) override;
        void onStatisticsChanged() override { signalStatsChanged.dispatch(this); }

        // Spell display.
        void playSpellSound(const SpellInfo& spell) override;
        void showEffect(const std::string& clip, const Point2D& at, bool onGround = false) override;
        void showExplosion(const std::string& clip, const Point2D& at) override;
        void showAnimation(const std::string& clip, const Point2D& at, double seconds) override;
        void showBanner(const Spell& spell) override;
        void onBannerRaised(const Spell& spell) override;
        void showFireball(const Point2D& at, double delay, double seconds) override;
        void showFireballLanded(const Point2D& at) override;
        void showIceBlast(const Spell& spell, double seconds) override;
        void announceUltimate(Combatant& caster, const SpellInfo& ultimate) override;
        void onUltimateReleased(const SpellInfo* ultimate) override;
        void onSquadSpawned(Squad& squad) override;
        void showAvatar(Squad& avatar) override;
        void onSquadIconEvent(const SquadKey* squad, int type);

    private:

        /// An explosion with its crater.
        void explosion(const std::string& key, int x, int y, int repeatCount = 1);
        void attachLight(UnitView& view, const std::string& key, bool above = true);

        // Spells.
        AnimEffectDef animDef(const std::string& key, double spellTime, int x, int y);
        void groundAura(const std::string& key, double spellTime, int x, int y);
        void onAuraRemoved(kiln::Disposable*);

        void initProcesses();
        void disposeProcesses();

        // Cursor.
        void initCursor();
        void disposeCursor();
        bool processCursor(double dt, bool locked);
        [[nodiscard]] bool cursorOnFreeGround() const { return cursorHitColor_ == 0xFFFFFF; }
        [[nodiscard]] bool cursorOnForbidden() const { return cursorHitColor_ == 0x0000FF; }
        [[nodiscard]] kiln::SpriteAnimation& cursorIcon() const { return *cursorIcons_[static_cast<std::size_t>(cursorIconId_)]; }
        [[nodiscard]] bool hasCursorIcon() const { return cursorIconId_ >= 0; }
        void showCursorIcon(int id);
        int addCursorIcon(const std::string& key);
        void moveCursorIconToMouse();
        void moveCursorIcon(double x, double y);

        // Selection.
        void initSelection();
        void disposeSelection();
        bool processSelection(double dt, bool locked);
        void resetSelection();

        // Spells.
        void initSpells();
        void disposeSpells();
        bool processSpells(double dt, bool locked);
        void aimAtMouse();
        void setSpellCursor(bool enable);
        void showSpellCursor(const Spell& spell, bool active = true);

        // Orders.
        void initOrders();
        void disposeOrders();
        bool processOrders(double dt, bool locked);
        void resetOrders();
        void startFrame();
        void stopFrame();
        void updateFrame();
        void selectInFrame(const kiln::Rectangle& rect);
        void unselectAll();

        /// Sends the squad and the selected ones, staggered.
        void sendSelected(const Point2D& position, SquadView& squad);
        void drawOrderArrows(kiln::Graphics& graphics, SquadView& squad, const Point2D& aim);
        void clearIconEvent();
        [[nodiscard]] bool hasIconEvent() const { return iconEventSquad_ != nullptr; }
        void handleIconEvent(SquadView& squad);
        void highlightIcon(bool enable, SquadView* squad = nullptr);
        void startDrag(SquadView* squad);
        void stopDrag();
        [[nodiscard]] bool isDragging() const { return draggedSquad_ != nullptr; }
        [[nodiscard]] SquadView* draggedSquad();
        [[nodiscard]] SquadView* viewByKey(const SquadKey* key);
        void drawArrow(kiln::Graphics& graphics, const Point2D& from, const Point2D& to);
        bool sendSquad(SquadView* squad, const Point2D& target);
        void initPathPoints();
        void addPathPoint(const Point2D& point);
        void hidePathPoints();
        void disposePathPoints();

        /// Path from a squad to a point, drawn as dots.
        std::optional<std::vector<Point2D>> showPath(SquadView& squad, const Point2D& target);
        void showChestHint(ChestView& chest);
        void hideChestHint();
        void showSquadHint(SquadView& squad);
        void hideSquadHint();

        std::shared_ptr<kiln::ObjectUpdater> updater_;

        // Cursor.
        std::shared_ptr<FunctionProcess> cursorProcess_;
        std::uint32_t cursorHitColor_ = 0;
        int cursorIconId_ = -1;
        std::vector<std::shared_ptr<kiln::SpriteAnimation>> cursorIcons_;

        // Selection.
        std::shared_ptr<FunctionProcess> selectionProcess_;
        kiln::ILayerObject* selectedObject_ = nullptr;
        kiln::ILayerObject* objectUnderMouse_ = nullptr;

        // Spells.
        std::shared_ptr<FunctionProcess> spellProcess_;
        bool aiming_ = false;
        std::shared_ptr<Spell> currentSpell_;
        bool spellCursorActive_ = false;

        // Orders.
        std::shared_ptr<FunctionProcess> orderProcess_;
        bool ordersEnabled_ = true;
        const SquadKey* iconEventSquad_ = nullptr;
        int iconEventType_ = -1;
        kiln::DisplayObject* highlightedIcon_ = nullptr;
        std::vector<swf::Filter> savedIconFilters_;
        const SquadKey* draggedSquad_ = nullptr;
        int iconGoPath_ = -1;
        int iconGoPathOff_ = -1;
        int iconGoIn_ = -1;
        int iconAttack_ = -1;
        Point2D aimPosition_;
        Point2D targetPosition_;
        std::vector<swf::Filter> selectionFilters_;
        std::vector<swf::Filter> overFilters_;
        bool draggingOrder_ = false;
        bool framing_ = false;
        kiln::Rectangle frame_;
        std::vector<std::shared_ptr<kiln::RasterSprite>> pathPoints_;
        int pathPointCount_ = 0;
        bool chestHintShown_ = false;
        SquadView* hintSquad_ = nullptr;
    };

} // namespace takeover
