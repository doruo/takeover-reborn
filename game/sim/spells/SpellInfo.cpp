#include "game/sim/spells/SpellInfo.h"

#include "engine/core/As3.h"
#include "game/sim/battle/Edicts.h"

#include <stdexcept>

namespace takeover {

    namespace {

        std::deque<SpellInfo>& storage() {
            static std::deque<SpellInfo> spells;
            return spells;
        }

        std::vector<const SpellInfo*>& registry() {
            static std::vector<const SpellInfo*> spells;
            return spells;
        }

    } // namespace

    void SpellInfo::add(SpellInfo spell) {
        spell.id = static_cast<int>(registry().size());
        registry().push_back(&storage().emplace_back(std::move(spell)));
    }

    const std::vector<const SpellInfo*>& SpellInfo::all() { return registry(); }

    const SpellInfo& SpellInfo::get(std::string_view key) {
        for (const SpellInfo* spell : registry())
            if (spell->key == key)
                return *spell;

        throw std::out_of_range("no spell " + std::string(key));
    }

    Spell::Spell(const SpellInfo& info, const EdictBonuses* bonuses) {
        SpellInfo::copyFrom(info);

        if (bonuses != nullptr)
            applyBonuses(info, *bonuses);
    }

    const SpellInfo* Spell::byId(int spellId) {
        const auto& spells = all();
        return spellId >= 0 && spellId < static_cast<int>(spells.size()) ? spells[static_cast<std::size_t>(spellId)] : nullptr;
    }

    void Spell::applyBonuses(const SpellInfo& info, const EdictBonuses& bonuses) {
        if (type == TYPE_BANNER)
            time *= bonuses.factor(Bonus::BANNERS_DURATION);

        if (info.powerEdict >= 0)
            power *= bonuses.factor(info.powerEdict);

        if (info.durationEdict >= 0)
            time += bonuses.value(info.durationEdict);

        cost = static_cast<int>(kiln::as3::round(cost * bonuses.factor(Bonus::SPELLS_COST)));
    }

    void Spell::copyFrom(const Spell& other) {
        SpellInfo::copyFrom(other);
        position.copyFrom(other.position);
    }

} // namespace takeover
