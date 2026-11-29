// Profile.h - one save slot: the three campaigns and the badges.
#pragma once

#include "game/progress/Badges.h"
#include "game/progress/CompanyProgress.h"

#include <memory>
#include <vector>

namespace takeover {

    class LevelInfo;

    class Profile {
    public:
        Profile();

        [[nodiscard]] bool enabled() const { return enabled_; }
        void setEnabled(bool enabled) { enabled_ = enabled; }
        [[nodiscard]] Badges& badges() { return *badges_; }

        [[nodiscard]] CompanyProgress& company(int id) { return companies_[static_cast<std::size_t>(id)]; }
        [[nodiscard]] CompanyProgress& selectedCompany() { return *selected_; }
        void selectCompany(int id);

        /// Updates the per-campaign badges' metrics.
        void checkLevelBadges();

        /// Records a mission result. Returns the XP earned.
        double addMissionResult(const LevelProgress& result, const LevelInfo& level);
        [[nodiscard]] int missionXp(const LevelInfo& level) const;

        void reset();

    private:
        bool enabled_ = false;
        std::unique_ptr<Badges> badges_;
        std::vector<CompanyProgress> companies_;
        CompanyProgress* selected_ = nullptr;
    };

} // namespace takeover
