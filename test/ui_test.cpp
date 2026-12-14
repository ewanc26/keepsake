// Unit tests for ui::run — the terminal command loop, the largest
// previously-untested seam: every in-game verb (go/take/use/talk/attack/
// quests/save/quit) plus the corrupt-save location recovery and the
// RemoteEventPoll "(Elsewhere)" printing, driven end to end with scripted
// input through the real World/Character/Progress content. The RecordStore
// is a test stub recording calls, so no save file or PDS is touched;
// ui/terminal.cpp only needs `src/` and never includes wolfram (see
// AGENTS.md's module boundary rules), so this needs no network either.

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "quest/quest.hpp"
#include "ui/terminal.hpp"
#include "world/world.hpp"

namespace {

int g_failures = 0;

#define CHECK(expr)                                                            \
    do {                                                                       \
        if (!(expr)) {                                                         \
            std::cerr << "FAILED: " << #expr                                   \
                      << " at ui_test.cpp:" << __LINE__ << "\n";               \
            ++g_failures;                                                      \
        }                                                                      \
    } while (0)

// Records what the loop did to the store: how many saves, the last saved
// snapshot, and every achievement/event broadcast handed to it.
class RecordingStore : public keepsake::sync::RecordStore {
  public:
    keepsake::save::LoadStatus load(keepsake::save::SaveData &) override {
        return keepsake::save::LoadStatus::Missing;
    }
    bool save(const keepsake::save::SaveData &data) override {
        lastSaved = data;
        ++saveCount;
        return true;
    }
    void recordAchievement(const std::string &id,
                           const std::string &) override {
        achievements.push_back(id);
    }
    void recordEvent(const std::string &kind, const std::string &locationId,
                     const std::string &) override {
        events.push_back(kind + "@" + locationId);
    }

    int saveCount = 0;
    keepsake::save::SaveData lastSaved;
    std::vector<std::string> achievements;
    std::vector<std::string> events;
};

} // namespace

