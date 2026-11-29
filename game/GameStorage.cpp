#include "game/GameStorage.h"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace takeover {

    namespace {

        using nlohmann::json;
        namespace fs = std::filesystem;

        constexpr int kSaveVersion = 1;

        /// $TAKEOVER_SAVE_DIR, else $XDG_DATA_HOME/takeover, else ~/.local/share/takeover.
        fs::path saveFile() {
            fs::path directory = "saves";

            if (const char* custom = std::getenv("TAKEOVER_SAVE_DIR"); custom && *custom)
                directory = custom;
            else if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
                directory = fs::path(xdg) / "takeover";
            else if (const char* home = std::getenv("HOME"); home && *home)
                directory = fs::path(home) / ".local" / "share" / "takeover";

            return directory / "profiles.json";
        }

        json toJson(const CompanyProgress& company) {
            json levels = json::array();
            json edicts = json::array();

            for (const LevelProgress& level : company.levels())
                levels.push_back({{"rank", level.completeStatus}, {"score", level.score}});

            for (const auto& row : company.edicts().getRows()) {
                edicts.push_back(json::array());

                for (const auto& edict : row)
                    edicts.back().push_back(edict.curPoints);
            }

            return {{"xp", company.xp()},
                    {"currentLevel", company.currentLevel()},
                    {"victoryShown", company.victoryShown()},
                    {"levels", levels},
                    {"edicts", edicts}};
        }

        void fromJson(const json& data, CompanyProgress& company) {
            company.setXp(data.value("xp", 0u));
            company.setCurrentLevel(data.value("currentLevel", -1));

            if (data.value("victoryShown", false))
                company.markVictoryShown();

            const json& levels = data.at("levels");

            for (std::size_t i = 0; i < levels.size() && i < company.levels().size(); ++i) {
                company.levels()[i].completeStatus = levels[i].value("rank", LevelProgress::RANK_NEW);
                company.levels()[i].score = levels[i].value("score", 0);
            }

            const json& edicts = data.at("edicts");
            auto& rows = company.edicts().getRows();

            for (std::size_t r = 0; r < edicts.size() && r < rows.size(); ++r)
                for (std::size_t e = 0; e < edicts[r].size() && e < rows[r].size(); ++e)
                    rows[r][e].curPoints = edicts[r][e].get<int>();
        }

        json toJson(Profile& profile) {
            json campaigns = json::array();
            json metrics = json::object();

            for (int id = 0; id < CompanyInfo::COMPANY_COUNT; ++id)
                campaigns.push_back(toJson(profile.company(id)));

            for (const std::string& id : Badges::metricIds())
                metrics[id] = profile.badges().metric(id).value();

            return {{"enabled", profile.enabled()}, {"campaigns", campaigns}, {"metrics", metrics}};
        }

        void fromJson(const json& data, Profile& profile) {
            profile.setEnabled(data.value("enabled", false));
            const json& campaigns = data.at("campaigns");

            for (int id = 0; id < CompanyInfo::COMPANY_COUNT && id < static_cast<int>(campaigns.size()); ++id)
                fromJson(campaigns[static_cast<std::size_t>(id)], profile.company(id));

            for (const auto& [id, value] : data.at("metrics").items())
                if (profile.badges().hasMetric(id))
                    profile.badges().metric(id).setValue(value.get<double>());
        }

    } // namespace

    void GameStorage::init() {
        current_ = 0;
        signalReady.dispatch();
    }

    void GameStorage::load() {
        profiles_.clear();

        for (int i = 0; i < PROFILES_COUNT; ++i)
            profiles_.push_back(std::make_unique<Profile>());

        const fs::path file = saveFile();
        std::ifstream in(file);

        if (!in)
            return;

        try {
            const json data = json::parse(in);
            const json& profiles = data.at("profiles");

            for (std::size_t i = 0; i < profiles.size() && i < profiles_.size(); ++i)
                fromJson(profiles[i], *profiles_[i]);
        } catch (const json::exception& e) {
            std::fprintf(stderr, "save file %s is damaged (%s), starting with empty profiles\n", file.c_str(), e.what());

            for (auto& profile : profiles_)
                profile = std::make_unique<Profile>();
        }
    }

    void GameStorage::save() {
        json profiles = json::array();

        for (const auto& profile : profiles_)
            profiles.push_back(toJson(*profile));

        // Write a temporary file then rename it, so a crash never leaves a
        // half-written save.
        const fs::path file = saveFile();
        const fs::path temporary = file.string() + ".tmp";
        std::error_code error;
        fs::create_directories(file.parent_path(), error);

        {
            std::ofstream out(temporary, std::ios::trunc);
            out << json{{"version", kSaveVersion}, {"profiles", profiles}}.dump(4) << '\n';

            if (!out) {
                std::fprintf(stderr, "cannot write %s\n", temporary.c_str());
                return;
            }
        }

        fs::rename(temporary, file, error);

        if (error)
            std::fprintf(stderr, "cannot write %s\n", file.c_str());
    }

    void GameStorage::createProfile(int id) {
        profiles_[static_cast<std::size_t>(id)]->reset();
        profiles_[static_cast<std::size_t>(id)]->setEnabled(true);
    }

    void GameStorage::copyProfile(int source, int target) {
        auto copy = std::make_unique<Profile>();
        fromJson(toJson(*profiles_[static_cast<std::size_t>(source)]), *copy);
        profiles_[static_cast<std::size_t>(target)] = std::move(copy);
    }

} // namespace takeover
