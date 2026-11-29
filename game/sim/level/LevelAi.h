// LevelAi.h - the computer players.
//
// Once per second, every combatant gets its incomes, and every computer
// combatant:
//   - sends surplus defenders to the most interesting stronghold,
//   - builds farms, mines and obelisks when short of supply, gold or mana,
//   - recruits a squad in its most threatened stronghold,
//   - casts a spell where it hurts most (every 2 s at most),
//   - unleashes its ultimate power when the situation calls for it.
#pragma once

#include "game/sim/level/LevelLogic.h"

namespace takeover {

    class LevelAi : public LevelLogic {
    public:
        LevelAi() = default;
        explicit LevelAi(std::shared_ptr<MissionResult> result) : LevelLogic(std::move(result)) {}

        bool updateComputerPlayers(double dt);
        bool updateIncomes(double dt);

        /// Sends idle scouts of computer players to their nearest stronghold.
        void sendScoutsHome();

        /// No computer player at all.
        bool aiDisabled = false;

        /// Computer players build nothing.
        bool aiBuildDisabled = false;

        /// The computer also plays the player's side (--autoplay).
        static inline bool autoplay = false;

    public: // (all public in the original, the level and the battle use them)
        void customUpdate(double dt) override;

        // Hooks for the presentation, which creates the visible objects.
        // / Open ground at `point`?
        [[nodiscard]] bool isOpenGround(const Point2D& point) const {
            return isHitColor(static_cast<int>(point.x), static_cast<int>(point.y));
        }

        void sendSurplusDefenders(Combatant& combatant);
        void buildSupply(Combatant& combatant);
        void buildSupplyOfType(Combatant& combatant, SupplyBuildingType type);
        void recruit(Combatant& combatant);
        void castSpells(Combatant& combatant, double dt);
        void tryUltimate(Combatant& combatant);
        void ultimateEmpire(Combatant& combatant);       ///< 3+ attackable living enemies
        void ultimateWestaria(Combatant& combatant) { castUltimateSpell(combatant); }
        void ultimateKhaganate(Combatant& combatant);    ///< Outnumbered
        void ultimateCult(Combatant& combatant);         ///< 6+ enemy squads

        // /----- SPELLS (LevelSpells.cpp) -----/

        void castSpell(const Spell* spell, Combatant* combatant) override;
        void castUltimateSpell(Combatant& combatant) override;

        /// The ultimate power of a race, or nullptr.
        static const SpellInfo* ultimateOf(Race race);

        /// A new squad put in the battle at `position`.
        std::shared_ptr<Squad> spawnSquad(const Point2D& position, Combatant& combatant, const ArmyStat& stat);

        /// Sends `squad` from `node` to the nearest stronghold worth it.
        KeyNode* sendFrom(KeyNode& node, Squad& squad);

        /// The nearest enemy or ruined stronghold.
        KeyNode* nearestTarget(KeyNode& node);

        /// The own stronghold with most enemies around.
        KeyNode* mostThreatenedNode(Combatant& combatant);

        /// Where to cast a spell, by spell.
        std::shared_ptr<Spell> chooseSpellTarget(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetEnemyNodeOfFightingSquad(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetNowhere(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetOwnFightingSquad(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetEnemySquad(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetEnemyFightingOwn(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetBraveEnemy(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetShakenOwn(const Spell& spell, Combatant& combatant);
        std::shared_ptr<Spell> targetWoundedOwn(const Spell& spell, Combatant& combatant);

        /// Centre of a squad's living soldiers, possibly moved to a free spot.
        Point2D squadCentre(Squad& squad, bool findEmptySpot = false);

        /// The way out of a stronghold.
        Point2D exitPoint(KeyNode& node);
        static double squadWeight(const Squad& squad);
        static int defendersHP(const KeyNode& node);

    private:
        void releaseUltimate(Combatant& combatant);
        const SpellInfo* releaseCallOfTheGrave(Combatant& combatant); ///< Enemies join the Empire.
        const SpellInfo* releaseTransformation(Combatant& combatant); ///< Half the enemies die.
        const SpellInfo* releaseAdvent(Combatant& combatant);         ///< The avatar.
        const SpellInfo* releaseCataclysm();                          ///< Fireballs.
        void fireballLanded(const Point2D& position);
        void bannerSpell(const Spell& spell, Combatant& combatant);
        void bannerAura(const Spell& spell, Race race);
        void summonFrom(const Spell& spell, Combatant& combatant, const ArmyStat& stat);
        void raiseDead(const Spell& spell, Combatant& combatant);
        void disentomb(const Spell& spell, Combatant& combatant);
        void stoneWorms(const Spell& spell, Combatant& combatant);
        void wormStrike(const Spell& spell, Combatant& combatant);
        void lordsJudgement(const Spell& spell);
        void frostEnchantment(const Spell& spell, Combatant& combatant);
        void iceBlast(const Spell& spell);
        void iceBlastLanded(const Spell& spell);
        void terror(const Spell& spell, Combatant& combatant);

        /// Unit types among `wanted` this combatant can buy now.
        std::vector<int> affordableTypes(Combatant& combatant, const std::vector<int>& wanted);

        /// Values of `a` also in `b`, in `a` order.
        static std::vector<int> intersect(const std::vector<int>& a, const std::vector<int>& b);

        /// An enemy of the combatant, not a bandit.
        static bool isRealEnemy(const Combatant& combatant, const Squad& squad);
    };

} // namespace takeover
