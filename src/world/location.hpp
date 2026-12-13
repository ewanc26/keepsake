#ifndef KEEPSAKE_WORLD_LOCATION_HPP
#define KEEPSAKE_WORLD_LOCATION_HPP

#include <optional>
#include <string>
#include <vector>

namespace keepsake::world {

struct Exit {
    std::string direction;
    std::string targetId;
};

// Something in a room worth a closer look (`examine <name>`). Details can be
// gated on quest flags so the same object reads differently as the story
// moves on. The first alias-or-name that matches the player's words wins.
struct Detail {
    std::string name;
    std::vector<std::string> aliases;
    std::string text;
    // Empty means always visible; otherwise the detail only exists while
    // the flag is set / unset.
    std::string requireFlag;
    std::string forbidFlag;
};

// What a `search` turns up. Found once: `foundFlag` is recorded so the find
// never repeats, and it can hand over an item or set further flags (which
// is how a room opens a new exit through World::reconcile).
struct Hidden {
    std::string text;
    std::string foundFlag;
    std::string giveItemId;
    std::vector<std::string> setFlags;
    std::string requireFlag;
};

// A sentence of description shown only while the flags say so. Rendered
// after the base description and never written into it, so seeded
// flourishes and mark echoes (which append to the description) coexist
// with quest-state and time-spent changes.
struct RoomLine {
    std::string text;
    std::string requireFlag;
    std::string forbidFlag;
};

struct Location {
    std::string id;
    std::string name;
    std::string description;
    std::vector<Exit> exits;
    // Items currently present; `take` removes an entry.
    std::vector<std::string> itemIds;
    std::optional<std::string> npcId;
    // Cleared to nullopt once the enemy present here is defeated.
    std::optional<std::string> enemyId;
    // Display-only mentions of accounts the signed-in player follows —
    // opt-in (`keepsake npcs on`), populated once in main.cpp from a
    // public app.bsky.graph.getFollows lookup. Not interactive: no
    // dialogue tree, no `talk` target — see AGENTS.md for why this stays
    // flavor-only rather than full NPCs for now.
    std::vector<std::string> flavorNpcNames;
    std::vector<Detail> details;
    std::vector<Hidden> hidden;
    std::vector<RoomLine> lines;
};

} // namespace keepsake::world

#endif
