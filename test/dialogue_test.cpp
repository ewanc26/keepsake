// Unit tests for dialogue::Tree traversal and dialogue::run's interactive
// loop, exercised against the real "watcher" NPC content in
// dialogue.cpp's npcRegistry() — dialogue/ has no external content format
// yet (see AGENTS.md), so this content *is* what run() actually plays.

#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "dialogue/dialogue.hpp"

namespace {

int g_failures = 0;

#define CHECK(expr)                                                            \
    do {                                                                       \
        if (!(expr)) {                                                         \
            std::cerr << "FAILED: " << #expr                                   \
                      << " at dialogue_test.cpp:" << __LINE__ << "\n";         \
            ++g_failures;                                                      \
        }                                                                      \
    } while (0)

} // namespace

int main() {
    using namespace keepsake::dialogue;
    using keepsake::entity::Character;
    using keepsake::quest::Progress;

    // findNpcDef: known and unknown ids.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        CHECK(watcher != nullptr);
        CHECK(findNpcDef("no_such_npc") == nullptr);
    }

    // Tree::find.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        CHECK(watcher->tree.find("start") != nullptr);
        CHECK(watcher->tree.find("nonexistent_node") == nullptr);
    }

    // Direct accept path: option 2 at "start" sets the quest-started flag
    // and grants a health potion, then the "accept" node's only option
    // ends the dialogue (empty nextNodeId).
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;
        std::istringstream in("2\n1\n");
        std::ostringstream out;

        run(*watcher, player, progress, in, out);

        CHECK(keepsake::quest::hasFlag(progress, "quest.keep_cleared.started"));
        CHECK(player.itemCount("health_potion") == 1);
    }

    // Lore path then accept: option 1 ("What happened here?") goes to
    // "lore", then option 1 there also sets the flag and grants the item —
    // two different routes to the same outcome.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;
        std::istringstream in("1\n1\n1\n");
        std::ostringstream out;

        run(*watcher, player, progress, in, out);

        CHECK(keepsake::quest::hasFlag(progress, "quest.keep_cleared.started"));
        CHECK(player.itemCount("health_potion") == 1);
        CHECK(out.str().find("Wardens") != std::string::npos);
    }

    // Declining ("Just passing through.") ends immediately with no flag and
    // no item.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;
        std::istringstream in("3\n");
        std::ostringstream out;

        run(*watcher, player, progress, in, out);

        CHECK(
            !keepsake::quest::hasFlag(progress, "quest.keep_cleared.started"));
        CHECK(player.inventory.empty());
    }

    // The item grant is one-time per flag: reaching "accept" twice (two
    // separate run() calls sharing the same progress) only grants the
    // potion the first time.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;

        std::istringstream in1("2\n1\n");
        std::ostringstream out1;
        run(*watcher, player, progress, in1, out1);
        CHECK(player.itemCount("health_potion") == 1);

        std::istringstream in2("2\n1\n");
        std::ostringstream out2;
        run(*watcher, player, progress, in2, out2);
        CHECK(player.itemCount("health_potion") == 1);
    }

    // Invalid input (out of range, non-numeric) is reprompted, not
    // crashed on, and doesn't advance the dialogue.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;
        std::istringstream in("0\nabc\n99\n3\n");
        std::ostringstream out;

        run(*watcher, player, progress, in, out);

        CHECK(out.str().find("not one of your options") != std::string::npos);
    }

    // Input exhausted mid-dialogue (getline fails) returns cleanly instead
    // of looping forever.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;
        std::istringstream in(""); // no input at all
        std::ostringstream out;

        run(*watcher, player, progress, in, out);
        CHECK(
            !keepsake::quest::hasFlag(progress, "quest.keep_cleared.started"));
    }

    // "nameless_thing" peaceful branch: "Why are you here?" -> "Let me
    // stand in your place." resolves quest.the_nameless.complete directly
    // (not via quest::onEnemyDefeated) and hands over the ring as a gift.
    {
        const NpcDef *nameless = findNpcDef("nameless_thing");
        CHECK(nameless != nullptr);

        Character player;
        Progress progress;
        std::istringstream in("1\n1\n1\n");
        std::ostringstream out;

        run(*nameless, player, progress, in, out);

        CHECK(keepsake::quest::hasFlag(progress, "quest.the_nameless.complete"));
        CHECK(player.itemCount("ring_of_the_watcher") == 1);
    }

    // The "goad" branch leaves the quest unresolved — the encounter falls
    // through to `attack` instead, same as declining to talk at all.
    {
        const NpcDef *nameless = findNpcDef("nameless_thing");
        Character player;
        Progress progress;
        std::istringstream in("1\n2\n1\n");
        std::ostringstream out;

        run(*nameless, player, progress, in, out);

        CHECK(
            !keepsake::quest::hasFlag(progress, "quest.the_nameless.complete"));
        CHECK(player.inventory.empty());
    }

    // The watchtower branch (side quest the_bell): option 4 at "start"
    // reaches the "tower" node; "I'll see about the bell." sets the
    // quest-started flag, "Leave it to the birds." leaves it unset —
    // and either way no item is granted and keep_cleared stays untouched.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        CHECK(watcher->tree.find("tower") != nullptr);

        Character player;
        Progress progress;
        std::istringstream in("4\n1\n");
        std::ostringstream out;
        run(*watcher, player, progress, in, out);

        CHECK(keepsake::quest::hasFlag(progress, "quest.the_bell.started"));
        CHECK(!keepsake::quest::hasFlag(progress, "quest.keep_cleared.started"));
        CHECK(player.inventory.empty());
        CHECK(out.str().find("barn door") != std::string::npos);

        // Declining the ask leaves the quest untouched.
        Character player2;
        Progress progress2;
        std::istringstream in2("4\n2\n");
        std::ostringstream out2;
        run(*watcher, player2, progress2, in2, out2);

        CHECK(!keepsake::quest::hasFlag(progress2, "quest.the_bell.started"));
    }

    // The abyss acknowledges a taught locket: the gated option (the
    // requireFlag field, exercised here against real content) only
    // appears while the flag is set, and it leads to the thing reading
    // the hollow and standing down the peaceful way.
    //
    // Unlocked gate: an untaught locket hides the option, and the
    // numbering stays dense — no gap where the option would have been.
    {
        const NpcDef *thing = findNpcDef("nameless_thing");
        CHECK(thing != nullptr);
        Progress plain;
        Character player;
        std::istringstream in("1\n2\n");
        std::ostringstream out;
        run(*thing, player, plain, in, out);
        CHECK(out.str().find("Hold up the locket.") == std::string::npos);
        CHECK(out.str().find("cannot wear") == std::string::npos);
    }

    // Taught gate: the option appears, numbering stays dense, and the
    // locket's witness resolves the last quest peacefully.
    {
        const NpcDef *thing = findNpcDef("nameless_thing");
        Progress taught;
        keepsake::quest::setFlag(taught, "locket.taught");
        Character player;
        std::istringstream in("3\n1\n1\n");
        std::ostringstream out;
        run(*thing, player, taught, in, out);

        CHECK(out.str().find("Hold up the locket.") != std::string::npos);
        CHECK(out.str().find("the one thing down here I cannot wear") !=
              std::string::npos);
        CHECK(keepsake::quest::hasFlag(taught, "quest.the_nameless.complete"));
        CHECK(player.itemCount("ring_of_the_watcher") == 1);
    }

    // Every authored tree is closed: each option and start variant points
    // at a node that exists, and every node can be reached from the
    // default start or one of the variants, so no written line is dead.
    for (const char *id : {"watcher", "nameless_thing"}) {
        const NpcDef *npc = findNpcDef(id);
        CHECK(npc != nullptr);
        if (npc == nullptr) continue;
        std::vector<std::string> reached;
        std::vector<std::string> pending = {npc->tree.startNodeId};
        for (const auto &v : npc->tree.variants) {
            CHECK(npc->tree.find(v.nodeId) != nullptr);
            pending.push_back(v.nodeId);
        }
        while (!pending.empty()) {
            std::string at = pending.back();
            pending.pop_back();
            if (std::find(reached.begin(), reached.end(), at) != reached.end())
                continue;
            const Node *node = npc->tree.find(at);
            CHECK(node != nullptr);
            if (node == nullptr) continue;
            reached.push_back(at);
            for (const auto &opt : node->options) {
                if (!opt.nextNodeId.empty()) pending.push_back(opt.nextNodeId);
            }
        }
        CHECK(reached.size() == npc->tree.nodes.size());
        CHECK(!npc->description.empty());
    }

    // Opening node: the default with no progress, then the first variant
    // that matches, in authored order.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Progress p;
        CHECK(openingNode(*watcher, p)->id == "start");
        keepsake::quest::setFlag(p, "quest.keep_cleared.complete");
        CHECK(openingNode(*watcher, p)->id == "cleared");
        keepsake::quest::setFlag(p, "quest.the_keepsake.complete");
        CHECK(openingNode(*watcher, p)->id == "keepsake_back");
        keepsake::quest::setFlag(p, "quest.the_nameless.complete");
        // An old save: complete, but neither ending recorded.
        CHECK(openingNode(*watcher, p)->id == "after_neutral");
        keepsake::quest::setFlag(p, "ending.fought");
        CHECK(openingNode(*watcher, p)->id == "after_fought");
        Progress q;
        keepsake::quest::setFlag(q, "quest.the_nameless.complete");
        keepsake::quest::setFlag(q, "ending.talked");
        CHECK(openingNode(*watcher, q)->id == "after_talked");
    }

    // Topics unlock with progress and retire once heard: with the tally
    // found, the hub offers it; after it is heard the option is gone and
    // the flag it sets is recorded.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;
        keepsake::quest::setFlag(progress, "watcher.tally");
        // start -> "Ask about something else." (5) -> hub; the tally topic
        // is hub option 3 here (keepers and "anything else" come first).
        std::istringstream in("5\n3\n1\n8\n");
        std::ostringstream out;
        run(*watcher, player, progress, in, out);
        CHECK(keepsake::quest::hasFlag(progress, "topic.tally"));
        std::string text = out.str();
        CHECK(text.find("About the tally marks on the well.") !=
              std::string::npos);
        // The second time the hub is shown the tally option is gone: the
        // text appears once in the transcript, not twice.
        size_t first = text.find("About the tally marks on the well.");
        CHECK(text.find("About the tally marks on the well.", first + 1) ==
              std::string::npos);
        // The topic never appears for a player who has not found it.
        Progress none;
        Character other;
        std::istringstream in2("5\n7\n");
        std::ostringstream out2;
        run(*watcher, other, none, in2, out2);
        CHECK(out2.str().find("tally marks") == std::string::npos);
    }

    // The peaceful resolution records how it ended, alongside the quest
    // flag; the Nameless Thing opens differently once a struck name has
    // been set back.
    {
        const NpcDef *thing = findNpcDef("nameless_thing");
        Character player;
        Progress progress;
        // start -> explain (1) -> relieve (1) -> end (1).
        std::istringstream in("1\n1\n1\n");
        std::ostringstream out;
        run(*thing, player, progress, in, out);
        CHECK(keepsake::quest::hasFlag(progress, "quest.the_nameless.complete"));
        CHECK(keepsake::quest::hasFlag(progress, "ending.talked"));
        CHECK(keepsake::quest::hasFlag(progress, "ending.recorded"));
        CHECK(!keepsake::quest::hasFlag(progress, "ending.fought"));
        CHECK(player.itemCount("ring_of_the_watcher") == 1);

        Progress named;
        keepsake::quest::setFlag(named, "quest.the_struck_name.complete");
        CHECK(openingNode(*thing, named)->id == "start_named");
        Progress plain;
        CHECK(openingNode(*thing, plain)->id == "start");
    }

    // No stage of progress hides a path the player needs: with the
    // undercroft cleared the Watcher still lets the bell quest be started
    // (the hub's "anything else" topic), and after the secret quest the
    // Nameless Thing still offers the locket to a player who taught it.
    {
        const NpcDef *watcher = findNpcDef("watcher");
        Character player;
        Progress progress;
        keepsake::quest::setFlag(progress, "quest.keep_cleared.complete");
        // cleared -> hub (2), tower topic (2), "I'll see about the bell."
        std::istringstream in("2\n2\n1\n");
        std::ostringstream out;
        run(*watcher, player, progress, in, out);
        CHECK(keepsake::quest::hasFlag(progress, "quest.the_bell.started"));

        // Once the bell is done the topic is gone.
        Progress done;
        keepsake::quest::setFlag(done, "quest.the_bell.complete");
        std::istringstream in2("5\n8\n");
        std::ostringstream out2;
        Character other;
        run(*watcher, other, done, in2, out2);
        CHECK(out2.str().find("anything else that needs looking at") ==
              std::string::npos);

        const NpcDef *thing = findNpcDef("nameless_thing");
        Progress named;
        keepsake::quest::setFlag(named, "quest.the_struck_name.complete");
        keepsake::quest::setFlag(named, "locket.taught");
        std::istringstream in3("3\n1\n1\n");
        std::ostringstream out3;
        Character third;
        run(*thing, third, named, in3, out3);
        CHECK(out3.str().find("Hold up the locket.") != std::string::npos);
        CHECK(out3.str().find("the one thing down here I cannot wear") !=
              std::string::npos);
        CHECK(keepsake::quest::hasFlag(named, "quest.the_nameless.complete"));
    }

    std::cout << "dialogue_test " << (g_failures ? "FAILED" : "OK") << "\n";
    return g_failures ? 1 : 0;
}
