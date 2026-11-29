// LevelSpells.cpp - what the spells and the ultimate powers do to the
// battle. The display is told what to show through the display hooks of
// LevelLogic, and spell timers keep the rhythm of the animations.
#include "game/sim/level/LevelAi.h"

#include "engine/core/As3.h"
#include "game/sim/abilities/Abilities.h"
#include "game/sim/abilities/AbilityEffects.h"
#include "game/sim/base/ClipTimes.h"
#include "game/sim/battle/ArmyStat.h"
#include "game/sim/spells/SpellInfo.h"
#include "game/sim/units/Unit.h"

#include <cmath>
#include <map>

namespace takeover {

    // /----- CASTING -----/

    void LevelAi::castSpell(const Spell* spell, Combatant* combatant) {
        LevelLogic::castSpell(spell, combatant);

        if (spell == nullptr || combatant == nullptr)
            return;

        using Effect = void (*)(LevelAi&, const Spell&, Combatant&);
        static const std::map<std::string, Effect, std::less<>> kEffects = {
            {"banner", [](LevelAi& l, const Spell& s, Combatant& c) { l.bannerSpell(s, c); }},
            {"summon", [](LevelAi& l, const Spell& s, Combatant& c) { l.spawnSquad(s.position, c, ArmyStat::get(s.summon)); }},
            {"lordsJudgement", [](LevelAi& l, const Spell& s, Combatant&) { l.lordsJudgement(s); }},
            {"raiseDead", [](LevelAi& l, const Spell& s, Combatant& c) { l.raiseDead(s, c); }},
            {"terror", [](LevelAi& l, const Spell& s, Combatant& c) { l.terror(s, c); }},
            {"stoneworms", [](LevelAi& l, const Spell& s, Combatant& c) { l.stoneWorms(s, c); }},
            {"disentomb", [](LevelAi& l, const Spell& s, Combatant& c) { l.disentomb(s, c); }},
            {"iceBlast", [](LevelAi& l, const Spell& s, Combatant&) { l.iceBlast(s); }},
            {"frostEnchantment", [](LevelAi& l, const Spell& s, Combatant& c) { l.frostEnchantment(s, c); }},
        };

        if (const auto found = kEffects.find(spell->effect); found != kEffects.end())
            found->second(*this, *spell, *combatant);

        display_->onSpellCast();
    }

    std::shared_ptr<Squad> LevelAi::spawnSquad(const Point2D& position, Combatant& combatant, const ArmyStat& stat) {
        std::shared_ptr<Squad> squad = createSquad(combatant.description, stat, combatant.getArmyStatBonus(stat));
        squad->moveTo(position.x, position.y);
        display_->onSquadSpawned(*squad);

        return squad;
    }

    // /----- ULTIMATE POWERS -----/

    const SpellInfo* LevelAi::ultimateOf(Race race) {
        for (const SpellInfo* spell : SpellInfo::all())
            if (spell->race == race && spell->type == SpellInfo::TYPE_ULTIMATE)
                return spell;

        return nullptr;
    }

    void LevelAi::castUltimateSpell(Combatant& combatant) {
        const SpellInfo* ultimate = ultimateOf(combatant.getRace());
        if (ultimate == nullptr)
            return;

        // The announcement plays first. The power strikes when it ends.
        display_->announceUltimate(combatant, *ultimate);
        Combatant* caster = &combatant;
        addAnnouncement(clip_times::get(ultimate->announcement), [this, caster] { releaseUltimate(*caster); });
        LevelLogic::castUltimateSpell(combatant);
    }

    void LevelAi::releaseUltimate(Combatant& combatant) {
        const SpellInfo* info = nullptr;

        switch (combatant.getRace()) {
        case Race::TheKhaganate: info = releaseCataclysm(); break;
        case Race::TheCult: info = releaseTransformation(combatant); break;
        case Race::TheEmpire: info = releaseCallOfTheGrave(combatant); break;
        default: info = releaseAdvent(combatant); break;
        }

        display_->onUltimateReleased(info);
    }

    const SpellInfo* LevelAi::releaseCallOfTheGrave(Combatant& combatant) {
        // Random enemy soldiers rise again in the Empire's ranks.
        const Race race = combatant.getRace();
        const int count = static_cast<int>(SpellInfo::get("call_of_the_grave").power);
        KeyNode* home = mostThreatenedNode(combatant);

        for (int i = 0; i < count; ++i) {
            int countdown = static_cast<int>(kiln::as3::round(kiln::as3::random() * 20)) + 1;
            const int start = countdown;

            while (countdown > 0) {
                bool converted = false;

                forEachObject(squads_, [&](const std::shared_ptr<Squad>& squad) {
                    if (converted || !squad->isAttackableBy(race) || squad->isMechanism())
                        return;

                    if (--countdown <= 0) {
                        const UnitType type = squad->getUnitType();
                        const Point2D pos = squad->getMainUnit()->getPosition();
                        squad->killAll();
                        std::shared_ptr<Squad> recruit = spawnSquad(pos, combatant, *combatant.getArmyStat(type));
                        recruit->enterNode(*home);
                        recruit->moveTo(pos.x, pos.y);
                        sendFrom(*home, *recruit);
                        display_->showEffect("TerrorSpellEffectClass", pos);
                        converted = true;
                    }
                });

                if (start == countdown)
                    break;
            }
        }

        return &SpellInfo::get("call_of_the_grave");
    }

