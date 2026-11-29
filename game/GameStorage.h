// GameStorage.h - the three profile slots and their save file, profiles.json.
#pragma once

#include "engine/core/Signal.h"
#include "game/progress/Profile.h"

#include <memory>
#include <string>
#include <vector>

namespace takeover {

    class GameStorage {
    public:
        static constexpr int PROFILES_COUNT = 3;

        /// Dispatched once the storage is ready.
        kiln::Signal<> signalReady;

        void init();
        void load();
        void save();

        [[nodiscard]] Profile& currentProfile() { return *profiles_[static_cast<std::size_t>(current_)]; }
        [[nodiscard]] Profile& profile(int id) { return *profiles_[static_cast<std::size_t>(id)]; }
        void selectProfile(int id) { current_ = id; }
        void createProfile(int id);
        void eraseProfile(int id) { profiles_[static_cast<std::size_t>(id)]->reset(); }
        void copyProfile(int source, int target);
        [[nodiscard]] bool isOnline() const { return false; }

    private:
        std::vector<std::unique_ptr<Profile>> profiles_;
        int current_ = 0;
    };

} // namespace takeover
