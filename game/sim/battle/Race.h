// Race.h - the factions and unit categories.
#pragma once

#include <string>
#include <string_view>

namespace takeover {

    /// Values are the Haxe enum indexes, which the original switches on.
    enum class Race { TheEmpire = 0, Westaria = 1, TheKhaganate = 2, TheCult = 3, Bandits = 4 };

    enum class UnitType { Infantry = 0, Archers = 1, Cavalry = 2, Siege = 3, Magic = 4 };

    [[nodiscard]] inline int index(Race race) { return static_cast<int>(race); }
    [[nodiscard]] inline int index(UnitType type) { return static_cast<int>(type); }
    [[nodiscard]] std::string raceTag(Race race); ///< Haxe enum constructor name ("Westaria"...).

    /// The race of a data file name ("Empire", "Westaria", "Khaganate", "Cult",
    /// "Bandits"). Throws std::invalid_argument for an unknown name.
    [[nodiscard]] Race raceFromName(std::string_view name);

    namespace unit_types {

        inline constexpr int COUNT = 5;
        [[nodiscard]] UnitType fromString(const std::string& name, bool* ok = nullptr);
        [[nodiscard]] std::string toString(UnitType type);
        [[nodiscard]] UnitType fromInt(int value);
        [[nodiscard]] inline int toInt(UnitType type) { return static_cast<int>(type); }

    } // namespace unit_types

} // namespace takeover
