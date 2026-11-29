#include "game/progress/LevelProgress.h"

#include "game/data/LevelInfo.h"
#include "engine/core/As3.h"
#include "game/sim/battle/MissionStats.h"

#include <cmath>

namespace takeover {

    LevelProgress LevelProgress::fromMission(const MissionResult& result, const LevelInfo& level) {
        LevelProgress progress;
        progress.completeStatus = level.rankFor(result);
        progress.score = kiln::as3::toInt(100000 * std::floor(60 * 20 / result.missionTime));

        return progress;
    }

    bool LevelProgress::compareStatus(const LevelProgress& other) const {
        if (other.completeStatus == completeStatus)
            return other.score > score;

        return other.completeStatus > completeStatus;
    }

} // namespace takeover
