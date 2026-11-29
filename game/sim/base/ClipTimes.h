// ClipTimes.h - how long the battle clips last, measured once at startup.
//
// Some spells act when their animation ends, a fireball lands when its fall
// is over. The simulation reads the lengths here, so it never asks the
// display.
#pragma once

#include <string>
#include <string_view>

namespace takeover::clip_times {

    void set(const std::string& clip, double milliseconds);

    /// Milliseconds, 0 for a clip never measured.
    [[nodiscard]] double get(std::string_view clip);

} // namespace takeover::clip_times
