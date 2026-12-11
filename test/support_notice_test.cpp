#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>

#include "support/support_notice.hpp"

using namespace keepsake::support;

namespace {
constexpr long long kDay = 24LL * 60 * 60 * 1000;
constexpr long long kT0 = 1'000'000'000'000LL;
int failures = 0;

void check(bool ok, const char *what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}
} // namespace

int main() {
    SupportState fresh;
    check(!isDue(fresh, kT0 + 1000 * kDay), "no hint without a first run recorded");

    SupportState s;
    s.firstSeenMs = kT0;
    check(!isDue(s, kT0 + 13 * kDay), "no hint in the first two weeks");
    check(isDue(s, kT0 + 14 * kDay), "a hint after two weeks");

    s.lastShownMs = kT0 + 14 * kDay;
    check(!isDue(s, kT0 + 14 * kDay + 179 * kDay), "at most once every 180 days");
    check(isDue(s, kT0 + 14 * kDay + 180 * kDay), "again after 180 days");

    s.optedOut = true;
    check(!isDue(s, kT0 + 1000 * kDay), "the opt-out is permanent");

    SupportState round = parse(serialise(s));
    check(round.firstSeenMs == s.firstSeenMs && round.lastShownMs == s.lastShownMs && round.optedOut,
          "state round-trips through its file format");

    SupportState damaged = parse("first_seen_ms=abc\nlast_shown_ms=-4\nopted_out=yes\nnonsense\n");
    check(!damaged.firstSeenMs && !damaged.lastShownMs && !damaged.optedOut,
          "damaged lines are ignored rather than crashing");

    const char *tmp = std::getenv("TMPDIR");
    std::string path = std::string(tmp ? tmp : "/tmp") + "/keepsake-support-test.txt";
    std::remove(path.c_str());

    std::ostringstream firstRun;
    check(!maybeShow(firstRun, true, kT0, path) && firstRun.str().empty(),
          "first run: no hint, but the first run is recorded");

    std::ostringstream early;
    check(!maybeShow(early, true, kT0 + 14 * kDay - 1, path) && early.str().empty(),
          "still no hint before two weeks");

    std::ostringstream due;
    check(maybeShow(due, true, kT0 + 14 * kDay, path) && !due.str().empty(),
          "the hint prints once two weeks have passed");

    std::ostringstream nextDay;
    check(!maybeShow(nextDay, true, kT0 + 15 * kDay, path) && nextDay.str().empty(),
          "and not again the next day");

    std::ostringstream notTty;
    check(!maybeShow(notTty, false, kT0 + 400 * kDay, path) && notTty.str().empty(),
          "never prints when not an interactive terminal");

    std::remove(path.c_str());
    if (failures) std::printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
