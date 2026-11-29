#include "game/data/LevelInfo.h"

#include "game/progress/LevelProgress.h"
#include "game/sim/battle/Combatant.h"
#include "game/sim/battle/MissionStats.h"

#include <cmath>

namespace takeover {

    std::optional<LevelInfo> LevelInfo::make(int companyId, int levelNum) {
        const auto& campaigns = GameData::get().campaigns;

        if (companyId < 0 || companyId >= static_cast<int>(campaigns.size()))
            return std::nullopt;

        const auto& levels = campaigns[static_cast<std::size_t>(companyId)].levels;

        if (levelNum < 0 || levelNum >= static_cast<int>(levels.size()))
            return std::nullopt;

        return LevelInfo(companyId, levelNum, levels[static_cast<std::size_t>(levelNum)]);
    }

    int LevelInfo::rankFor(const MissionResult& result) const {
        const double time = std::floor(result.missionTime);

        if (result.missionOverStatus != MissionResult::VICTORY)
            return LevelProgress::RANK_NEW;

        if (time <= goldTime())
            return LevelProgress::RANK_GOLD;

        return time <= silverTime() ? LevelProgress::RANK_SILVER : LevelProgress::RANK_BRONZE;
    }

    std::vector<std::shared_ptr<Combatant>> LevelInfo::enemyPlayers() const {
        std::vector<std::shared_ptr<Combatant>> enemies;

        for (const GameData::Enemy& enemy : data_->enemies) {
            EdictBonuses edicts = EdictTree::forRace(enemy.race).buildBonuses();

            for (const auto& [bonus, value] : enemy.edicts)
                edicts.set(bonus, value);

            enemies.push_back(std::make_shared<Combatant>(std::make_shared<CombatantKey>(), enemy.race, edicts));
        }

        return enemies;
    }

} // namespace takeover
