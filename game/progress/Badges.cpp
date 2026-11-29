#include "game/progress/Badges.h"

#include "game/data/GameData.h"

namespace takeover {

    const std::vector<std::string>& Badges::metricIds() {
        static const std::vector<std::string> ids = {
            METRIC_WESTARIA_MISSIONS_COMPLETED, METRIC_HORDE_MISSIONS_COMPLETED,  METRIC_CULT_MISSIONS_COMPLETED,
            METRIC_WESTARIA_MISSIONS_PERFECT,   METRIC_HORDE_MISSIONS_PERFECT,    METRIC_CULT_MISSIONS_PERFECT,
            METRIC_PERFECT_RATINGS,             METRIC_WESTARIA_MAIN_EDICTS_ISSUED, METRIC_HORDE_MAIN_EDICTS_ISSUED,
            METRIC_CULT_MAIN_EDICTS_ISSUED,     METRIC_VILLAGES_OWNED,            METRIC_MINES_OWNED,
            METRIC_OBELISKS_OWNED,              METRIC_SQUADS_OWNED,              METRIC_BANNERS_SET,
            METRIC_ULTIMATE_USED,              METRIC_CHESTS_OPENED,             METRIC_ENEMY_SQUADS_DESTROYED,
            METRIC_HEROIC_MODE_ENGAGED,         METRIC_GOLD_COLLECTED,            METRIC_SQUADS_PURCHASED,
            METRIC_STRONGHOLDS_CAPTURED,        METRIC_WESTARIA_RANK,             METRIC_HORDE_RANK,
            METRIC_ICEDALES_RANK,               METRIC_XP_GAINED_TOTAL,           METRIC_STRONGHOLDS_CAPTURED_TOTAL,
            METRIC_ENEMY_SQUADS_DESTROYED_TOTAL,
        };

        return ids;
    }

    const std::vector<std::string>& Badges::badgeIds() {
        static const std::vector<std::string> ids = [] {
            std::vector<std::string> list;

            for (const GameData::Badge& badge : GameData::get().badges)
                list.push_back(badge.id);

            return list;
        }();

        return ids;
    }

    Badge* Badges::badge(const std::string& id) const {
        const auto it = badges_.find(id);
        return it == badges_.end() ? nullptr : it->second.get();
    }

    void Badges::createMetrics() {
        metrics_.clear();

        // Every metric keeps its maximum.
        for (const std::string& id : metricIds())
            metrics_[id] = std::make_shared<Metric>(id, MetricMode::Max);
    }

    void Badges::createBadges() {
        badges_.clear();

        for (const GameData::Badge& data : GameData::get().badges) {
            auto condition = std::make_shared<MetricCondition>(metrics_.at(data.metric), Comparison::GreaterOrEqual, data.threshold);
            auto achievement = std::make_shared<Achievement>(condition);
            achievement->signalUnlocked.addListener(this, &Badges::onAchievementUnlocked);
            badges_[data.id] = std::make_unique<Badge>(data.name, data.icon, achievement, data.description);
        }
    }

    void Badges::onAchievementUnlocked(Achievement* condition) {
        for (auto& [id, badge] : badges_) {
            if (badge->condition() == condition) {
                signalBadgeUnlocked.dispatch(badge.get(), id);
                break;
            }
        }
    }

    void Badges::reset() {
        createMetrics();
        createBadges();

        // The original also forwards every metric change to the online
        // statistics service, which the port doesn't have.
    }

} // namespace takeover
