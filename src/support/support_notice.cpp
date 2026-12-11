#include "support/support_notice.hpp"

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>

#include "util/xdg.hpp"

namespace keepsake::support {

bool isDue(const SupportState &state, long long nowMs) {
    if (state.optedOut || !state.firstSeenMs) return false;
    if (nowMs - *state.firstSeenMs < kFirstRunDelayMs) return false;
    return !state.lastShownMs || nowMs - *state.lastShownMs >= kShowIntervalMs;
}

SupportState parse(const std::string &text) {
    SupportState state;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);
        try {
            if (key == "first_seen_ms") {
                long long v = std::stoll(value);
                if (v >= 0) state.firstSeenMs = v;
            } else if (key == "last_shown_ms") {
                long long v = std::stoll(value);
                if (v >= 0) state.lastShownMs = v;
            } else if (key == "opted_out") {
                state.optedOut = value == "1";
            }
        } catch (const std::exception &) {
            // A damaged line is ignored; the rest of the file still counts.
        }
    }
    return state;
}

std::string serialise(const SupportState &state) {
    std::ostringstream out;
    if (state.firstSeenMs) out << "first_seen_ms=" << *state.firstSeenMs << "\n";
    if (state.lastShownMs) out << "last_shown_ms=" << *state.lastShownMs << "\n";
    out << "opted_out=" << (state.optedOut ? 1 : 0) << "\n";
    return out.str();
}

std::string stateFilePath() { return keepsake::util::keepsakeDataDir() + "/support-notice"; }

bool maybeShow(std::ostream &out, bool interactive, long long nowMs,
               const std::string &path) {
    SupportState state;
    {
        std::ifstream in(path);
        if (in) state = parse(std::string(std::istreambuf_iterator<char>(in), {}));
    }
    if (!state.firstSeenMs) state.firstSeenMs = nowMs;

    bool show = interactive && !std::getenv("KEEPSAKE_NO_SUPPORT_NOTICE") && isDue(state, nowMs);
    if (show) {
        state.lastShownMs = nowMs;
        out << "Keepsake is free and open source. If you'd like to help keep it going, "
               "see the Support section of the README. Hide this with `keepsake support off`.\n";
    }
    std::ofstream(path) << serialise(state);
    return show;
}

} // namespace keepsake::support
