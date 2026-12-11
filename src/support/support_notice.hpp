#ifndef KEEPSAKE_SUPPORT_SUPPORT_NOTICE_HPP
#define KEEPSAKE_SUPPORT_SUPPORT_NOTICE_HPP

#include <optional>
#include <ostream>
#include <string>

namespace keepsake::support {

// An occasional one-line hint about supporting Keepsake. Printed to stderr
// before an interactive play session, never in scripts, pipes or CI, and
// never during export/import/other commands. Shown no sooner than two weeks
// after the first run, and at most once every 180 days. `keepsake support
// off` opts out for good; `keepsake support on` opts back in.

struct SupportState {
    std::optional<long long> firstSeenMs;
    std::optional<long long> lastShownMs;
    bool optedOut = false;
};

constexpr long long kFirstRunDelayMs = 14LL * 24 * 60 * 60 * 1000;
constexpr long long kShowIntervalMs = 180LL * 24 * 60 * 60 * 1000;

// Pure rule, unit tested directly.
bool isDue(const SupportState &state, long long nowMs);

// Parses `key=value` lines; anything malformed is ignored.
SupportState parse(const std::string &text);
std::string serialise(const SupportState &state);

// <data dir>/support-notice
std::string stateFilePath();

// Loads the state (default when missing), records the first run, prints the
// hint if it is due and this is an interactive terminal, and saves. Returns
// true if the hint was printed. Honours KEEPSAKE_NO_SUPPORT_NOTICE.
bool maybeShow(std::ostream &out, bool interactive, long long nowMs,
               const std::string &path);

} // namespace keepsake::support

#endif
