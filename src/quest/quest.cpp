#include "quest/quest.hpp"

#include <algorithm>

namespace keepsake::quest {

bool hasFlag(const Progress &progress, const std::string &flag) {
    return std::find(progress.flags.begin(), progress.flags.end(), flag) !=
           progress.flags.end();
}

void setFlag(Progress &progress, const std::string &flag) {
    if (!hasFlag(progress, flag)) progress.flags.push_back(flag);
}

const std::vector<QuestDef> &allQuests() {
    static const std::vector<QuestDef> quests = {
        {"keep_cleared", "The Weight Below",
         "Something living in the keep's undercroft took the Watcher's "
         "locket — the keepsake that remembers names. Take it back before "
         "whatever is wearing it learns to wear yours.",
         "quest.keep_cleared.started", "quest.keep_cleared.complete"},
        {"the_keepsake", "What the Deep Kept",
         "The locket wasn't taken for its silver, and it didn't wander: it "
         "was carried down, past the crypt, to the vault the Rot Warden "
         "keeps shut — carried like a key looking for its keyhole, and "
         "the keyhole is a name.",
         "quest.the_keepsake.started", "quest.the_keepsake.complete"},
        {"the_nameless", "The Last Door",
         "The vault's last guardian is the thing the open letter warned "
         "you about: nameless, patient, and it begins politely. Decide "
         "what it deserves — the locket's memory, or your answer.",
         "quest.the_nameless.started", "quest.the_nameless.complete"},
        // Side quest, started only through the Watcher's "tower"
        // dialogue node (see dialogue.cpp) and completed by defeating the
        // belfry crow through ordinary combat. Never gates the main line.
        {"the_bell", "The Quiet Bell",
         "The Watcher asks you to bring the keep's voice back: something "
         "large has folded itself over the watchtower bell, and it won't "
         "be argued off.",
         "quest.the_bell.started", "quest.the_bell.complete"},
        // Secret side quest: found by searching the chapel, started by
        // searching the vestry behind it, and finished at the Wall of
        // Names by a `use` of the combined slate (see ui::terminal).
        {"the_struck_name", "A Name Struck Out",
         "A keeper named Edda Harrow struck her own name from the ledger "
         "and left her tablet in two halves, one in the vestry and one "
         "somewhere among the dead. Put the name back where it belongs.",
         "quest.the_struck_name.started", "quest.the_struck_name.complete",
         true},
    };
    return quests;
}

std::string questState(const Progress &progress, const QuestDef &quest) {
    if (hasFlag(progress, quest.completeFlag)) return "complete";
    if (hasFlag(progress, quest.startedFlag)) return "in progress";
    return "not started";
}

void onEnemyDefeated(Progress &progress, const std::string &enemyId) {
    if (enemyId == "hollow_knight") {
        setFlag(progress, "quest.keep_cleared.complete");
    } else if (enemyId == "rot_warden") {
        setFlag(progress, "quest.the_keepsake.complete");
    } else if (enemyId == "nameless_thing") {
        // Combat is only one of two ways this quest resolves — see the
        // "nameless_thing" dialogue tree for the peaceful branch, which
        // sets quest.the_nameless.complete directly instead.
        setFlag(progress, "quest.the_nameless.complete");
        // How it ended is remembered separately from that it ended: the
        // rooms and the Watcher answer to the difference.
        setFlag(progress, "ending.fought");
        setFlag(progress, "ending.recorded");
    } else if (enemyId == "carrion_crow") {
        // Side quest the_bell — combat only; there is nothing to talk
        // down in the belfry.
        setFlag(progress, "quest.the_bell.complete");
    }
}

} // namespace keepsake::quest
