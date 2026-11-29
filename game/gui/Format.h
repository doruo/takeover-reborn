// Format.h - text formatting helpers.
#pragma once

#include <string>

namespace takeover::format {

    /// "m:ss", "h:mm:ss.mmm"....
    std::string time(double seconds, bool showHours, bool showMinutes, bool showSeconds, bool showMilliseconds);

} // namespace takeover::format
