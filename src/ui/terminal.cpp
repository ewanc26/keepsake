#include "ui/terminal.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

#include "combat/combat.hpp"
#include "dialogue/dialogue.hpp"
#include "save/save.hpp"

namespace keepsake::ui {

namespace {

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string trim(const std::string &s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// A command is its first whitespace-delimited word; the rest of the line,
// re-joined and lowercased, is the argument multi-word item/NPC names
// match against.
struct Command {
    std::string verb;
    std::string arg;
};

Command parseCommand(const std::string &line) {
    std::istringstream stream(line);
    std::string verb;
    stream >> verb;
    std::string rest;
    std::getline(stream, rest);
    return Command{toLower(verb), trim(toLower(rest))};
}

const entity::ItemDef *matchItemAmong(const std::string &query,
                                      const std::vector<std::string> &ids) {
    for (const auto &id : ids) {
        const auto *def = entity::findItemDef(id);
        if (def == nullptr) continue;
        if (query == id || query == def->name) return def;
    }
    return nullptr;
}

void printHelp(std::ostream &out) {
    out << "Commands: look, examine <thing>, search, go <direction>, "
           "take <item>, use <item>, combine <item> with <item>, "
           "talk <npc>, attack, inventory, stats, quests, save, quit\n";
}

bool conditionHolds(const quest::Progress &progress,
                    const std::string &requireFlag,
                    const std::string &forbidFlag) {
    return (requireFlag.empty() || quest::hasFlag(progress, requireFlag)) &&
           (forbidFlag.empty() || !quest::hasFlag(progress, forbidFlag));
}

// Time spent in a room is three one-way flags: the first entry, the
// second, and the third. They are saved like any quest flag, so a room
// that has become familiar stays familiar across sessions.
void recordVisit(quest::Progress &progress, const std::string &roomId) {
    const std::string seen = "seen." + roomId;
    const std::string again = "again." + roomId;
    if (!quest::hasFlag(progress, seen)) {
        quest::setFlag(progress, seen);
    } else if (!quest::hasFlag(progress, again)) {
        quest::setFlag(progress, again);
    } else {
        quest::setFlag(progress, "known." + roomId);
    }
}

std::string stripArticle(const std::string &text) {
    for (const char *article : {"the ", "a ", "an "}) {
        const std::string prefix = article;
        if (text.rfind(prefix, 0) == 0) return text.substr(prefix.size());
    }
    return text;
}

const world::Detail *findDetail(const world::Location &loc,
                                const quest::Progress &progress,
                                const std::string &query) {
    const std::string wanted = stripArticle(query);
    for (const auto &detail : loc.details) {
        if (!conditionHolds(progress, detail.requireFlag, detail.forbidFlag))
            continue;
        if (wanted == detail.name ||
            std::find(detail.aliases.begin(), detail.aliases.end(), wanted) !=
                detail.aliases.end()) {
            return &detail;
        }
    }
    return nullptr;
}

void printLocation(const world::Location &loc,
                   const quest::Progress &progress, std::ostream &out) {
    out << "\n" << loc.name << "\n" << loc.description;
    for (const auto &line : loc.lines) {
        if (conditionHolds(progress, line.requireFlag, line.forbidFlag))
            out << " " << line.text;
    }
    out << "\n";

    if (!loc.itemIds.empty()) {
        out << "You see: ";
        for (size_t i = 0; i < loc.itemIds.size(); ++i) {
            const auto *def = entity::findItemDef(loc.itemIds[i]);
            out << (def != nullptr ? def->name : loc.itemIds[i]);
            if (i + 1 < loc.itemIds.size()) out << ", ";
        }
        out << ".\n";
    }
    if (loc.npcId) {
        if (const auto *npc = dialogue::findNpcDef(*loc.npcId)) {
            out << npc->name << " is here.\n";
        }
    }
    if (loc.enemyId) {
        if (const auto *enemy = combat::findEnemyDef(*loc.enemyId)) {
            out << enemy->name << " blocks the way.\n";
        }
    }
    if (!loc.flavorNpcNames.empty()) {
        out << "You notice familiar faces here: ";
        for (size_t i = 0; i < loc.flavorNpcNames.size(); ++i) {
            out << loc.flavorNpcNames[i];
            if (i + 1 < loc.flavorNpcNames.size()) out << ", ";
        }
        out << ".\n";
    }
    if (!loc.exits.empty()) {
        out << "Exits: ";
        for (size_t i = 0; i < loc.exits.size(); ++i) {
            out << loc.exits[i].direction;
            if (i + 1 < loc.exits.size()) out << ", ";
        }
        out << ".\n";
    }
}

bool doSave(entity::Character &player, quest::Progress &progress,
            sync::RecordStore &store) {
    return store.save(save::SaveData{player, progress});
}

// Every quest broadcasts under its id/name on the not-complete -> complete
// transition, regardless of whether that transition happened through
// combat (combat::run + quest::onEnemyDefeated) or a dialogue branch that
// sets a quest's completeFlag directly (see "nameless_thing" in
// dialogue.cpp) — so both `attack` and `talk` snapshot flags before acting
// and hand the snapshot here afterward. `locationId` and `cause` describe
// what actually happened, for the event line.
using QuestFlagSnapshot = std::vector<std::pair<std::string, bool>>;

QuestFlagSnapshot snapshotQuestFlags(const quest::Progress &progress) {
    QuestFlagSnapshot snapshot;
    for (const auto &q : quest::allQuests()) {
        snapshot.emplace_back(q.id, quest::hasFlag(progress, q.completeFlag));
    }
    return snapshot;
}

// Returns whether any quest completed in this step, so a caller can send
// a lesser event only when there was no quest milestone to announce.
bool broadcastNewlyCompleted(const QuestFlagSnapshot &before,
                             const quest::Progress &progress,
                             sync::RecordStore &store,
                             const std::string &locationId,
                             const std::string &cause) {
    bool any = false;
    for (const auto &q : quest::allQuests()) {
        bool wasComplete = false;
        for (const auto &entry : before) {
            if (entry.first == q.id) wasComplete = entry.second;
        }
        // Broadcasts nothing when signed out — RecordStore's default
        // implementation of these is a no-op.
        if (!wasComplete && quest::hasFlag(progress, q.completeFlag)) {
            if (q.secret) {
                // A secret quest's id, name, room and cause would each
                // give it away on the firehose, so its completion goes
                // out as a bare note with no achievement and no place.
                store.recordEvent("questCompleted", "",
                                  "Something long undone was put right.");
            } else {
                store.recordAchievement(q.id, q.name);
                store.recordEvent("questCompleted", locationId, cause);
            }
            any = true;
        }
    }
    return any;
}

} // namespace

void run(world::World &world, entity::Character &player,
         quest::Progress &progress, sync::RecordStore &store, std::istream &in,
         std::ostream &out, RemoteEventPoll pollRemoteEvents) {
    world::Location *current = world.find(progress.location);
    if (current == nullptr) {
        // A corrupt or hand-edited save pointed at a location that no
        // longer exists; recover to the start rather than crash.
        progress.location = "gatehouse";
        current = world.find(progress.location);
    }

    out << "== Keepsake ==\n"
           "You came because of the letter. Everyone does.\n";
    printLocation(*current, progress, out);

    std::string line;
    while (true) {
        if (pollRemoteEvents) {
            for (const auto &eventLine : pollRemoteEvents()) {
                out << "\n(Elsewhere) " << eventLine << "\n";
            }
        }
        out << "\n> ";
        if (!std::getline(in, line)) {
            out << "\n";
            doSave(player, progress, store);
            break;
        }

        Command cmd = parseCommand(line);
        if (cmd.verb.empty()) continue;

        if (cmd.verb == "help") {
            printHelp(out);
        } else if (cmd.verb == "look" || cmd.verb == "l") {
            printLocation(*current, progress, out);
        } else if (cmd.verb == "go") {
            if (cmd.arg.empty()) {
                out << "Go where?\n";
                continue;
            }
            const world::Exit *match = nullptr;
            for (const auto &exit : current->exits) {
                if (toLower(exit.direction) == cmd.arg) {
                    match = &exit;
                    break;
                }
            }
            if (match == nullptr) {
                out << "You can't go that way.\n";
                continue;
            }
            world::Location *next = world.find(match->targetId);
            if (next == nullptr) {
                out << "That way is blocked.\n";
                continue;
            }
            progress.location = next->id;
            recordVisit(progress, next->id);
            current = next;
            printLocation(*current, progress, out);
        } else if (cmd.verb == "examine" || cmd.verb == "x" ||
                   cmd.verb == "inspect") {
            if (cmd.arg.empty()) {
                out << "Examine what?\n";
                continue;
            }
            const std::string wanted = stripArticle(cmd.arg);
            if (const auto *detail = findDetail(*current, progress, wanted)) {
                out << detail->text << "\n";
                continue;
            }
            std::vector<std::string> owned;
            for (const auto &stack : player.inventory)
                owned.push_back(stack.itemId);
            const auto *item = matchItemAmong(wanted, owned);
            if (item == nullptr) item = matchItemAmong(wanted, current->itemIds);
            if (item != nullptr) {
                out << item->description << "\n";
                const std::string personal =
                    entity::keepsakeLine(*item, player.worldSeed);
                if (!personal.empty()) out << personal << "\n";
                continue;
            }
            if (current->npcId) {
                const auto *npc = dialogue::findNpcDef(*current->npcId);
                if (npc != nullptr &&
                    (wanted == npc->id || wanted == stripArticle(toLower(npc->name)))) {
                    out << npc->description << "\n";
                    continue;
                }
            }
            if (current->enemyId) {
                const auto *enemy = combat::findEnemyDef(*current->enemyId);
                if (enemy != nullptr &&
                    (wanted == enemy->id ||
                     wanted == stripArticle(toLower(enemy->name)))) {
                    out << enemy->description << "\n";
                    continue;
                }
            }
            out << "You see nothing like that to examine.\n";
        } else if (cmd.verb == "search") {
            const world::Hidden *find = nullptr;
            for (const auto &hidden : current->hidden) {
                if (hidden.requireFlag.empty() ||
                    quest::hasFlag(progress, hidden.requireFlag)) {
                    find = &hidden;
                    break;
                }
            }
            if (find == nullptr) {
                out << "You search the room and turn up nothing but dust.\n";
            } else if (quest::hasFlag(progress, find->foundFlag)) {
                out << "You go over the room again and find nothing more.\n";
            } else {
                QuestFlagSnapshot before = snapshotQuestFlags(progress);
                quest::setFlag(progress, find->foundFlag);
                for (const auto &flag : find->setFlags)
                    quest::setFlag(progress, flag);
                out << find->text << "\n";
                if (!find->giveItemId.empty()) {
                    player.addItem(find->giveItemId);
                    if (const auto *def = entity::findItemDef(find->giveItemId))
                        out << "(You take the " << def->name << ".)\n";
                }
                // A find can open a way (the chapel panel) or begin a
                // quest (the vestry shard).
                world.reconcile(progress);
                broadcastNewlyCompleted(before, progress, store, current->id,
                                        "Something was found here.");
                // Finds that open a way or start a quest are the secret
                // side quest's own, and announcing their rooms would give
                // it away, so only plain finds are broadcast.
                if (find->setFlags.empty()) {
                    store.recordEvent("secretFound", current->id,
                                      "Something was found here.");
                }
            }
        } else if (cmd.verb == "combine") {
            const size_t with = cmd.arg.find(" with ");
            if (cmd.arg.empty() || with == std::string::npos) {
                out << "Combine what with what? (combine <item> with "
                       "<item>)\n";
                continue;
            }
            std::vector<std::string> owned;
            for (const auto &stack : player.inventory)
                owned.push_back(stack.itemId);
            const auto *first =
                matchItemAmong(stripArticle(trim(cmd.arg.substr(0, with))), owned);
            const auto *second = matchItemAmong(
                stripArticle(trim(cmd.arg.substr(with + 6))), owned);
            if (first == nullptr || second == nullptr) {
                out << "You don't have both of those.\n";
                continue;
            }
            const auto *recipe =
                first->id == second->id ? nullptr
                                        : entity::findRecipe(first->id, second->id);
            if (recipe == nullptr) {
                out << "They don't fit together.\n";
                continue;
            }
            player.removeItem(recipe->firstId, 1);
            player.removeItem(recipe->secondId, 1);
            player.addItem(recipe->resultId);
            out << recipe->message << "\n";
            if (const auto *made = entity::findItemDef(recipe->resultId))
                out << "You now have a " << made->name << ".\n";
        } else if (cmd.verb == "take") {
            if (cmd.arg.empty()) {
                out << "Take what?\n";
                continue;
            }
            const auto *def = matchItemAmong(cmd.arg, current->itemIds);
            if (def == nullptr) {
                out << "There's nothing like that here.\n";
                continue;
            }
            player.addItem(def->id);
            current->itemIds.erase(std::remove(current->itemIds.begin(),
                                               current->itemIds.end(), def->id),
                                   current->itemIds.end());
            // Persisted so World::reconcile() knows not to respawn this on
            // the next load — see world.cpp.
            quest::setFlag(progress,
                           "item.taken." + current->id + "." + def->id);
            out << "You take the " << def->name << ".\n";
        } else if (cmd.verb == "use") {
            if (cmd.arg.empty()) {
                out << "Use what?\n";
                continue;
            }
            std::vector<std::string> owned;
            for (const auto &stack : player.inventory)
                owned.push_back(stack.itemId);
            const auto *def = matchItemAmong(cmd.arg, owned);
            if (def == nullptr) {
                out << "You don't have that.\n";
                continue;
            }
            if (def->consumable) {
                player.hp = std::min(player.maxHp, player.hp + def->healAmount);
                player.removeItem(def->id, 1);
                out << "You drink the " << def->name << ". (" << player.hp
                    << "/" << player.maxHp << " HP)\n";
            } else if (def->attackBonus > 0 || def->defenseBonus > 0) {
                // A permanent upgrade — one or both stats, applied together
                // so an item like a ring can grant both at once.
                player.attack += def->attackBonus;
                player.defense += def->defenseBonus;
                player.removeItem(def->id, 1);
                out << "The " << def->name << " settles into place.";
                if (def->attackBonus > 0) out << " Attack +" << def->attackBonus << ".";
                if (def->defenseBonus > 0) out << " Defense +" << def->defenseBonus << ".";
                out << "\n";
            } else if (def->readable) {
                // Lore notes are re-readable any number of times — not
                // consumed, not applied, just read.
                out << "You read the " << def->name << ":\n"
                    << def->description << "\n";
            } else if (def->keepsake) {
                out << def->description << "\n"
                    << entity::keepsakeLine(*def, player.worldSeed) << "\n";
            } else if (def->id == "wardens_slate") {
                if (current->id == "names_wall" &&
                    quest::hasFlag(progress, "quest.the_struck_name.started")) {
                    QuestFlagSnapshot before = snapshotQuestFlags(progress);
                    quest::setFlag(progress, "quest.the_struck_name.complete");
                    player.removeItem(def->id, 1);
                    player.addItem("name_rubbing");
                    out << "You fit the slate into the groove under the "
                           "blank plaque. It takes the weight of a settling "
                           "breath, and the name above it, EDDA HARROW, is "
                           "the same grey as all the rest. The stone round "
                           "it is warm.\nOn a scrap of paper you find in "
                           "your pocket, you take a rubbing of the name. "
                           "(You now have a name rubbing.)\n";
                    world.reconcile(progress);
                    // Secret: broadcastNewlyCompleted drops the room and
                    // this cause, so neither reaches the firehose.
                    broadcastNewlyCompleted(before, progress, store,
                                            current->id, "");
                } else {
                    out << "The slate is heavy and exact. It wants a "
                           "groove of its own size, and there is none "
                           "here.\n";
                }
            } else if (def->id == "silver_locket") {
                // The open letter's protection (see note.open_letter):
                // the locket must be taught a name, and the name that is
                // yours to teach is your own mark — the worldSeed it
                // already wanders under. One-way: a name, once learned,
                // is not unlearned.
                if (quest::hasFlag(progress, "locket.taught")) {
                    out << "The locket already knows you. Tilted to the "
                           "light, the shape in its hollow is your mark, "
                           "cut small, and permanent — the one it will "
                           "remember.\n";
                } else if (player.worldSeed.empty()) {
                    out << "You open the locket's hollow and hold it "
                           "up — but no mark comes to your lips, "
                           "yours or anyone's. It waits.\n";
                } else {
                    quest::setFlag(progress, "locket.taught");
                    out << "You open the locket's hollow, tilt it to "
                           "the light, and speak your own mark into "
                           "it, the one cut over the gate:\n  "
                        << player.worldSeed
                        << "\nSomething inside settles, the way a "
                           "door does when it finally has a name to "
                           "keep out. Whatever owed a name in this "
                           "keep, it now owes you yours.\n";
                }
            } else {
                out << "Nothing happens, but it feels important to keep.\n";
            }
        } else if (cmd.verb == "talk") {
            if (cmd.arg.empty()) {
                out << "Talk to whom?\n";
                continue;
            }
            if (!current->npcId || cmd.arg != *current->npcId) {
                out << "There's no one like that here.\n";
                continue;
            }
            const auto *npc = dialogue::findNpcDef(*current->npcId);
            if (npc != nullptr) {
                QuestFlagSnapshot before = snapshotQuestFlags(progress);
                dialogue::run(*npc, player, progress, in, out);
                // A dialogue branch may have resolved a quest on its own
                // (see "nameless_thing"'s peaceful branch) — reconcile so
                // any world change that unlocks (or, here, an enemy/NPC
                // that should now stand down) takes effect immediately,
                // same as the post-combat path below.
                world.reconcile(progress);
                broadcastNewlyCompleted(before, progress, store, current->id,
                                        npc->name + " let you pass.");
            }
        } else if (cmd.verb == "attack") {
            if (!current->enemyId) {
                out << "There's nothing to fight here.\n";
                continue;
            }
            const auto *enemy = combat::findEnemyDef(*current->enemyId);
            if (enemy == nullptr) {
                out << "There's nothing to fight here.\n";
                continue;
            }
            combat::Result result = combat::run(player, *enemy, out);
            if (result == combat::Result::Victory) {
                QuestFlagSnapshot before = snapshotQuestFlags(progress);
                quest::onEnemyDefeated(progress, enemy->id);
                current->enemyId.reset();
                // Re-run so a quest completing this kill (e.g. the crypt
                // stair opening once keep_cleared completes) takes effect
                // immediately rather than only on the next load —
                // world::World::reconcile() is safe to call repeatedly.
                world.reconcile(progress);
                // A kill that completes no quest is still ambient news for
                // anyone watching the firehose.
                if (!broadcastNewlyCompleted(before, progress, store,
                                             current->id,
                                             enemy->name + " has fallen.")) {
                    store.recordEvent("enemyDefeated", current->id,
                                      enemy->name + " has fallen.");
                }
            } else {
                out << "\nYour last save is untouched — reload to try "
                       "again.\n";
                return;
            }
        } else if (cmd.verb == "inventory" || cmd.verb == "i") {
            if (player.inventory.empty()) {
                out << "You aren't carrying anything.\n";
            } else {
                for (const auto &stack : player.inventory) {
                    const auto *def = entity::findItemDef(stack.itemId);
                    out << "  " << (def != nullptr ? def->name : stack.itemId)
                        << " x" << stack.count << "\n";
                }
            }
        } else if (cmd.verb == "stats") {
            out << player.className << ", level " << player.level << "\n"
                << "HP " << player.hp << "/" << player.maxHp << "  "
                << "Attack " << player.attack << "  "
                << "Defense " << player.defense << "  "
                << "XP " << player.xp << "/" << (player.level * 20) << "\n";
        } else if (cmd.verb == "quests") {
            for (const auto &q : quest::allQuests()) {
                if (q.secret && quest::questState(progress, q) == "not started")
                    continue;
                out << q.name << " — " << quest::questState(progress, q)
                    << "\n  " << q.description << "\n";
            }
        } else if (cmd.verb == "save") {
            out << (doSave(player, progress, store) ? "Saved.\n"
                                                    : "Save failed.\n");
        } else if (cmd.verb == "quit") {
            bool ok = doSave(player, progress, store);
            out << (ok ? "Saved. Farewell.\n"
                       : "Save failed, exiting anyway.\n");
            return;
        } else {
            out << "I don't understand that. Type 'help' for a list of "
                   "commands.\n";
        }
    }
}

} // namespace keepsake::ui
