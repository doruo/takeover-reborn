// CompanyProgress.h - a campaign in a profile: XP and rank, the medal of
// each mission, the edicts bought.
#pragma once

#include "game/data/CompanyInfo.h"
#include "game/progress/LevelProgress.h"
#include "game/sim/battle/Edicts.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace takeover {

    class Badges;
    class Combatant;
    class LevelInfo;

    class CompanyProgress {
    public:
        static constexpr int LEVEL_COUNT = 8;

        explicit CompanyProgress(int companyId = 0);

        [[nodiscard]] const CompanyInfo& info() const { return info_; }

        // /----- EXPERIENCE -----/

        [[nodiscard]] std::uint32_t xp() const { return xp_; }
        void setXp(std::uint32_t xp) { xp_ = XPConverter::clampXp(xp); }
        [[nodiscard]] int rank() const { return static_cast<int>(XPConverter::rankOf(xp_)); }
        [[nodiscard]] int xpInRank() const { return static_cast<int>(XPConverter::xpInRank(xp_)); }
        [[nodiscard]] int rankSpan() const { return static_cast<int>(XPConverter::rankSpan(xp_)); }

        // /----- MISSIONS -----/

        [[nodiscard]] std::vector<LevelProgress>& levels() { return levels_; }
        [[nodiscard]] const std::vector<LevelProgress>& levels() const { return levels_; }
        /// Mission chosen on the map, -1 before the first one.
        [[nodiscard]] int currentLevel() const { return currentLevel_; }
        void setCurrentLevel(int level) { currentLevel_ = level; }
        /// Has this campaign been started?
        [[nodiscard]] bool isStarted() const { return currentLevel_ >= 0; }
        [[nodiscard]] std::string curLevelGlobalID() const;
        [[nodiscard]] int levelCount() const { return static_cast<int>(levels_.size()); }
        /// Number of the first mission not yet won, 1-based.
        [[nodiscard]] int firstOpenLevelNumber() const;

        /// Missions won in a row from the first.
        [[nodiscard]] int completedCount() const;
        [[nodiscard]] int goldMedalCount() const;
        [[nodiscard]] bool isCompleted() const; ///< Last mission won.

        /// The victory screen hasn't been shown yet for a completed campaign.
        [[nodiscard]] bool shouldShowVictory() const { return !victoryShown_ && isCompleted(); }
        [[nodiscard]] bool victoryShown() const { return victoryShown_; }
        void markVictoryShown() { victoryShown_ = true; }

        // /----- EDICTS -----/

        [[nodiscard]] EdictTree& edicts() { return edicts_; }
        [[nodiscard]] const EdictTree& edicts() const { return edicts_; }
        /// Points the rank gives to spend on edicts.
        [[nodiscard]] int skillPoints() const;

        /// Points not spent yet.
        [[nodiscard]] int freeSkillPoints() const { return skillPoints() - edicts_.totalPoints(); }

        /// The player for a mission of this campaign.
        [[nodiscard]] std::shared_ptr<Combatant> createPlayer(const LevelInfo& level) const;

        // /----- BADGES -----/

        /// Updates the mission metrics. Returns the number of gold medals.
        int checkLevelBadges(Badges& badges) const;
        void updateEdictsBadge(Badges& badges) const;

        // /----- SAVE -----/

        void reset();

    private:
        static constexpr int SKILL_POINTS_PER_RANK = 2;
        static constexpr int MAX_SKILL_POINTS = 27;

        void resetEdicts();

        CompanyInfo info_;
        std::uint32_t xp_ = 0;
        bool victoryShown_ = false;
        int currentLevel_ = -1;
        EdictTree edicts_;
        std::vector<LevelProgress> levels_;
    };

} // namespace takeover
