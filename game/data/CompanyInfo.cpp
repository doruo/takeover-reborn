#include "game/data/CompanyInfo.h"

#include "game/data/GameData.h"

#include <algorithm>
#include <vector>

namespace takeover {

    std::optional<CompanyInfo> CompanyInfo::make(int id) {
        if (id < 0 || id >= COMPANY_COUNT)
            return std::nullopt;

        return CompanyInfo(id);
    }

    int CompanyInfo::raceIconFrame(Race race) {
        switch (race) {
        case Race::TheKhaganate: return 2;
        case Race::TheCult: return 3;
        case Race::TheEmpire: return 4;
        default: return 1;
        }
    }

    Race CompanyInfo::getRace() const { return GameData::get().campaigns[static_cast<std::size_t>(id_)].race; }

    namespace XPConverter {

        namespace {
            const std::vector<std::uint32_t>& rankTable() { return GameData::get().rankXp; }
        }

        int rankCount() { return static_cast<int>(rankTable().size()); }

        std::uint32_t rankOf(std::uint32_t xp) {
            std::uint32_t rank = 0;
            while (rank < rankTable().size() && xp >= rankTable()[rank])
                ++rank;

            return rank + 1;
        }

        std::uint32_t xpForRank(std::uint32_t rank) { return rank <= 1 ? 0 : rankTable()[rank - 2]; }

        std::uint32_t clampXp(std::uint32_t xp) { return std::min(xp, xpForRank(static_cast<std::uint32_t>(rankCount()))); }

        std::uint32_t rankSpan(std::uint32_t totalXp) {
            const std::uint32_t rank = rankOf(totalXp);
            if (rank >= static_cast<std::uint32_t>(rankCount()))
                return 0;

            return xpForRank(rank + 1) - xpForRank(rank);
        }

        std::uint32_t xpInRank(std::uint32_t totalXp) {
            const std::uint32_t rank = rankOf(totalXp);
            if (rank >= static_cast<std::uint32_t>(rankCount()))
                return 0;

            return totalXp - xpForRank(rank);
        }

    } // namespace XPConverter

} // namespace takeover
