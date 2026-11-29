// Launcher.cpp - starts Take Over.
//
//     takeover [--assets DIR] [--data DIR] [--fullscreen] [--scale N] [--cheat]
//
// --cheat turns on the original's developer mode (Preloader.CHEAT_ON):
// two extra spell buttons (mana and gold, all spells) and "quit" in the
// pause menu wins the mission. --script FILE [--fast] runs a test script
// (see engine/platform/Application.h).
//
// Reproducible test runs (see tools/replay.sh)
//     --seed N        the same random numbers on every run
//     --level C-L     starts level L of campaign C at once (0 Westaria,
//                     1 Khaganate, 2 Cult, levels from 0)
//     --autoplay      the computer plays both sides
//
// Languages
//     --lang CODE     shows the texts of data/lang/CODE.json (default from
//                     data/game.json, English without)
//     --texts FILE    writes the texts shown without a translation to FILE,
//                     to fill in for a new language
//
// The asset pack is looked for in --assets, then $TAKEOVER_ASSETS, then
// next to the executable (../share/takeover/assets for an installed game,
// assets/ in a build tree) and finally ./assets. The data folder (the JSON
// files of game/data/GameData.h) is looked for the same way: --data, then
// $TAKEOVER_DATA, then next to the executable, and finally ./data.
#include "engine/assets/Symbols.h"
#include "engine/core/As3.h"
#include "engine/platform/Application.h"
#include "game/Main.h"
#include "game/data/GameData.h"
#include "game/data/Language.h"
#include "engine/assets/Library.h"
#include "engine/display/TextField.h"
#include "engine/core/Trash.h"
#include "engine/raster/AnimationMaker.h"
#include "game/level/Level.h"
#include "game/media/MusicConst.h"
#include "game/media/SoundConst.h"

#include <SDL3/SDL.h>

#if defined(__linux__)
#include <csignal>
#include <execinfo.h>
#include <unistd.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>

namespace {

#if defined(__linux__)
    /// On a crash, prints the call stack (addresses can be turned into lines
    /// with addr2line -e takeover) so bug reports are useful.
    void onCrash(int signal) {
        void* frames[64];
        const int count = backtrace(frames, 64);
        const char header[] = "\nTakeover Reborn crashed. Call stack:\n";

        (void)!write(STDERR_FILENO, header, sizeof header - 1);

        backtrace_symbols_fd(frames, count, STDERR_FILENO);

        std::signal(signal, SIG_DFL);
        std::raise(signal);
    }
#endif

    std::filesystem::path findAssets(const char* fromCommandLine) {
        namespace fs = std::filesystem;

        const auto isPack = 
        [](const fs::path& p) { 
            return fs::exists(p / "manifest.json") 
            && fs::exists(p / "library.swf"); 
        };

        if (fromCommandLine)
            return fromCommandLine;

        if (const char* env = std::getenv("TAKEOVER_ASSETS"); env && *env)
            return env;

        if (const char* base = SDL_GetBasePath()) {
            const fs::path exe(base);
            
            for (const fs::path& candidate : 
                {
                     exe / "../share/takeover/assets",
                     exe / "assets", 
                     exe / "../assets",        
                     exe / "../../assets"
                }
            ) {
                if (isPack(candidate)) {
                    return fs::weakly_canonical(candidate);
                }
            }
        }

        return "assets";
    }

    std::filesystem::path findData(const char* fromCommandLine) {
        namespace fs = std::filesystem;
        const auto isData = [](const fs::path& p) { return fs::exists(p / "game.json"); };

        if (fromCommandLine)
            return fromCommandLine;

        if (const char* env = std::getenv("TAKEOVER_DATA"); env && *env)
            return env;

        if (const char* base = SDL_GetBasePath()) {
            const fs::path exe(base);

            for (const fs::path& candidate : {exe / "../share/takeover/data", exe / "data", exe / "../data",
                                              exe / "../../data"})
                if (isData(candidate))
                    return fs::weakly_canonical(candidate);
        }

        return "data";
    }

    /// What the SWF does not record about Take Over's symbols.
    /// Passes every text of the SWF through the translation, so a run with
    /// --texts lists them all, even the ones it doesn't show.
    void collectSwfTexts(kiln::Library& library) {
        for (const auto& [id, character] : library.movie().characters()) {
            if (std::holds_alternative<swf::TextDef>(character))
                library.drawList(id);
            else if (const auto* field = std::get_if<swf::EditTextDef>(&character))
                kiln::TextField(library, *field);
        }
    }

