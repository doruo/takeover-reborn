// ArmyStat.h - the statistics of a kind of squad, read from data/units.json.
//
// Every kind is registered in a table indexed by race, unit type and tier,
// which is how a combatant finds "its" archers of tier 2. Code that needs a
// precise kind asks for it by id, ArmyStat::get("ogre").
#pragma once

#include "game/sim/battle/Race.h"

#include <array>
#include <deque>
#include <memory>
#include <string>
#include <string_view>

namespace kiln {
    class INameModifier;
}

namespace takeover {


    class ArmyStat {
    public:
        /// The sound names of SoundConst, one per event.
        struct Sounds {
            std::string attack, shoot, hit, death, send, cry;
        };

        std::string id;
        std::string name;
        Race side = Race::Westaria;
        UnitType unitType = UnitType::Infantry;
        int techLevel = 1;        ///< Tier 1..3.
        int hp = 0;
        int unitsCount = 0;
        int dmgMin = 0;
        int dmgMax = 0;
        int attackSpeed = 0;
        int range = 0;            ///< 0 for melee squads.
        int meleePenalty = 0;
        int morale = 0;
        int speed = 0;
        int cost = 0;
        int upkeep = 0;           ///< Supply used.
        std::string abilities;    ///< Names with an optional value, separated by semicolons ("Charge 2;Undead").
        bool giant = false;       ///< Large body, longer melee reach.

        // Edicts that only change this kind (Bonus indexes, -1 for none).
        int costEdict = -1;
        int extraUnitsEdict = -1;
        int regenerationEdict = -1;

        // Animation.
        int animFrames = 0;       ///< Phases of the battle clips, 0 for the older art set.
        double animScale = 1;
        double attackAnimFactor = 0.75; ///< Scales the attack animation speed.
        int distAttackStartHeight = 0;
        int radAfterShowBullet = 0;
        double baseSpeedAnimWalk = 11;
        double missileTime = 5;   ///< Missile flight time in tenths of a second.
        std::shared_ptr<kiln::INameModifier> animModifier; ///< Naming rule of the battle clips.

        /// Length in seconds of the two attack animations, by facing (down,
        /// left, up, right), 0 when unknown. Measured on the clips at startup.
        /// Blows land at a fixed point of the animation, so they set the pace
        /// of a fight.
        std::array<std::array<double, 4>, 2> attackSeconds{};

        /// Does the unit have a second melee attack animation?
        [[nodiscard]] bool hasSecondAttack() const { return animModifier == nullptr || animFrames > 3; }

        Sounds sounds;

        /// Registers a kind. A later kind with the same (race, type, tier)
        /// replaces the earlier one in the table.
        static ArmyStat& add(ArmyStat stat);

        /// Every kind, in the order of the data file.
        static std::deque<ArmyStat>& all();

        /// The kind with this id. Throws std::out_of_range if there is none.
        static ArmyStat& get(std::string_view id);

        /// The kind registered for (race, unit type, tier), or nullptr.
        static ArmyStat* find(Race race, UnitType type, int tier);

        /// Does the abilities string contain this ability?
        static bool hasAbility(const std::string& ability, const std::string& abilities);
        [[nodiscard]] bool hasAbility(const std::string& ability) const { return hasAbility(ability, abilities); }
    };

} // namespace takeover
