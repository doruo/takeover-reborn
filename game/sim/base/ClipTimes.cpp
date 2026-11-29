#include "game/sim/base/ClipTimes.h"

#include <map>

namespace takeover::clip_times {

    namespace {
        std::map<std::string, double, std::less<>>& times() {
            static std::map<std::string, double, std::less<>> clips;
            return clips;
        }
    } // namespace

    void set(const std::string& clip, double milliseconds) { times()[clip] = milliseconds; }

    double get(std::string_view clip) {
        const auto found = times().find(clip);
        return found == times().end() ? 0 : found->second;
    }

} // namespace takeover::clip_times