    const SpellInfo* LevelAi::releaseTransformation(Combatant& combatant) {
        // Every other enemy soldier dies. Some become gold or mana.
        const Race race = combatant.getRace();
        const int power = static_cast<int>(SpellInfo::get("grand_transformation").power);
        bool killUnit = true;

        forEachObject(squads_, [&](const std::shared_ptr<Squad>& squad) {
            if (squad->getRace() == race || squad->getRace() == Race::Bandits)
                return;

            for (const auto& [index, unit] : squad->getUnits()) {
                if (killUnit) {
                    unit->kill();

                    if (kiln::as3::random() > 0.5)
                        combatant.addMana(power);
                    else
                        combatant.addGold(power);
                }

                killUnit = !killUnit;
            }

            display_->showEffect("GrandTransformationEffectClass", squad->getMainUnit()->getPosition());
        });

        return &SpellInfo::get("grand_transformation");
    }

    const SpellInfo* LevelAi::releaseAdvent(Combatant& combatant) {
        // The avatar comes out of the most threatened stronghold.
        KeyNode* node = mostThreatenedNode(combatant);
        const Point2D position = exitPoint(*node);
        std::shared_ptr<Squad> avatar = spawnSquad(position, combatant, ArmyStat::get("avatar"));

        if (combatant.description != getPlayer()->description)
            sendFrom(*node, *avatar);

        display_->showEffect("SignOfAdventEffectClass", position);
        display_->showAvatar(*avatar);

        return &SpellInfo::get("sign_of_the_advent");
    }

    const SpellInfo* LevelAi::releaseCataclysm() {
        // 90 fireballs on free ground, in waves.
        const double fall = clip_times::get("FireballEffectClass") / 1000;

        for (int i = 0; i < 30; ++i) {
            for (int k = 0; k < 3; ++k) {
                Point2D position;

                do {
                    position = Point2D(kiln::as3::random() * 800, kiln::as3::random() * 600 * Y_KOEFF);
                } while (!isHitColor(static_cast<int>(position.x), static_cast<int>(position.y / Y_KOEFF)));

                const double delay = i * 0.2 + k * 0.05;
                display_->showFireball(position, delay, delay + fall);
                addTimer(delay + fall, [this, position] { fireballLanded(position); });
            }
        }

        return &SpellInfo::get("cataclysm");
    }

    void LevelAi::fireballLanded(const Point2D& position) {
        const SpellInfo& spell = SpellInfo::get("cataclysm");
        const int minDamage = static_cast<int>(spell.power / 2);
        const int maxDamage = static_cast<int>(spell.power);
        const int damage = static_cast<int>(std::ceil(minDamage + kiln::as3::random() * (maxDamage - minDamage)));
        SplashArea area;
        area.effects.push_back(std::make_shared<MaxHPPercentDamage>(-1, AbilityEffect::ATK_MAGIC, damage));
        area.attackerId = -1;
        area.radius = spell.radius;
        area.position = position;
        applySplash(area, spell.race, true, true);
        damageNodesInRadius(position, spell.radius, damage / 2, nullptr);
        damageNodesInRadius(position, spell.radius, damage / 2, getCombatantByRace(spell.race)->description.get());
        display_->showFireballLanded(position);
    }

    // /----- SPELLS -----/

    void LevelAi::bannerSpell(const Spell& spell, Combatant& combatant) {
        display_->showBanner(spell);

        // The banner acts on the squads around it every half second.
        auto nextAura = std::make_shared<double>(0);
        const Race race = combatant.getRace();

        addTimer(spell.time, {}, [this, spell, race, nextAura](double dt) {
            *nextAura -= dt;

            if (*nextAura <= 0) {
                bannerAura(spell, race);
                *nextAura = 0.5;
            }
        });

        display_->playSpellSound(spell);
        display_->onBannerRaised(spell);
    }

    void LevelAi::bannerAura(const Spell& spell, Race race) {
        forEachObject(squads_, [&](const std::shared_ptr<Squad>& squad) {
            if (squad->getRace() != race)
                return;

            if (spell.bannerKind == "bloodlust")
                squad->setDamageFactor(spell.position, spell.radius, spell.power);
            else if (spell.bannerKind == "liberation")
                squad->setSpellDefence(spell.position, spell.radius);
            else if (spell.bannerKind == "heroism" && squad->isNear(spell.position, spell.radius))
                squad->makeHeroic();
            else if (spell.bannerKind == "heal" && !squad->isMechanism() && squad->isNear(spell.position, spell.radius))
                squad->heal(static_cast<int>(spell.power));
        });
    }