    void setupSymbols() {
        // Classes that extend Sprite in AS3, so they only show their first frame.
        static const std::set<std::string, std::less<>> stillClasses = {
            "GamePanelClass", "ResourcePanelClass", "scrPauseClass", "scrYesVsNoClass", "scrBattleClass",
            "scrCompaignMapClass", "scrChooseCampaignClass", "scrTitleClass", "scrMissionOverClass",
            "SmallLogoPanelA10Class", "SmallLogoPanelClass", "VersionNumClass",
        };

        kiln::symbols::setStillClasses([](std::string_view name) {
            const bool unitIcon = name.starts_with("IconT") && name.ends_with("Class");
            const bool level = name.starts_with("Level") && name.ends_with("Class") && !name.ends_with("InfoPanelClass");
            return stillClasses.contains(name) || unitIcon || level;
        });

        // The stop() calls the Flash IDE compiled into some timelines, as
        // (symbol id, 0-based frame).
        const std::pair<std::uint16_t, int> stops[] = {
            {5782, 105}, // IriySoftIntro
            {2883, 216}, // ArmorGamesIntro
            {1658, 148}, // ATenSplashScreenClass
            {1657, 148}, // A10 splash screen
            {5151, 8},   // IriySoftIntro leaves
            {4438, 52},  // IriySoftIntro logo
            {3002, 0},   // progress bar
            {4682, 114}, // intro bandit shadow 2
            {3834, 74},  // intro bandit shadow
            {6584, 58},  // intro horse shadow
        };

        for (const auto& [spriteId, frameIndex] : stops)
            kiln::MovieClip::registerSymbolScript(spriteId, frameIndex, [](kiln::MovieClip& clip) { clip.stop(); });
    }

} // namespace

int main(int argc, char** argv) {
#if defined(__linux__)
    std::signal(SIGSEGV, onCrash);
    std::signal(SIGABRT, onCrash);
    std::signal(SIGFPE, onCrash);
#endif
    const char* assets = nullptr;
    const char* data = nullptr;
    const char* lang = nullptr;
    const char* texts = nullptr;
    const char* script = nullptr;

    bool fast = false;
    bool fullscreen = false;
    int scale = 1;
    int campaign = -1;
    int level = -1;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--assets") == 0 && i + 1 < argc)
            assets = argv[++i];
        else if (std::strcmp(argv[i], "--data") == 0 && i + 1 < argc)
            data = argv[++i];
        else if (std::strcmp(argv[i], "--fullscreen") == 0)
            fullscreen = true;
        else if (std::strcmp(argv[i], "--scale") == 0 && i + 1 < argc)
            scale = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--script") == 0 && i + 1 < argc)
            script = argv[++i];
        else if (std::strcmp(argv[i], "--fast") == 0)
            fast = true;
        else if (std::strcmp(argv[i], "--cheat") == 0)
            takeover::Level::mode.add(takeover::Level::ST_CHEAT_MODE);
        else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            kiln::as3::setRandomSeed(static_cast<std::uint32_t>(std::strtoul(argv[++i], nullptr, 10)));
            kiln::AnimationMaker::timeLimited = false;
        }
        else if (std::strcmp(argv[i], "--level") == 0 && i + 1 < argc)
            std::sscanf(argv[++i], "%d-%d", &campaign, &level);
        else if (std::strcmp(argv[i], "--lang") == 0 && i + 1 < argc)
            lang = argv[++i];
        else if (std::strcmp(argv[i], "--texts") == 0 && i + 1 < argc)
            texts = argv[++i];
        else if (std::strcmp(argv[i], "--autoplay") == 0)
            takeover::LevelAi::autoplay = true;
        else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            std::printf("usage: takeover [--assets DIR] [--data DIR] [--fullscreen] [--scale N] [--cheat]\n"
                        "                [--script FILE] [--fast] [--seed N] [--level C-L] [--autoplay]\n"
                        "                [--lang CODE] [--texts FILE]\n"
                        "  F11 or Alt+Enter toggles fullscreen.\n");
            return 0;
        }
    }

    try {
        const std::filesystem::path assetDir = findAssets(assets);
        if (!std::filesystem::exists(assetDir / "manifest.json")) {
            std::fprintf(stderr,
                         "Asset pack not found in '%s'.\n"
                         "Generate it from the original game with:\n"
                         "  assetpack takeover.swf assets\n",
                         assetDir.string().c_str());
            return 1;
        }

        // Loads data from JSON.
        const std::filesystem::path dataDir = findData(data);
        takeover::GameData::load(dataDir);
        takeover::GameData gameData = takeover::GameData::get();

        // The player's language, and the texts still to translate.
        const std::string language = lang ? lang : gameData.game.language;

        if (!language.empty() && language != "en")
            takeover::language::load(dataDir / "lang" / (language + ".json"));

        if (texts)
            takeover::language::collectMissing(texts);

        if ((!language.empty() && language != "en") || texts)
            kiln::Library::translate = takeover::language::translate;

        kiln::Application app(
    {
                .assets = assetDir,
                .title = gameData.game.title,
                .fullscreen = fullscreen,
                .windowScale = scale,
                .script = script ? script : "",
                .fast = fast
            });

        // The fonts of the game, then the language's own.
        std::map<std::string, std::string> fonts = gameData.game.fonts;

        for (const auto& [font, file] : takeover::language::fonts())
            fonts[font] = file;

        for (const auto& [font, file] : fonts)
            app.library().replaceFont(font, dataDir / file);

        if (texts)
            collectSwfTexts(app.library());

        setupSymbols();

        auto game = std::make_shared<takeover::Main>();
        app.stage().addChild(game);

        if (campaign >= 0 && level >= 0)
            game->quickStart(campaign, level);

        game->init();
        
        const int code = app.run();

        // Tear the game down while the window, GL context and audio device
        // still exist: display objects free GL textures, sounds free voices.
        takeover::MusicConst::instance().manager().dispose();
        takeover::SoundConst::instance().manager().dispose();
        app.stage().removeChild(game.get());
        game.reset();
        kiln::emptyTrash();
        takeover::language::writeMissing();

        return code;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Take Over stopped: %s\n", e.what());
        return 1;
    }
}
