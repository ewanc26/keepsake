#ifndef KEEPSAKE_DIALOGUE_DIALOGUE_HPP
#define KEEPSAKE_DIALOGUE_DIALOGUE_HPP

#include <istream>
#include <ostream>
#include <string>
#include <vector>

#include "entity/character.hpp"
#include "quest/quest.hpp"

namespace keepsake::dialogue {

struct Option {
    std::string text;
    // Empty means this option ends the dialogue.
    std::string nextNodeId{};
    // Empty means no flag is set.
    std::string setFlag{};
    // Empty means no item is given.
    std::string giveItemId{};
    // Empty means the option is always offered (the common case); otherwise
    // the option only appears while this quest flag is set. The one flag a
    // player can set outside a dialogue is the locket's — see
    // ui::terminal's `use silver locket` — which is what lets the abyss
    // acknowledge what the locket holds.
    std::string requireFlag{};
    // Empty means no restriction; otherwise the option is retired once
    // this flag is set (a topic already heard, a question answered by
    // later events).
    std::string forbidFlag{};
    // Further flags set when the option is chosen, beyond `setFlag`.
    // `setFlag` alone drives the one-time item grant, so flags that only
    // record that a topic was heard or how something ended live here.
    std::vector<std::string> extraFlags{};
};

struct Node {
    std::string id;
    std::string text;
    std::vector<Option> options;
};

// Where a conversation opens when the player's progress says it should open
// somewhere other than the default. The first variant whose flags hold wins.
struct StartVariant {
    std::string requireFlag{};
    std::string forbidFlag{};
    std::string nodeId{};
};

struct Tree {
    std::string startNodeId;
    std::vector<Node> nodes;
    std::vector<StartVariant> variants;

    const Node *find(const std::string &id) const;
};

struct NpcDef {
    std::string id;
    std::string name;
    Tree tree;
    // Shown by `examine <npc>`.
    std::string description;
};

const NpcDef *findNpcDef(const std::string &id);

// The node a conversation with `npc` opens at, given `progress`.
const Node *openingNode(const NpcDef &npc, const quest::Progress &progress);

// Drives an interactive conversation: prints node text and numbered
// options (skipping any whose requireFlag is not met) to `out`, reads a
// choice from `in`, applies setFlag/giveItemId, and follows nextNodeId
// until an option with no nextNodeId is chosen.
void run(const NpcDef &npc, entity::Character &player,
         quest::Progress &progress, std::istream &in, std::ostream &out);

} // namespace keepsake::dialogue

#endif