int main() {
    using keepsake::entity::Character;
    using keepsake::quest::Progress;

    // A save pointing at a location that doesn't exist recovers to the
    // gatehouse instead of crashing — and the recovery is what gets
    // saved back.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        progress.location = "no_such_room";
        RecordingStore store;

        std::istringstream in("quit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        CHECK(progress.location == "gatehouse");
        CHECK(store.saveCount == 1);
        CHECK(out.str().find("the Gatehouse") != std::string::npos);
    }

    // Walking and looking: the armory run — go north, go east, look —
    // ends at the armory with the sword visible to take.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        std::istringstream in("go north\ngo east\nlook\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        CHECK(progress.location == "armory");
        CHECK(out.str().find("the Armory") != std::string::npos);
        CHECK(out.str().find("You can't go that way.") == std::string::npos);
    }

    // take + use: pick up the iron sword in the armory and apply it —
    // a permanent +3 attack through the one-shot upgrade path.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        std::istringstream in(
            "go north\ngo east\ntake iron sword\nuse iron sword\nstats\n"
            "quit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        CHECK(player.attack == 7); // 4 base + 3 sword
        CHECK(player.itemCount("iron_sword") == 0);
        // The take persisted a flag so reconcile() won't respawn it.
        CHECK(keepsake::quest::hasFlag(progress, "item.taken.armory.iron_sword"));
        CHECK(out.str().find("Attack +3.") != std::string::npos);

        // And it really doesn't respawn: a fresh world reconciled against
        // the same progress has no sword in the armory.
        keepsake::world::World reloaded =
            keepsake::world::World::createDefault();
        reloaded.reconcile(progress);
        CHECK(reloaded.find("armory")->itemIds.empty());
    }

    // talk: the Watcher's watchtower branch starts the_bell through plain
    // dialogue (option 4, then "I'll see about the bell."), and the
    // quests command lists it in progress.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        std::istringstream in("go north\ntalk watcher\n4\n1\nquests\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        CHECK(keepsake::quest::hasFlag(progress, "quest.the_bell.started"));
        CHECK(out.str().find("The Quiet Bell — in progress") !=
              std::string::npos);
        // Dialogue alone broadcasts nothing — no quest completed here.
        CHECK(store.achievements.empty());
    }

    // attack + broadcast: a one-hit kill of the belfry crow (attack far
    // above its HP) completes the_bell, reconciles the belfry — the crow
    // is gone from the live world — and broadcasts the achievement and
    // event to the store, exactly the records a signed-in PDS write and
    // firehose other players would see.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        player.attack = 50; // one strike kills before the crow can counter
        Progress progress;
        progress.location = "watchtower_top";
        RecordingStore store;

        std::istringstream in("attack\nlook\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        CHECK(keepsake::quest::hasFlag(progress, "quest.the_bell.complete"));
        CHECK(world.find("watchtower_top")->enemyId == std::nullopt);
        CHECK(out.str().find("a carrion crow falls") != std::string::npos);
        CHECK(store.achievements.size() == 1);
        CHECK(store.achievements[0] == "the_bell");
        CHECK(store.events.size() == 1);
        CHECK(store.events[0] == "questCompleted@watchtower_top");

        // The loot was a real pickup, and a re-reconciled world keeps the
        // belfry peaceful.
        CHECK(player.itemCount("brass_spyglass") == 1);
        Progress sameProgress = progress;
        world.reconcile(sameProgress);
        CHECK(world.find("watchtower_top")->enemyId == std::nullopt);
    }

    // Remote event poll: drained events print as "(Elsewhere)" ambient
    // lines between turns, display-only — nothing the poll returns ever
    // needs to touch World/Progress (see terminal.hpp).
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        // One queued line for the first turn, then nothing.
        int turns = 0;
        keepsake::ui::RemoteEventPoll poll = [&turns]() {
            std::vector<std::string> lines;
            if (turns++ == 0) {
                lines.push_back(
                    "[did:plc:nobody] enemyDefeated at abyss: some other "
                    "player's news.");
            }
            return lines;
        };

        std::istringstream in("look\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out, poll);

        std::string text = out.str();
        CHECK(text.find("(Elsewhere) [did:plc:nobody] enemyDefeated at "
                        "abyss: some other player's news.") !=
              std::string::npos);
        CHECK(world.find("courtyard")->npcId.has_value()); // untouched
    }

    // Unknown verbs fall through to a hint, not a crash — and the session
    // continues afterwards.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        std::istringstream in("frobnicate\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        CHECK(out.str().find("I don't understand that.") != std::string::npos);
        CHECK(store.saveCount == 1); // quit still saved
    }

    // Reading a lore note: `use` prints the note's text, keeps the note
    // (re-readable any number of times), and neither consumes it nor
    // touches any stat. Seeded worlds surface notes through the
    // applyWorldSeed cache spots; here one is placed directly so the
    // loop's read path itself is deterministic.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        progress.location = "chapel";
        if (keepsake::world::Location *chapelRoom = world.find("chapel")) {
            chapelRoom->itemIds.push_back("note.watch_log");
        }
        RecordingStore store;

        std::istringstream in("look\ntake watch log page\nuse watch log "
                             "page\nuse watch log page\ninventory\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        const std::string text = out.str();
        CHECK(text.find("You take the watch log page.") != std::string::npos);
        CHECK(text.find("You read the watch log page:") != std::string::npos);
        // The registry's actual note body reached the player.
        CHECK(text.find("undercroft door") != std::string::npos);
        // Twice-read, still held: nothing consumed, no stat moved.
        CHECK(player.itemCount("note.watch_log") == 1);
        CHECK(player.attack == 4 && player.defense == 1);
        CHECK(keepsake::quest::hasFlag(progress,
                                       "item.taken.chapel.note.watch_log"));
    }

    // The opening (the premise): the banner hooks the letter, the
    // gatehouse carries it, and the first-minute experience is reading it
    // — take and re-read work on turn one, while the world stays intact.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        std::istringstream in("look\ntake open letter\nuse open letter\n"
                             "use open letter\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        std::string text = out.str();
        CHECK(text.find("You came because of the letter.") !=
              std::string::npos);
        CHECK(text.find("You take the open letter.") != std::string::npos);
        CHECK(text.find("You read the open letter:") != std::string::npos);
        // The letter's premise beats survive to the player verbatim.
        CHECK(text.find("remembers names") != std::string::npos);
        CHECK(text.find("begin politely") != std::string::npos);
        // Re-readable, never consumed, no stat moved.
        CHECK(player.itemCount("note.open_letter") == 1);
        CHECK(player.attack == 4 && player.defense == 1);
        CHECK(keepsake::quest::hasFlag(
            progress, "item.taken.gatehouse.note.open_letter"));
    }

    // Teaching the locket (the premise's protection): use it and its hollow
    // learns your mark — the worldSeed this character wanders under — once,
    // with the second use reading back what it already knows.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        player.worldSeed = "0123456789abcdef";
        player.addItem("silver_locket");
        Progress progress;
        RecordingStore store;

        std::istringstream in("use silver locket\nuse silver locket\n"
                             "quests\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        std::string text = out.str();
        // The first use teaches it the mark, and the mark is the whole mark.
        CHECK(text.find("speak your own mark into") != std::string::npos);
        CHECK(text.find("0123456789abcdef") != std::string::npos);
        // The teaching is one-way and not consumed.
        CHECK(text.find("already knows you") != std::string::npos);
        CHECK(player.itemCount("silver_locket") == 1);
        CHECK(keepsake::quest::hasFlag(progress, "locket.taught"));
        // The flag survives into the save — the locket's memory is the
        // save's memory.
        CHECK(keepsake::quest::hasFlag(store.lastSaved.progress,
                                       "locket.taught"));
    }

    // An unnamed character — no worldSeed yet — cannot teach what they do
    // not have; the locket waits instead of learning empty air.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        player.addItem("silver_locket");
        Progress progress;
        RecordingStore store;

        std::istringstream in("use silver locket\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);

        std::string text = out.str();
        CHECK(text.find("no mark comes to your lips") != std::string::npos);
        CHECK(!keepsake::quest::hasFlag(progress, "locket.taught"));
    }

    // examine: a room detail, an item you hold, an NPC and an enemy; an
    // unknown noun says so.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        player.addItem("health_potion");
        Progress progress;
        RecordingStore store;

        std::istringstream in(
            "examine gate\nx the mark\nexamine health potion\n"
            "examine unicorn\ngo north\nexamine watcher\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        std::string text = out.str();
        CHECK(text.find("was let in") != std::string::npos);
        CHECK(text.find("Thumbs have polished") != std::string::npos);
        CHECK(text.find("small clay vial") != std::string::npos);
        CHECK(text.find("You see nothing like that to examine.") !=
              std::string::npos);
        CHECK(text.find("pike that has lost its head") != std::string::npos);
    }

    // search: a find is handed over once, remembered in a flag, and a
    // second search finds nothing more.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        std::istringstream in("search\nsearch\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        std::string text = out.str();
        CHECK(player.itemCount("note.keepers_rota") == 1);
        CHECK(keepsake::quest::hasFlag(progress, "found.gatehouse"));
        CHECK(text.find("find nothing more") != std::string::npos);
        // Only the first, successful search is announced.
        CHECK(store.events.size() == 1);
        CHECK(store.events[0] == "secretFound@gatehouse");
        // A room with no find says so.
        keepsake::world::World world2 = keepsake::world::World::createDefault();
        Character player2;
        Progress progress2;
        progress2.location = "undercroft";
        std::istringstream in2("search\nquit\n");
        std::ostringstream out2;
        keepsake::ui::run(world2, player2, progress2, store, in2, out2);
        CHECK(out2.str().find("nothing but dust") != std::string::npos);
    }

    // Time spent: the third entry to a room sets known.<room>, and the
    // room's third-visit line appears only from then on.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;

        std::istringstream in(
            "go north\ngo south\ngo north\ngo south\ngo north\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        CHECK(keepsake::quest::hasFlag(progress, "seen.courtyard"));
        CHECK(keepsake::quest::hasFlag(progress, "again.courtyard"));
        CHECK(keepsake::quest::hasFlag(progress, "known.courtyard"));
        CHECK(!keepsake::quest::hasFlag(progress, "known.gatehouse"));
        std::string text = out.str();
        size_t first = text.find("walk the yard blind");
        CHECK(first != std::string::npos);
        CHECK(text.find("walk the yard blind", first + 1) ==
              std::string::npos);
    }

    // Quest state changes the room without rewriting its description.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        keepsake::quest::setFlag(progress, "quest.the_nameless.complete");
        keepsake::quest::setFlag(progress, "ending.talked");
        progress.location = "abyss";
        world.reconcile(progress);
        RecordingStore store;

        std::istringstream in("look\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        CHECK(out.str().find("allowed to leave it") != std::string::npos);
        CHECK(out.str().find("did not leave quietly") == std::string::npos);

        // An old save has the quest flag but neither ending flag.
        keepsake::world::World world2 = keepsake::world::World::createDefault();
        Progress old;
        keepsake::quest::setFlag(old, "quest.the_nameless.complete");
        old.location = "abyss";
        world2.reconcile(old);
        std::istringstream in2("look\nquit\n");
        std::ostringstream out2;
        Character player2;
        keepsake::ui::run(world2, player2, old, store, in2, out2);
        CHECK(out2.str().find("The place is empty.") != std::string::npos);
        CHECK(out2.str().find("allowed to leave it") == std::string::npos);
    }

    // The secret side quest end to end: search the chapel, search the
    // vestry (which starts the quest), take the other shard from the bone
    // chamber, combine, and set the name back on the Wall of Names. It
    // stays out of the quest log until started, and broadcasts on finish.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        player.worldSeed = "0123456789abcdef";
        Progress progress;
        RecordingStore store;
        progress.location = "chapel";
        keepsake::quest::setFlag(progress, "quest.keep_cleared.complete");
        world.reconcile(progress);

        std::istringstream in(
            "quests\nsearch\ngo east\nsearch\nquests\ngo west\ngo down\n"
            "go down\ngo down\ngo north\nsearch\ngo south\ngo west\n"
            "combine left slate shard with right slate shard\n"
            "use warden's slate\nexamine gap\nexamine name rubbing\nquit\n");
        // The crypt route above is walked by hand: chapel -> undercroft ->
        // crypt_stair -> crypt, so the path needs those exits open.
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        std::string text = out.str();
        CHECK(text.find("A Name Struck Out") != std::string::npos);
        CHECK(keepsake::quest::hasFlag(progress,
                                       "quest.the_struck_name.started"));
        CHECK(keepsake::quest::hasFlag(progress,
                                       "quest.the_struck_name.complete"));
        CHECK(player.itemCount("wardens_slate") == 0);
        CHECK(player.itemCount("name_rubbing") == 1);
        CHECK(text.find("The sixth-row plaque reads EDDA HARROW") !=
              std::string::npos);
        // The keepsake is identity-tied, from the pinned worldSeed.
        CHECK(text.find("characters 012345") != std::string::npos);
        // Finishing a secret quest broadcasts no achievement, and its
        // completion note carries no room: nothing on the firehose points
        // at the vestry or the Wall of Names.
        CHECK(store.achievements.empty());
        bool bareCompletion = false;
        for (const auto &event : store.events) {
            if (event == "questCompleted@") bareCompletion = true;
            CHECK(event.find("vestry") == std::string::npos);
            CHECK(event.find("names_wall") == std::string::npos);
            CHECK(event.find("the_struck_name") == std::string::npos);
        }
        CHECK(bareCompletion);
    }
    {
        // Before it is found, the secret quest is not listed.
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        RecordingStore store;
        std::istringstream in("quests\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        CHECK(out.str().find("A Name Struck Out") == std::string::npos);
    }

    // combine: the whetstone and a rusty dagger make a honed dagger; a
    // pair with no recipe, or a missing ingredient, changes nothing.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        player.addItem("whetstone");
        player.addItem("rusty_dagger");
        player.addItem("health_potion");
        Progress progress;
        RecordingStore store;

        std::istringstream in(
            "combine whetstone with health potion\n"
            "combine whetstone with iron sword\n"
            "combine whetstone with rusty dagger\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        std::string text = out.str();
        CHECK(text.find("They don't fit together.") != std::string::npos);
        CHECK(text.find("You don't have both of those.") != std::string::npos);
        CHECK(player.itemCount("honed_dagger") == 1);
        CHECK(player.itemCount("whetstone") == 0);
        CHECK(player.itemCount("rusty_dagger") == 0);
    }

    // Talking the Nameless Thing down records how it ended, and the
    // Watcher answers to it the next time you speak.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        progress.location = "abyss";
        RecordingStore store;

        std::istringstream in("talk nameless_thing\n1\n1\n1\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        CHECK(keepsake::quest::hasFlag(progress, "ending.talked"));
        CHECK(store.achievements.size() == 1);

        keepsake::world::World world2 = keepsake::world::World::createDefault();
        Progress later = progress;
        later.location = "courtyard";
        world2.reconcile(later);
        std::istringstream in2("talk watcher\n3\nquit\n");
        std::ostringstream out2;
        keepsake::ui::run(world2, player, later, store, in2, out2);
        CHECK(out2.str().find("his back to it") != std::string::npos);
    }

    // A kill that completes no quest is announced as enemyDefeated; a
    // quest-completing kill is announced once, as questCompleted.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        player.attack = 50;
        Progress progress;
        progress.location = "spider_den";
        RecordingStore store;
        std::istringstream in("attack\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        CHECK(store.events.size() == 1);
        CHECK(store.events[0] == "enemyDefeated@spider_den");
        CHECK(store.achievements.empty());
    }

    // Finds that set flags (the chapel panel, the vestry shard) are not
    // announced, so the secret quest's rooms stay off the firehose.
    {
        keepsake::world::World world = keepsake::world::World::createDefault();
        Character player;
        Progress progress;
        progress.location = "chapel";
        RecordingStore store;
        std::istringstream in("search\ngo east\nsearch\nquit\n");
        std::ostringstream out;
        keepsake::ui::run(world, player, progress, store, in, out);
        CHECK(store.events.empty());
    }

    std::cout << "ui_test " << (g_failures ? "FAILED" : "OK") << "\n";
    return g_failures ? 1 : 0;
}