    void LevelAi::summonFrom(const Spell& spell, Combatant& combatant, const ArmyStat& stat) {
        Point2D position = spell.position;

        if (combatant.description == getPlayer()->description) {
            std::shared_ptr<Squad> squad = spawnSquad(position, combatant, stat);
            squad->commandGotoPoint(squad->getMainUnit()->getPosition());
        } else {
            KeyNode* node = mostThreatenedNode(combatant);
            position = exitPoint(*node);
            sendFrom(*node, *spawnSquad(position, combatant, stat));
        }

        display_->showEffect("RaiseDeadSpellEffectClass", position);
        display_->playSpellSound(spell);
    }

    void LevelAi::raiseDead(const Spell& spell, Combatant& combatant) {
        const ArmyStat& stat = kiln::as3::random() > 0.5 ? ArmyStat::get("undying_archers") : ArmyStat::get("undying_warriors");
        summonFrom(spell, combatant, stat);
    }

    void LevelAi::disentomb(const Spell& spell, Combatant& combatant) { summonFrom(spell, combatant, ArmyStat::get("immortals")); }

    void LevelAi::stoneWorms(const Spell& spell, Combatant& combatant) {
        const double spellTime = spell.time + combatant.bonuses.value(Bonus::STONEWORMS_COUNT);
        display_->showAnimation("StoneWormsEffectClass", spell.position, spellTime);

        // A worm strikes each time the animation starts over, checked every half second.
        kiln::Transition loop;
        loop.mscDuration = clip_times::get("StoneWormsEffectClass");
        auto clock = std::make_shared<kiln::Tween>(loop, 0, false, -1);
        auto lastLoop = std::make_shared<int>(clock->repeatCounter() + 1);
        auto nextCheck = std::make_shared<double>(0);
        Combatant* owner = &combatant;

        addTimer(spellTime, {}, [this, spell, owner, clock, lastLoop, nextCheck](double dt) {
            clock->update(dt);
            *nextCheck -= dt;

            if (*nextCheck > 0)
                return;

            *nextCheck = 0.5;

            if (*lastLoop != clock->repeatCounter()) {
                *lastLoop = clock->repeatCounter();
                wormStrike(spell, *owner);
            }
        });
    }

    void LevelAi::wormStrike(const Spell& spell, Combatant& combatant) {
        const int minDamage = static_cast<int>(spell.power / 2);
        const int maxDamage = static_cast<int>(spell.power);
        const int damage = static_cast<int>(std::ceil(minDamage + kiln::as3::random() * (maxDamage - minDamage)));
        SplashArea area;
        area.effects.push_back(std::make_shared<MaxHPPercentDamage>(-1, AbilityEffect::ATK_MAGIC, damage));
        area.attackerId = -1;
        area.radius = spell.radius;
        area.position = spell.position;
        applySplash(area, spell.race);
        damageNodesInRadius(spell.position, spell.radius, damage, combatant.description.get());
        display_->showEffect("StonewormsExplosionEffect", spell.position);
        display_->playSpellSound(spell);
    }

    void LevelAi::lordsJudgement(const Spell& spell) {
        damageUnitsInRadius(static_cast<int>(spell.time), static_cast<int>(spell.power), spell.radius, spell.position, spell.race);
        display_->showExplosion("SpellThunderClass", spell.position);
        display_->playSpellSound(spell);
    }

    void LevelAi::frostEnchantment(const Spell& spell, Combatant& combatant) {
        const Race race = combatant.getRace();

        forEachObject(squads_, [&](const std::shared_ptr<Squad>& squad) {
            if (squad->getRace() == race)
                squad->enchant(spell.position, spell.radius, spell.time, static_cast<int>(spell.power));
        });

        display_->showEffect("FrostEncahntmentEffectClass", spell.position);
        display_->playSpellSound(spell);
    }

    void LevelAi::iceBlast(const Spell& spell) {
        const double fall = clip_times::get("IceBlastEffectClass") / 1000;
        display_->showIceBlast(spell, fall);
        addTimer(fall, [this, spell] { iceBlastLanded(spell); });
    }

    void LevelAi::iceBlastLanded(const Spell& spell) {
        SplashArea area;
        Abilities::addFreezeEffects(area.effects, static_cast<int>(spell.time * 1000));
        area.attackerId = -1;
        area.radius = spell.radius;
        area.position = spell.position;
        applySplashToSquads(area, spell.race);
        display_->showEffect("IceBlastExplosionClass", spell.position);
        display_->playSpellSound(spell);
    }

    void LevelAi::terror(const Spell& spell, Combatant& combatant) {
        const Race race = combatant.getRace();

        forEachObject(squads_, [&](const std::shared_ptr<Squad>& squad) {
            if (squad->getRace() != race && squad->isNear(spell.position, spell.radius))
                squad->terrify();
        });

        display_->showEffect("TerrorSpellEffectClass", spell.position);
        display_->showEffect("TerrorFlyingBatEffectClass", spell.position);
        display_->showEffect("TerrorSplashEffectClass", spell.position, true);
        display_->playSpellSound(spell);
    }

} // namespace takeover
