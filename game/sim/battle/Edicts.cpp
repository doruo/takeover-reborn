#include "game/sim/battle/Edicts.h"

#include "game/data/GameData.h"

#include <algorithm>
#include <stdexcept>

namespace takeover {

    int Bonus::fromName(std::string_view name) {
        static constexpr std::array<std::string_view, COUNT> kNames = {
            "INFANTRY_TIER", "CAVALRY_TIER", "ARCHERS_TIER", "SIEGE_TIER", "MAGIC_TIER", "BANNER_OF_CONSECRATION",
            "BANNERS_DURATION", "CHARGE_DAMAGE", "START_GOLD", "LORDS_JUDGEMENT", "LORDS_JUDGEMENT_DAMAGE",
            "STRONGHOLDS_HP", "ULTIMATE_COOLDOWN", "RANGED_DAMAGE", "BANNER_OF_HEROISM", "BASE_MORALE",
            "INFANTRY_HP", "BANNER_OF_BLOODLUST", "DAMAGE_VS_STRONGHOLDS", "MOVING_SPEED", "SUMMON_STONEWORMS",
            "STONEWORMS_COUNT", "CAPTURE_GOLD", "IMMORTALS_EXTRA_UNITS", "POISON_DAMAGE", "DISENTOMB",
            "ULTIMATE_CHARGE_ON_SQUAD_DEATH", "SIEGE_SPEED", "UNDEAD_COST", "ICE_BLAST", "FREEZE_DURATION",
            "SUPPLY_BUILDINGS_COST", "MECHANISM_CRIT", "INFANTRY_FREEZE_CHANCE", "FROST_ENCHANTMENT", "SPELLS_COST",
            "BANNER_OF_LIBERATION", "XP_RATE", "MAGE_TOWERS_BONUS", "CAVALRY_HP", "GIANTBOTS_REGENERATION",
            "TERROR", "RAISE_THE_DEAD", "BANNER_OF_DESECRATION",
        };

        const auto found = std::find(kNames.begin(), kNames.end(), name);

        if (found == kNames.end())
            throw std::invalid_argument("unknown edict " + std::string(name));

        return static_cast<int>(found - kNames.begin());
    }

    Edict::Edict(std::string name_, std::vector<EdictEffect> effects, int requiredPoints, int startPoints)
        : name(std::move(name_)), effects_(std::move(effects)), startPoints_(startPoints), requiredPoints_(requiredPoints) {
        reset();
    }

    void Edict::applyTo(EdictBonuses& bonuses) const {
        for (int i = 0; i < curPoints; ++i)
            bonuses.set(effects_[static_cast<std::size_t>(i)].bonus, effects_[static_cast<std::size_t>(i)].value);
    }

    void Edict::addPoint() {
        if (curPoints < static_cast<int>(effects_.size()))
            ++curPoints;
    }

    EdictTree EdictTree::forRace(Race race) {
        const auto& trees = GameData::get().edictTrees;
        const auto found = trees.find(race);
        return found == trees.end() ? EdictTree(race, {}) : found->second;
    }

    void EdictTree::reset() {
        for (auto& row : rows_)
            for (auto& edict : row)
                edict.reset();
    }

    int EdictTree::countIssued() const {
        int count = 0;

        for (const auto& row : rows_)
            for (const auto& edict : row)
                count += edict.getPoints() > 0 ? 1 : 0;
        return count;
    }

    int EdictTree::totalPoints() const {
        int points = 0;

        for (const auto& row : rows_)
            for (const auto& edict : row)
                points += edict.getPoints();
        return points;
    }

    EdictBonuses EdictTree::buildBonuses() const {
        EdictBonuses bonuses;

        for (const auto& row : rows_)
            for (const auto& edict : row)
                edict.applyTo(bonuses);
        return bonuses;
    }

} // namespace takeover
