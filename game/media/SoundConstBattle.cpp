// The battle sounds of SoundConst: which sound a unit makes when it
// attacks, is hit, dies, is sent, starts fighting....
#include "game/media/SoundConst.h"

#include "game/sim/abilities/AbilityEffects.h"
#include "game/sim/battle/ArmyStat.h"
#include "game/sim/level/SupplyBuildingType.h"
#include "game/sim/spells/SpellInfo.h"
#include "game/sim/squads/MoraleStatus.h"

#include <map>
#include <string>
#include <vector>

namespace takeover {

    namespace {

        /// The sounds of each name used in units.json, one picked at random.
        const std::vector<int>& soundsNamed(const std::string& name) {
            static const std::map<std::string, std::vector<int>, std::less<>> kSounds = {
                {"sword", {SoundId::ATTACK_SWORD_1, SoundId::ATTACK_SWORD_2, SoundId::ATTACK_SWORD_3}},
                {"staff", {SoundId::ATTACK_STAFF_1, SoundId::ATTACK_STAFF_2}},
                {"ogre", {SoundId::ATTACK_OGRE}},
                {"bow", {SoundId::ATTACK_BOW_1, SoundId::ATTACK_BOW_2}},
                {"gun", {SoundId::ATTACK_GUN_1, SoundId::ATTACK_GUN_2}},
                {"magic", {SoundId::ATTACK_MAGIC_1, SoundId::ATTACK_MAGIC_2}},
                {"siege", {SoundId::ATTACK_SIEGE}},
                {"none", {}},
            };
            static const std::vector<int> kNone;
            const auto found = kSounds.find(name);
            return found == kSounds.end() ? kNone : found->second;
        }

    } // namespace

    std::shared_ptr<kiln::SoundChannel> SoundConst::playEffect(const std::string& effectName) {
        int id = -1;

        if (effectName == AbilityEffect::ATK_FREEZE)
            id = SoundId::UNIT_FROZEN;

        return play(id);
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playAttack(const ArmyStat* stat, bool ranged) {
        return playRandom(soundsNamed(ranged ? stat->sounds.shoot : stat->sounds.attack));
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playHit(const ArmyStat* stat) {
        const std::string& name = stat->sounds.hit;

        if (name == "siege")
            return play(SoundId::HIT_SIEGE);

        if (name == "arrow")
            return playRandom({SoundId::HIT_ARROW_1, SoundId::HIT_ARROW_2});

        return nullptr;
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playDeath(const ArmyStat* stat) {
        static const std::map<std::string, std::vector<int>, std::less<>> kDeaths = {
            {"man", {SoundId::DEAD_MAN_1, SoundId::DEAD_MAN_2, SoundId::DEAD_MAN_3}},
            {"horse", {SoundId::DEAD_HORSE_1, SoundId::DEAD_HORSE_2}},
            {"siege", {SoundId::DEAD_SIEGE}},
            {"undead", {SoundId::DEAD_UNDEAD_1, SoundId::DEAD_UNDEAD_2}},
            {"ogre", {SoundId::DEAD_OGRE}},
            {"bot", {SoundId::DEAD_BOT}},
            {"reptile", {SoundId::DEAD_REPTILE}},
        };
        const auto found = kDeaths.find(stat->sounds.death);
        return found == kDeaths.end() ? nullptr : playRandom(found->second);
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playSend(const ArmyStat* stat) {
        static const std::map<std::string, int, std::less<>> kSends = {
            {"soldiers", SoundId::SEND_SOLDIERS}, {"horses", SoundId::SEND_HORSES}, {"siege", SoundId::SEND_SIEGE},
            {"crowd", SoundId::SEND_CROWD},       {"bots", SoundId::SEND_BOTS},     {"reptiles", SoundId::SEND_REPTILES},
        };
        const auto found = kSends.find(stat->sounds.send);
        return found == kSends.end() ? nullptr : play(found->second);
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playBattleCry(const ArmyStat* stat) {
        static const std::map<std::string, int, std::less<>> kCries = {
            {"soldiers", SoundId::BEGIN_BATTLE_SOLDIERS}, {"archers", SoundId::BEGIN_BATTLE_ARCHERS},
            {"undead", SoundId::BEGIN_BATTLE_UNDEAD},     {"ogre", SoundId::BEGIN_BATTLE_OGRE},
            {"bots", SoundId::BEGIN_BATTLE_BOTS},
        };
        const auto found = kCries.find(stat->sounds.cry);
        return found == kCries.end() ? nullptr : play(found->second);
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playSpell(const SpellInfo* spell) {
        int id = -1;

        if (spell->type == SpellInfo::TYPE_BANNER)
            play(SoundId::BANNER_SET);

        static const std::map<std::string, int, std::less<>> kSpells = {
            {"lords_judgement", SoundId::SPELL_LORDS_JUDGEMENT}, {"ice_blast", SoundId::SPELL_ICE_BLAST},
            {"frost_enchantment", SoundId::SPELL_FROST_ENCHANTMENT}, {"terror", SoundId::SPELL_TERROR},
            {"disentomb", SoundId::SPELL_DISENTOMB}, {"summon_stoneworms", SoundId::SPELL_SUMMON_STONEWORMS},
        };

        if (const auto found = kSpells.find(spell->sound); found != kSpells.end())
            id = found->second;

        return play(id);
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playMorale(const ArmyStat*, MoraleStatus status) {
        switch (status) {
        case MoraleStatus::Heroism: return play(SoundId::UNIT_HEROIC);
        case MoraleStatus::Feared: return play(SoundId::UNIT_FRIGHTENED);
        default: return nullptr;
        }
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playBuild(SupplyBuildingType type, Race race) {
        if (type == SupplyBuildingType::Village && race == Race::TheEmpire)
            return play(SoundId::BUILD_GRAVEYARD);

        switch (type) {
        case SupplyBuildingType::Mine: return play(SoundId::BUILD_MINE);
        case SupplyBuildingType::Village: return play(SoundId::BUILD_FARM);
        case SupplyBuildingType::Obelisk: return play(SoundId::BUILD_OBELISK);
        case SupplyBuildingType::Empty: return play(SoundId::DESTRUCTION_BUILDING);
        }

        return nullptr;
    }

    std::shared_ptr<kiln::SoundChannel> SoundConst::playUltimate(Race race) {
        play(SoundId::ULTIMATE_DECLARATION);

        switch (race) {
        case Race::TheKhaganate: return play(SoundId::ULTIMATE_DECLARE_CATACLYSM);
        case Race::TheCult: return play(SoundId::ULTIMATE_DECLARE_TRANSFORMATION);
        case Race::TheEmpire: return play(SoundId::ULTIMATE_DECLARE_UNDEAD);
        case Race::Westaria: return play(SoundId::ULTIMATE_DECLARE_AVATAR);
        default: return nullptr;
        }
    }

} // namespace takeover
