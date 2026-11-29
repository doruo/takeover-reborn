// LevelInfo.h - a mission of a campaign, as read from data/campaigns.json.
#pragma once

#include "game/data/GameData.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace takeover {

    class Combatant;
    struct MissionResult;

    class LevelInfo {
    public:
        /// Nothing for a campaign or mission that doesn't exist.
        static std::optional<LevelInfo> make(int companyId, int levelNum);

        [[nodiscard]] int companyId() const { return companyId_; }
        [[nodiscard]] int levelNum() const { return levelNum_; }
        [[nodiscard]] int globalId() const { return data_->map; } ///< The level clip, Level<N>Class.
        [[nodiscard]] const std::string& caption() const { return data_->caption; }
        [[nodiscard]] std::string description() const { return "   " + data_->text; } ///< Indented like a paragraph.
        [[nodiscard]] int xpReward() const { return data_->xp; }
        [[nodiscard]] int startGold() const { return data_->startGold; }
        [[nodiscard]] double goldTime() const { return GameData::get().goldTime; }
        [[nodiscard]] double silverTime() const { return GameData::get().silverTime; }

        /// Medal earned by a mission result (LevelProgress::RANK_*).
        [[nodiscard]] int rankFor(const MissionResult& result) const;

        /// The computer players of this mission, with their edicts.
        [[nodiscard]] std::vector<std::shared_ptr<Combatant>> enemyPlayers() const;

    private:
        LevelInfo(int companyId, int levelNum, const GameData::Level& data)
            : companyId_(companyId), levelNum_(levelNum), data_(&data) {}

        int companyId_;
        int levelNum_;
        const GameData::Level* data_;
    };

} // namespace takeover
