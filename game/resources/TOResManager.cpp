#include "game/resources/TOResManager.h"

#include "game/resources/XMLData.h"
#include "engine/assets/Symbols.h"
#include "game/sim/base/ClipTimes.h"
#include "game/sim/battle/ArmyStat.h"
#include "game/sim/spells/SpellInfo.h"
#include "game/units/UnitNameModifiers.h"

namespace takeover {

    TOResManager::TOResManager(int gameFps, bool addXMLData) : kiln::ResourceManager(gameFps) {
        XMLData& data = XMLData::instance();
        prepareClips(addXMLData ? data.battleClips : data.preloadClips);
        registerTransitions(data.battleClips);
        measureClips();
    }

    void TOResManager::measureClips() {
        for (const kiln::ClipDef& clip : XMLData::instance().battleClips)
            if (const auto& transitions = animTransitions(clip.key()); !transitions.empty())
                clip_times::set(clip.key(), transitions[0].mscDuration);

        for (const SpellInfo* spell : SpellInfo::all())
            if (!spell->announcement.empty())
                clip_times::set(spell->announcement,
                                kiln::symbols::create(spell->announcement)->totalFrames() / static_cast<double>(fps_) * 1000);

        const UnitDirectionNameModifier directions;

        for (ArmyStat& stat : ArmyStat::all()) {
            if (stat.animModifier == nullptr)
                continue;

            const std::string unitId = unit_types::toString(stat.unitType) + (stat.techLevel > 1 ? std::to_string(stat.techLevel) : "");

            for (int attack = 0; attack < 2; ++attack) {
                const int phase = UnitAnimNameModifier::PHASE_ID_ATTACK1 + attack;

                if (phase >= stat.animModifier->count())
                    continue;

                for (int direction = 0; direction < directions.count(); ++direction) {
                    const auto& transitions = animTransitions(stat.animModifier->name(directions.name(unitId, direction), phase));
                    stat.attackSeconds[attack][direction] = transitions.empty() ? 0 : transitions[0].mscDuration / 1000;
                }
            }
        }
    }

} // namespace takeover
