// GameBattle.h - a battle in progress.
//
// Owns the Level and the HUD (GamePanel, WindowController). Every frame it
// hands the input to the processes in order - panel, building windows,
// cursor, selection, spells, orders - where the first that uses it locks
// it for the others. Space or Escape reset them all. It also scripts the
// two tutorial missions, announcing their steps to the HelpScreen.
#pragma once

#include "engine/core/Signal.h"
#include "game/StateManager.h"
#include "game/hud/GamePanel.h"
#include "game/level/Level.h"

#include <memory>
#include <string>
#include <vector>

namespace takeover {

    class StrongholdView;
    class Level;
    class WindowController;
    struct WindowInfo;

    class GameBattle : public GameState, public IResourceSource {
    public:
        // Tutorial steps (dispatched by signalTutorialEvent).
        static constexpr const char* EVENT_LVL1_CASTLE_CLICKED = "evnt1_castleClicked";
        static constexpr const char* EVENT_LVL1_CASTLE_MENU_CLOSES = "evnt1_castleMenuClosed";
        static constexpr const char* EVENT_LVL1_GUARDS_PURCHASING_STARTED = "evnt1_guardsPurchasingStarted";
        static constexpr const char* EVENT_LVL1_GUARDS_PURCHASING_FINISHED = "evnt1_guardsPurchasingFinished";
        static constexpr const char* EVENT_LVL1_ENEMY_SQUAD_DESTROYED = "evnt1_enemySquadDestroyed";
        static constexpr const char* EVENT_LVL1_TOWN_SEIZED = "evnt1_townSiezed";
        static constexpr const char* EVENT_LVL2_FARM_CONSTRUCTION_STARTED = "evnt2_farmConstructionStarted";
        static constexpr const char* EVENT_LVL2_FARM_CONSTRUCTION_FINISHED = "evnt2_farmConstructionFinished";
        static constexpr const char* EVENT_LVL2_SQUAD_PURCHASING_STARTED = "evnt2_squadPurchasingStarted";
        static constexpr const char* EVENT_LVL2_FIGHT_WITH_OGRE_STARTED = "evnt2_fightWithOgreStarted";
        static constexpr const char* EVENT_LVL2_FIGHT_WITH_OGRE_FINISHED = "evnt2_fightWithOgreFinished";
        static constexpr const char* EVENT_LVL2_BANNER_SET = "evnt2_bannerSet";
        static constexpr const char* EVENT_LVL2_MAGIC_TOWER_SEIZED = "evnt2_magicTowerSiezed";
        static constexpr const char* EVENT_LVL2_ULTIMATE_CAST = "evnt2_ultimateCast";
        static constexpr const char* EVENT_LVL2_CASTLE_SEIZED = "evnt2_castleSiezed";

        explicit GameBattle(const BattleDef& def);
        ~GameBattle() override;

        kiln::Signal<std::shared_ptr<MissionResult>> signalMissionOver;
        kiln::Signal<> signalMenu;
        kiln::Signal<> signalHelp;
        kiln::Signal<std::string> signalTutorialEvent;

        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& image() const { return image_; }
        [[nodiscard]] std::shared_ptr<MissionResult> missionStats() const;
        [[nodiscard]] kiln::Signal<Level*>& signalStatsChanged();
        void update(double timeElapsed) override;

        // IResourceSource
        [[nodiscard]] int getGold() const override;
        [[nodiscard]] int getGoldSpeed() const override;
        [[nodiscard]] int getArmyPower() const override;
        [[nodiscard]] int getSupplyPower() const override;
        [[nodiscard]] int getGoldForSupply() const override;
        [[nodiscard]] int getMana() const override;
        [[nodiscard]] int getManaSpeed() const override;
        [[nodiscard]] double getUltimateFactor() const override;

    protected:
        void customDispose() override;

    private:
        void initVisualBlock();
        void disposeVisualBlock();
        void initProcesses();
        void processInput(double dt);
        [[nodiscard]] bool isMissionOver() const;
        void initHud();
        void disposeHud();
        void updateHud(double dt);
        void onMenuButton(int id);
        void onSpellButton(int id);
        void onUltimateButton(int id);
        void onSpellModeOff();
        void onNodeSelected(NodeContent* node);

        // Tutorials.
        void startTutorials();
        void stopTutorials();
        void enableSpells(bool enable);
        [[nodiscard]] bool isOwnCastle(NodeContent* node) const;
        void onWindowOpened_Tutorial1(WindowInfo* info);
        void onWindowClosed_Tutorial1(WindowInfo* info);
        void onBuySquad_Tutorial1(SquadView* squad);
        void onKillSquad_Tutorial1(Squad* squad);
        void onKeyNodeCaptured_Tutorial1(KeyNode* node);
        void onSupplyBuilt_Tutorial2(Combatant* owner, SupplyBuildingType type);
        void onBuySquad_Tutorial2(SquadView* squad);
        void onUnitAttack_Tutorial2(UnitView* view);
        void onKillSquad_Tutorial2(Squad* squad);
        void onHealBanner_Tutorial2();
        void onKeyNodeCaptured_Tutorial2(KeyNode* node);
        void onTowerChecked_Tutorial2(KeyNode* node);
        void onUltimateCast_Tutorial2(const SpellInfo* spell);

        BattleDef def_;
        std::shared_ptr<kiln::Sprite> image_;
        std::shared_ptr<Level> level_;
        std::vector<IInputProcess*> processes_;
        int speed_ = 1;                       ///< Time factor.
        std::shared_ptr<kiln::Sprite> hud_;
        std::shared_ptr<GamePanel> panel_;
        std::shared_ptr<WindowController> windows_;
        Squad* tutor1EnemySquad_ = nullptr;
        KeyNode* tutor1EnemyTown_ = nullptr;
        std::vector<std::shared_ptr<Spell>> savedSpells_;
    };

} // namespace takeover
