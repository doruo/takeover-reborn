#include "game/sim/battle/ArmyStat.h"

#include "game/sim/battle/Combatant.h"

#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace takeover {

    namespace {

        /// race table index -> unit type -> tier -> kind.
        std::map<int, std::map<int, std::map<int, ArmyStat*>>>& table() {
            static std::map<int, std::map<int, std::map<int, ArmyStat*>>> stats;
            return stats;
        }

        /// Splits "Charge 2;Undead" into its abilities.
        std::vector<std::string> splitAbilities(const std::string& abilities) {
            std::vector<std::string> parts;
            std::stringstream stream(abilities);

            for (std::string part; std::getline(stream, part, ';');)
                parts.push_back(part);

            return parts;
        }

    } // namespace

    std::deque<ArmyStat>& ArmyStat::all() {
        static std::deque<ArmyStat> stats;
        return stats;
    }

    ArmyStat& ArmyStat::add(ArmyStat stat) {
        ArmyStat& added = all().emplace_back(std::move(stat));
        table()[Combatant::raceTableIndex(added.side)][unit_types::toInt(added.unitType)][added.techLevel] = &added;
        return added;
    }

    ArmyStat& ArmyStat::get(std::string_view id) {
        for (ArmyStat& stat : all())
            if (stat.id == id)
                return stat;

        throw std::out_of_range("no unit " + std::string(id));
    }

    ArmyStat* ArmyStat::find(Race race, UnitType type, int tier) {
        auto& byType = table()[Combatant::raceTableIndex(race)][unit_types::toInt(type)];
        const auto it = byType.find(tier);
        return it == byType.end() ? nullptr : it->second;
    }

    bool ArmyStat::hasAbility(const std::string& ability, const std::string& abilities) {
        for (const std::string& entry : splitAbilities(abilities))
            if (entry.substr(0, entry.find(' ')) == ability)
                return true;

        return false;
    }

} // namespace takeover
