#include "game/data/GameData.h"

#include "game/progress/Badges.h"
#include "game/sim/battle/ArmyStat.h"
#include "game/sim/battle/Edicts.h"
#include "game/sim/spells/SpellInfo.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace takeover {

    using Json = nlohmann::json;
    using Path = std::filesystem::path;

    namespace {

        GameData& instance() {
            static GameData data;
            return data;
        }

        bool loaded = false;

        /// Parses a JSON file.
        Json readJson(const Path& file) {
            std::ifstream stream(file);

            if (!stream)
                throw std::runtime_error("missing data file " + file.string());

            try {
                return Json::parse(
                    stream, 
                    nullptr, 
                    true,
                    true
                );
            } 
            catch (const Json::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

        // /----- game.json -----/

        void readGame(const Path& file, GameData& data) {
            const Json json = readJson(file);

            try {
                // Game
                const Json game = json.at("game");

                data.game.title = game.at("title").get<std::string>();
                data.game.version = game.at("version").get<std::string>();
                data.game.language = game.value("language", "");
                data.game.fonts = game.value("fonts", Json::object()).get<std::map<std::string, std::string>>();

                // Options
                const Json& options = json.at("options");

                data.options.width = options.at("width").get<int>();
                data.options.height = options.at("height").get<int>();
                data.options.resizable = options.at("resizable").get<bool>();
                data.options.hidden = options.at("hidden").get<bool>();
                data.options.vsync = options.at("vsync").get<bool>();

                // Links
                const Json& links = json.at("links");

                data.links.armorGames = links.at("armorGames").get<std::string>();
                data.links.a10 = links.at("a10").get<std::string>();
                data.links.iriySoft = links.at("iriySoft").get<std::string>();
                data.links.iriySoftTwitter = links.at("iriySoftTwitter").get<std::string>();
                data.links.iriySoftFacebook = links.at("iriySoftFacebook").get<std::string>();
            }
            catch (const Json::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

        // /----- campaigns.json -----/

        GameData::Level readLevel(const Json& json, int startGold) {
            GameData::Level level{json.at("map").get<int>(), json.at("caption").get<std::string>(),
                                  json.at("text").get<std::string>(), json.at("xp").get<int>(),
                                  json.value("startGold", startGold), {}};

            for (const Json& enemy : json.at("enemies")) {
                GameData::Enemy& added = level.enemies.emplace_back(raceFromName(enemy.at("race").get<std::string>()));
                const Json edicts = enemy.value("edicts", Json::object());

                for (const auto& [name, value] : edicts.items())
                    added.edicts.emplace_back(Bonus::fromName(name), value.get<int>());
            }

            return level;
        }

        void readCampaigns(const Path& file, GameData& data) {
            const Json json = readJson(file);

            try {
                data.goldTime = json.at("medalTimes").at("gold").get<double>();
                data.silverTime = json.at("medalTimes").at("silver").get<double>();
                data.startMana = json.at("start").at("mana").get<int>();
                data.rankXp = json.at("rankXp").get<std::vector<std::uint32_t>>();
                const int startGold = json.at("start").at("gold").get<int>();

                for (const Json& campaign : json.at("campaigns")) {
                    GameData::Campaign& added = data.campaigns.emplace_back(
                        campaign.at("name").get<std::string>(), raceFromName(campaign.at("race").get<std::string>()));

                    for (const Json& level : campaign.at("levels"))
                        added.levels.push_back(readLevel(level, startGold));
                }
            }
            catch (const std::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

        // /----- units.json -----/

        /// The sounds a unit makes when units.json says nothing.
        ArmyStat::Sounds defaultSounds(UnitType type) {
            switch (type) {
            case UnitType::Siege: return {"sword", "siege", "siege", "siege", "siege", "none"};
            case UnitType::Cavalry: return {"sword", "bow", "arrow", "horse", "horses", "soldiers"};
            case UnitType::Magic: return {"sword", "bow", "arrow", "man", "crowd", "soldiers"};
            default: return {"sword", "bow", "arrow", "man", "soldiers", "soldiers"};
            }
        }

        ArmyStat readUnit(const Json& json) {
            ArmyStat stat;
            stat.id = json.at("id").get<std::string>();
            stat.name = json.at("name").get<std::string>();
            stat.side = raceFromName(json.at("race").get<std::string>());
            bool knownType = false;
            stat.unitType = unit_types::fromString(json.at("type").get<std::string>(), &knownType);

            if (!knownType)
                throw std::invalid_argument("unknown unit type " + json.at("type").get<std::string>());

            stat.techLevel = json.at("tier").get<int>();
            stat.hp = json.at("hp").get<int>();
            stat.unitsCount = json.at("count").get<int>();
            stat.dmgMin = json.at("damage").at(0).get<int>();
            stat.dmgMax = json.at("damage").at(1).get<int>();
            stat.attackSpeed = json.at("attackSpeed").get<int>();
            stat.range = json.at("range").get<int>();
            stat.meleePenalty = json.at("meleePenalty").get<int>();
            stat.morale = json.at("morale").get<int>();
            stat.speed = json.at("speed").get<int>();
            stat.cost = json.at("cost").get<int>();
            stat.upkeep = json.at("upkeep").get<int>();
            stat.giant = json.value("giant", false);

            for (const Json& ability : json.at("abilities"))
                stat.abilities += (stat.abilities.empty() ? "" : ";") + ability.get<std::string>();

            const Json& animation = json.at("animation");
            stat.animFrames = animation.value("frames", 0);
            stat.animScale = animation.value("scale", 1.0);
            stat.attackAnimFactor = animation.at("attack").get<double>();
            stat.distAttackStartHeight = animation.at("shotHeight").get<int>();
            stat.radAfterShowBullet = animation.at("shotRadius").get<int>();
            stat.baseSpeedAnimWalk = animation.at("walk").get<double>();
            stat.missileTime = animation.at("missileTime").get<double>();

            const Json edicts = json.value("edicts", Json::object());
            const auto edict = [&](const char* key) { return edicts.contains(key) ? Bonus::fromName(edicts[key].get<std::string>()) : -1; };
            stat.costEdict = edict("cost");
            stat.extraUnitsEdict = edict("extraUnits");
            stat.regenerationEdict = edict("regeneration");

            stat.sounds = defaultSounds(stat.unitType);
            const Json sounds = json.value("sounds", Json::object());
            ArmyStat::Sounds& s = stat.sounds;
            s.attack = sounds.value("attack", s.attack);
            s.shoot = sounds.value("shoot", s.shoot);
            s.hit = sounds.value("hit", s.hit);
            s.death = sounds.value("death", s.death);
            s.send = sounds.value("send", s.send);
            s.cry = sounds.value("cry", s.cry);

            return stat;
        }

        void readUnits(const Path& file) {
            const Json json = readJson(file);

            try {
                for (const Json& unit : json)
                    ArmyStat::add(readUnit(unit));
            }
            catch (const std::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

        // /----- spells.json -----/

        SpellInfo readSpell(const Json& json) {
            static const std::vector<std::string> kTypes = {"spell", "banner", "ultimate"};
            const auto edict = [&](const char* key) {
                return json.contains(key) ? Bonus::fromName(json[key].get<std::string>()) : -1;
            };

            SpellInfo spell;
            spell.key = json.at("id").get<std::string>();
            spell.name = json.at("name").get<std::string>();
            spell.race = raceFromName(json.at("race").get<std::string>());
            spell.level = json.at("slot").get<int>();
            spell.type = static_cast<int>(std::ranges::find(kTypes, json.at("type").get<std::string>()) - kTypes.begin());
            spell.cost = json.at("cost").get<int>();
            spell.radius = json.at("radius").get<int>();
            spell.power = json.at("power").get<double>();
            spell.time = json.at("time").get<double>();
            spell.hint = json.at("hint").get<std::string>();
            spell.unlockEdict = edict("unlockedBy");
            spell.powerEdict = edict("powerEdict");
            spell.durationEdict = edict("durationEdict");
            spell.effect = json.value("effect", "");
            spell.summon = json.value("summon", "");
            spell.sound = json.value("sound", "");
            spell.aiTarget = json.value("aiTarget", "");
            spell.clips = json.value("clips", std::vector<std::string>{});
            spell.announcement = json.value("announcement", "");

            if (spell.type == static_cast<int>(kTypes.size()))
                throw std::invalid_argument("unknown spell type for " + spell.key);

            if (json.contains("banner")) {
                const Json& banner = json["banner"];
                spell.bannerAura = banner.at("aura").get<std::string>();
                spell.bannerFlag = banner.at("flag").get<std::string>();
                spell.bannerKind = banner.at("kind").get<std::string>();
            }

            return spell;
        }

        void readSpells(const Path& file) {
            const Json json = readJson(file);

            try {
                for (const Json& spell : json)
                    SpellInfo::add(readSpell(spell));
            }
            catch (const std::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

        // /----- edicts.json -----/

        void readEdicts(const Path& file, GameData& data) {
            const Json json = readJson(file);

            try {
                for (const auto& [raceName, rowsJson] : json.items()) {
                    const Race race = raceFromName(raceName);
                    std::vector<std::vector<Edict>> rows;

                    for (const Json& rowJson : rowsJson) {
                        std::vector<Edict>& row = rows.emplace_back();

                        for (const Json& edict : rowJson) {
                            std::vector<EdictEffect> levels;

                            for (const Json& level : edict.at("levels"))
                                levels.push_back({Bonus::fromName(level.at("edict").get<std::string>()),
                                                  level.at("value").get<int>(), level.at("hint").get<std::string>()});

                            row.emplace_back(edict.at("name").get<std::string>(), std::move(levels), edict.at("requires").get<int>());
                        }
                    }

                    data.edictTrees.emplace(race, EdictTree(race, std::move(rows)));
                }
            }
            catch (const std::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

        // /----- badges.json -----/

        void readBadges(const Path& file, GameData& data) {
            const Json json = readJson(file);

            try {
                for (const Json& badge : json) {
                    const std::string metric = badge.at("metric").get<std::string>();

                    if (std::ranges::find(Badges::metricIds(), metric) == Badges::metricIds().end())
                        throw std::invalid_argument("unknown metric " + metric);

                    data.badges.push_back({badge.at("id").get<std::string>(), metric, badge.at("threshold").get<double>(),
                                           badge.at("icon").get<unsigned>(), badge.at("name").get<std::string>(),
                                           badge.at("description").get<std::string>()});
                }
            }
            catch (const std::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

    } // namespace

    void GameData::load(const Path& directory) {
        GameData data;
        readGame(directory / "game.json", data);

        readCampaigns(directory / "campaigns.json", data);
        readUnits(directory / "units.json");
        readSpells(directory / "spells.json");
        readEdicts(directory / "edicts.json", data);
        readBadges(directory / "badges.json", data);

        instance() = std::move(data);
        loaded = true;
    }

    const GameData& GameData::get() {
        if (!loaded)
            throw std::logic_error("GameData::get() called before GameData::load()");

        return instance();
    }

} // namespace takeover
