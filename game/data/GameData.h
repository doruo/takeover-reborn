// GameData.h - the game data read from the JSON files of the data/ folder
// (version, links...). Not in the original: there, these values were
// written in the code.
//
// Usage:
//     takeover::GameData::load("data");          // once, at startup
//     GameData::get().version                    // anywhere afterwards
//
// The files accept // comments.
#pragma once

#include "game/sim/battle/Edicts.h"
#include "game/sim/battle/Race.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace takeover {

    class GameData {
    public:

        struct Game {
            std::string title;
            std::string version;
            std::string language; ///< Code of a file of data/lang, empty for English.

            /// TrueType files drawing an SWF font in every language, by font
            /// name. Device fonts the SWF lacks, like Arial. A language may
            /// add its own (see language::fonts).
            std::map<std::string, std::string> fonts;
        };

        struct Options {
            int width;
            int height;
            bool resizable;
            bool hidden;
            bool vsync;
        };

        /// The links opened by the logos and the intros.
        struct Links {
            std::string armorGames;
            std::string a10;
            std::string iriySoft;
            std::string iriySoftTwitter;
            std::string iriySoftFacebook;
        };

        /// A computer player of a mission, with the edicts it gets on top of
        /// its race's starting ones, as (bonus index, level).
        struct Enemy {
            Race race;
            std::vector<std::pair<int, int>> edicts;
        };

        struct Level {
            int map;              ///< The level clip, Level<map>Class.
            std::string caption;
            std::string text;
            int xp;               ///< Earned by the first victory.
            int startGold;
            std::vector<Enemy> enemies;
        };

        /// An achievement, unlocked once `metric` reaches `threshold`.
        struct Badge {
            std::string id;
            std::string metric;
            double threshold;
            unsigned icon;
            std::string name;
            std::string description;
        };

        struct Campaign {
            std::string name;
            Race race;
            std::vector<Level> levels;
        };

        /// Reads every file of `directory`. Throws std::runtime_error with
        /// the file name when a file is missing or a value is wrong.
        static void load(const std::filesystem::path& directory);

        /// The loaded data. load() must have been called before.
        static const GameData& get();

        // /----- game.json -----/

        Game game;   ///< Shown in the corner of the title screens.
        Options options;
        Links links;

        // /----- campaigns.json -----/

        double goldTime = 0; ///< Seconds to win a gold medal.
        double silverTime = 0;
        int startMana = 0;
        std::vector<std::uint32_t> rankXp; ///< XP needed for ranks 2, 3...
        std::vector<Campaign> campaigns;

        // /----- edicts.json -----/

        std::map<Race, EdictTree> edictTrees;

        // /----- badges.json -----/

        std::vector<Badge> badges;
    };

} // namespace takeover
