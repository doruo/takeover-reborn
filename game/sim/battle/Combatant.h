// Combatant.h - one side of a battle: its treasury, mana, supply, spells,
// ultimate power and mission statistics.
//
// The level logic recomputes the incomes every second from the strongholds
// the combatant owns (setIncome) and then calls tick(), which adds them.
#pragma once

#include "game/sim/base/TypedKey.h"
#include "game/sim/battle/ArmyStatBonus.h"
#include "game/sim/battle/Edicts.h"
#include "game/sim/battle/MissionStats.h"
#include "game/sim/battle/Race.h"
#include "game/sim/level/SupplyBuildingType.h"

#include <memory>
#include <string>
#include <vector>

namespace takeover {

    class ArmyStat;
    class KeyNode;
    class Spell;
    class SpellInfo;
    class Squad;

    /// The key identifying a combatant.
    class CombatantKey : public TypedKey {
    public:
        CombatantKey() : TypedKey("cmbtnt") {}
    };

    class Combatant {
    public:
        static constexpr int MAX_MANA = 500;

        Combatant(std::shared_ptr<CombatantKey> description, Race race, const EdictBonuses& bonuses);

        // /----- STATIC TABLES -----/

        static std::uint32_t raceColor(Race race);
        static std::string raceName(Race race);

        /// Index of the race in the army table.
        static int raceTableIndex(Race race);
        static Race raceFromTableIndex(int index);
        static constexpr int RACE_COUNT = 5;
        static constexpr int TIER_COUNT = 3;

        /// The edict-dependent modifiers of a unit kind.
        static ArmyStatBonus makeArmyStatBonus(const ArmyStat& stat, const EdictBonuses& bonuses);

        /// The four spells of a race, by level.
        static std::vector<const SpellInfo*> raceSpells(Race race);

        /// > 0 when the edicts unlocked the spell.
        static int spellUnlockValue(const SpellInfo* spell, const EdictBonuses& bonuses);

        // /----- IDENTITY -----/

        std::shared_ptr<CombatantKey> description;
        EdictBonuses bonuses;
        std::shared_ptr<MissionStats> missionStats;

        [[nodiscard]] Race getRace() const { return race_; }
        [[nodiscard]] std::uint32_t getColor() const { return raceColor(race_); }
        [[nodiscard]] bool isOwnSquad(const Squad& squad) const;
        [[nodiscard]] bool ownsKeyNode(const KeyNode& node) const;

        // /----- ECONOMY -----/

        [[nodiscard]] int getGold() const { return gold_; }
        [[nodiscard]] int getMana() const { return mana_; }
        [[nodiscard]] int getManaSpeed() const { return manaSpeed_; }
        [[nodiscard]] int getSupplyPower() const { return supplyPower_; }
        [[nodiscard]] int getArmyPower() const { return armyPower_; }
        [[nodiscard]] int getFreeSupply() const { return getSupplyPower() - getArmyPower(); }
        [[nodiscard]] int getBaseGoldSpeed() const { return goldSpeed_; }

        /// Gold per second after the "troops supply" penalty, which grows with
        /// the number of squads.
        [[nodiscard]] int getGoldSpeed() const;
        [[nodiscard]] int getGoldForSupply() const { return getBaseGoldSpeed() - getGoldSpeed(); }

        /// The penalty in percent, for the HUD.
        [[nodiscard]] int getSupplyModifierPercent() const;
        [[nodiscard]] int getSupplyCost(SupplyBuildingType type) const;

        void addGold(int amount);
        void addMana(int amount);
        void spendGold(int amount);

        /// Called every second: adds the incomes.
        void tick();

        /// Incomes computed by the level from the owned strongholds.
        void setIncome(int goldSpeed, int supplyPower, int armyPower, int manaSpeed, int ultimateChargeSpeed);

        // /----- ARMY -----/

        /// Tier of a unit type given by the edicts.
        [[nodiscard]] int getTier(UnitType type) const;

        /// The squad kind this combatant recruits for a unit type.
        [[nodiscard]] ArmyStat* getArmyStat(UnitType type) const;
        [[nodiscard]] ArmyStatBonus getArmyStatBonus(const ArmyStat& stat) const { return makeArmyStatBonus(stat, bonuses); }

        /// Price of a squad, with the undead discount.
        [[nodiscard]] int getUnitCost(const ArmyStat& stat) const;
        [[nodiscard]] bool canBuy(const ArmyStat& stat) const;

        void buySquad(Squad& squad);

        [[nodiscard]] int getSquadsCount() const { return squadsCount_; }
        void setSquadsCount(int count) { squadsCount_ = count; }
        void incrementSquadsCount() { ++squadsCount_; }

        // /----- STRONGHOLDS -----/

        [[nodiscard]] const std::vector<std::shared_ptr<KeyNode>>& getKeyNodes() const { return keyNodes_; }

        void setKeyNodes(std::vector<std::shared_ptr<KeyNode>> nodes);
        bool upgradeKeyNode(KeyNode& node);
        void buildSupplyBuilding(SupplyBuildingType type);

        // /----- SPELLS -----/

        [[nodiscard]] const std::vector<std::shared_ptr<Spell>>& getSpells() const { return spells_; }

        void castSpell(int cost);
        void castNormalSpell(int cost) { castSpell(cost); }
        void setBanner(int cost);
        void castUltimateSpell();

        /// Charge of the ultimate power, 0..1.
        [[nodiscard]] double getUSpeelFactor() const;

        // /----- STATISTICS EVENTS -----/

        void onEnemySquadKilled(Squad& squad);
        void recordSquadsOwned();
        void addChestGold(int amount);
        void onHeroicMode(Squad& squad);
        void recordBuildings(int villages, int mines, int obelisks);
        void onOwnSquadLost(Squad& squad);
        void onStrongholdLost();
        void onStrongholdSeized();

        // /----- AI AND CHEATS -----/

        double aiCooldown = 0; ///< Seconds before the AI acts again.

        void setSpellsForDebug(std::vector<std::shared_ptr<Spell>> spells) { spells_ = std::move(spells); } ///< __setSpells
        void setMana(int mana) { mana_ = mana; }
        void setGoldForDebug(int gold) { gold_ = gold; }
        void forceMaxUltimateTime() { ultimateCharge_ = ultimateChargeMax_; }
        void forceEnableUltimate(double factor = 1) { forcedUltimateFactor_ = factor; }

        void dispose();

    private:
        void initBonuses();
        void initSpells();
        [[nodiscard]] std::shared_ptr<Spell> makeSpell(const SpellInfo* info) const;

        Race race_;
        int gold_ = 0;
        int mana_ = 0;
        int goldSpeed_ = 0;
        int manaSpeed_ = 0;
        int supplyPower_ = 0;
        int armyPower_ = 0;
        int squadsCount_ = 0;
        double ultimateCharge_ = 0;
        double ultimateChargeMax_ = 200;
        int ultimateChargeSpeed_ = 0;
        double forcedUltimateFactor_ = 0;
        std::vector<std::shared_ptr<KeyNode>> keyNodes_;
        std::vector<std::shared_ptr<Spell>> spells_;
    };

} // namespace takeover
