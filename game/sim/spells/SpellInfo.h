// SpellInfo.h - the spells read from data/spells.json, and a spell owned by
// a combatant, with its edict bonuses applied.
#pragma once

#include "game/sim/base/Point2D.h"
#include "game/sim/battle/Race.h"

#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace takeover {

    class EdictBonuses;

    class SpellInfo {
    public:
        static constexpr int TYPE_SPELL = 0;
        static constexpr int TYPE_BANNER = 1;
        static constexpr int TYPE_ULTIMATE = 2;

        virtual ~SpellInfo() = default;

        int id = 0;      ///< Position in data/spells.json, which sets the icon frames.
        std::string key; ///< The id of data/spells.json ("ice_blast").
        int level = 0;   ///< Position in the race's spell bar (1..4).
        std::string name;
        Race race = Race::Westaria;
        int type = TYPE_SPELL;
        int cost = 0;    ///< Mana.
        int radius = 0;
        double power = 0;
        double time = 0; ///< Duration in seconds.
        std::string hint;

        // Edict values (Bonus indexes, -1 for none).
        int unlockEdict = -1;   ///< Makes the spell available.
        int powerEdict = -1;    ///< Raises the power, in percent.
        int durationEdict = -1; ///< Added to the time.

        std::string effect;       ///< What casting does, see Level::castSpell.
        std::string bannerAura;   ///< Clips and kind of a banner.
        std::string bannerFlag;
        std::string bannerKind;
        std::string summon;       ///< Unit id of a summon.
        std::string sound;        ///< See SoundConst::playSpell.
        std::string aiTarget;     ///< See LevelAi::chooseSpellTarget.
        std::vector<std::string> clips; ///< Effects rendered before the battle.
        std::string announcement;       ///< Clip shown before an ultimate power strikes.

        void copyFrom(const SpellInfo& other) { *this = other; }

        /// Registers a spell, its id is its position.
        static void add(SpellInfo spell);

        /// Every spell, in id order.
        static const std::vector<const SpellInfo*>& all();

        /// The spell with this key. Throws std::out_of_range if there is none.
        static const SpellInfo& get(std::string_view key);
    };

    class Spell : public SpellInfo {
    public:
        Spell() = default;
        Spell(const SpellInfo& info, const EdictBonuses* bonuses);

        Point2D position;

        /// The spell with this id, or nullptr.
        static const SpellInfo* byId(int id);
        void applyBonuses(const SpellInfo& info, const EdictBonuses& bonuses);
        void copyFrom(const Spell& other);
    };

} // namespace takeover
