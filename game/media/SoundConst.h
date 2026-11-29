// SoundConst.h - the sound effects table.
//
//     SoundConst::play(SoundId::BUTTON_CLICK);
//
// Each id maps to a library sound class with a volume, start time and loop
// count. The battle-specific choosers (which
// sound a unit makes when it attacks, dies...) are at the end. They live
// in SoundConstBattle.cpp next to the simulation types they need.
#pragma once

#include "game/media/MediaToggle.h"
#include "game/media/SoundId.h"

#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace takeover {

    class ArmyStat;
    class SpellInfo;
    enum class MoraleStatus;
    enum class Race;
    enum class SupplyBuildingType;

    class SoundConst : public MediaToggle {
    public:
        static SoundConst& instance();

        static inline bool MODE_MUTE = false;

        /// Plays a sound effect by id. Ids < 0 mean "no sound".
        static std::shared_ptr<kiln::SoundChannel> play(int id);

        /// Plays one of the ids at random.
        static std::shared_ptr<kiln::SoundChannel> playRandom(const std::vector<int>& ids);

        /// Sound of an ability effect by name.
        static std::shared_ptr<kiln::SoundChannel> playEffect(const std::string& effectName);

        // /----- BATTLE (SOUNDCONSTBATTLE.CPP) -----/

        static std::shared_ptr<kiln::SoundChannel> playAttack(const ArmyStat* stat, bool ranged);
        static std::shared_ptr<kiln::SoundChannel> playHit(const ArmyStat* stat);
        static std::shared_ptr<kiln::SoundChannel> playDeath(const ArmyStat* stat);
        static std::shared_ptr<kiln::SoundChannel> playSend(const ArmyStat* stat);
        static std::shared_ptr<kiln::SoundChannel> playBattleCry(const ArmyStat* stat);
        static std::shared_ptr<kiln::SoundChannel> playSpell(const SpellInfo* spell);
        static std::shared_ptr<kiln::SoundChannel> playMorale(const ArmyStat* stat, MoraleStatus status);
        static std::shared_ptr<kiln::SoundChannel> playBuild(SupplyBuildingType type, Race race);
        static std::shared_ptr<kiln::SoundChannel> playUltimate(Race race);

    private:
        SoundConst();

        struct SoundDef {
            std::string soundClass;
            double volume = 1;
            double startTime = 0;
            int loops = 0;
        };

        std::map<int, SoundDef> sounds_;
    };

} // namespace takeover
