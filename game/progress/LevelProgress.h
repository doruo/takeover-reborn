// LevelProgress.h - the best result of one mission.
#pragma once


namespace takeover {

    class LevelInfo;
    struct MissionResult;

    class LevelProgress {
    public:
        static constexpr int RANK_NEW = 0; ///< Not completed.
        static constexpr int RANK_BRONZE = 1;
        static constexpr int RANK_SILVER = 2;
        static constexpr int RANK_GOLD = 3;

        int score = 0;
        int completeStatus = RANK_NEW;

        static LevelProgress fromMission(const MissionResult& result, const LevelInfo& level);

        /// True if `other` is better than this result.
        [[nodiscard]] bool compareStatus(const LevelProgress& other) const;
        void reset() { score = 0, completeStatus = RANK_NEW; }
    };

} // namespace takeover
