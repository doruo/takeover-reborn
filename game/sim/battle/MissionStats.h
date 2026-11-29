// MissionStats.h - counters kept for each combatant during a mission, and the result handed to the
// mission-over screen.
#pragma once

#include "game/sim/battle/Race.h"

#include <array>
#include <memory>
#include <vector>

namespace takeover {

    class MissionStats {
    public:
        // Counter ids, named after what the mission-over screen and the badges
        // read from them.
        static constexpr int SQUADS_PURCHASED = 0;
        static constexpr int SQUADS_LOST = 1;
        static constexpr int STRONGHOLDS_SEIZED = 2;
        static constexpr int STRONGHOLDS_LOST = 3;
        static constexpr int SPELLS_CAST = 4;
        static constexpr int GOLD_COLLECTED = 5;
        static constexpr int MANA_COLLECTED = 6;
        static constexpr int CHESTS_OPENED = 7;
        static constexpr int BANNERS_SET = 8;
        static constexpr int ULTIMATES_USED = 9;
        static constexpr int ENEMY_SQUADS_DESTROYED = 10;
        static constexpr int HEROIC_MODE_ENGAGED = 11;
        static constexpr int VILLAGES_OWNED = 12;
        static constexpr int MINES_OWNED = 13;
        static constexpr int OBELISKS_OWNED = 14;
        static constexpr int SQUADS_OWNED = 15;
        static constexpr int STRONGHOLDS_OWNED = 16;
        static constexpr int FARMS_BUILT = 17;
        static constexpr int MINES_BUILT = 18;
        static constexpr int OBELISKS_BUILT = 19;
        static constexpr int GOLD_SPENT = 20;
        static constexpr int MANA_SPENT = 21;
        static constexpr int COUNT = 22;

        explicit MissionStats(Race race) : race_(race) {}

        /// Sets a counter. Marks the stats as changed if the value differs.
        void set(int counter, int value);
        void add(int counter, int amount);
        [[nodiscard]] int get(int counter) const { return values_[static_cast<std::size_t>(counter)]; }
        [[nodiscard]] Race getRace() const { return race_; }

        /// Changed since markUnchanged()?
        [[nodiscard]] bool hasChanged() const { return !unchanged_; }
        void markUnchanged() { unchanged_ = true; }
        void markChanged() { unchanged_ = false; }

    private:
        std::array<int, COUNT> values_{};
        Race race_;
        bool unchanged_ = true;
    };

    struct MissionResult {
        static constexpr int IN_PROGRESS = 0;
        static constexpr int VICTORY = 1;
        static constexpr int DEFEAT = -1;

        std::shared_ptr<MissionStats> playerStats;
        double missionTime = 0;                   ///< Seconds.
        int missionOverStatus = IN_PROGRESS;
        int levelNum = 0;
        std::vector<std::shared_ptr<MissionStats>> allStats;
    };

} // namespace takeover
