#include "dialogue/dialogue.hpp"

#include <algorithm>
#include <utility>

#include "entity/character.hpp"

namespace keepsake::dialogue {

const Node *Tree::find(const std::string &id) const {
    auto it = std::find_if(nodes.begin(), nodes.end(),
                           [&](const Node &n) { return n.id == id; });
    return it == nodes.end() ? nullptr : &(*it);
}

namespace {

// Shorthand for the newer, longer options: a topic gated on a flag, retired
// by another, and optionally recording that it was heard.
Option topic(const char *text, const char *next, const char *require = "",
             const char *forbid = "", std::vector<std::string> extra = {}) {
    return Option{text, next, "", "", require, forbid, std::move(extra)};
}

const std::vector<NpcDef> &npcRegistry() {
    static const std::vector<NpcDef> npcs = {
        {"watcher", "the Watcher",
         Tree{
             "start",
             {
                 {"start",
                  "An old man leans on a broken pike, watching the gate "
                  "rather than you, the way a man watches a door he has "
                  "no key for. \"Another one,\" he says. \"They all come "
                  "for the letter. Did you read yours, or just come "
                  "anyway?\"",
                  {
                      {"What happened here?", "lore", "", ""},
                      {"I'll help, if I can.", "accept",
                       "quest.keep_cleared.started", "health_potion"},
                      {"Just passing through.", "", "", ""},
                      {"Anything else you'd want looked at?", "tower", "",
                       ""},
                      topic("Ask about something else.", "hub"),
                  }},
                 {"lore",
                  "\"The keep held the Wardens once — the ones the letter "
                  "means by the old keepers. This—\" he lifts a cord around "
                  "his neck with nothing on it. \"My mother's locket hung "
                  "here. It remembers names, that make. Whatever came up "
                  "out of the undercroft that night didn't take silver — "
                  "it took the only thing down here that could give it "
                  "back what it lost. I've been sitting on this gate ever "
                  "since, being a name it can't have instead. Sooner or "
                  "later it comes back for one of ours.\"",
                  {
                      {"I'll get it back.", "accept",
                       "quest.keep_cleared.started", "health_potion"},
                      {"Farewell, for now.", "", "", ""},
                  }},
                 {"accept",
                  "He presses a small clay vial into your hand. \"Careful "
                  "going down. Whatever's there isn't an animal — it's a "
                  "somebody who lost theirs, and it has been practicing "
                  "being us for a long time. Don't tell it your mark.\"",
                  {
                      {"I'll be careful.", "", "", ""},
                  }},
                 // Side quest "the_bell" (see quest.cpp): the Watcher can
                 // point you at the watchtower crow before you ever climb
                 // it. Purely optional — none of the three main quests
                 // route through it, and it never blocks the abyss.
                 {"tower",
                  "\"Bells,\" he says, and rubs his beard. \"The keep's "
                  "voice, once — storms, suppers, the ones who didn't come "
                  "home. Silent now. Something with wings like a barn "
                  "door folded itself over the clapper, and it won't be "
                  "argued off. Made off with half the tower's brass while "
                  "it was at it, from the look of the nest.\"",
                  {
                      {"I'll see about the bell.", "",
                       "quest.the_bell.started", ""},
                      {"Leave it to the birds.", "", "", ""},
                  }},
                 // Hub for everything the Watcher can be asked once he has
                 // been spoken to: each topic is gated on what the player
                 // has done or found, and most retire themselves once heard
                 // (their `topic.*` flag) so the list keeps getting shorter.
                 {"hub",
                  "He waits, hands folded over the head of the pike, "
                  "with the patience of a man who has had a great deal "
                  "of practice.",
                  {
                      topic("Tell me about the keepers.", "keepers"),
                      topic("Is there anything else that needs looking at?",
                            "tower", "", "quest.the_bell.complete"),
                      topic("About the tally marks on the well.", "tally",
                            "watcher.tally", "topic.tally",
                            {"topic.tally"}),
                      topic("The Knight in the undercroft.", "knight",
                            "quest.keep_cleared.complete", "topic.knight",
                            {"topic.knight"}),
                      topic("The bell is ringing again.", "bell_done",
                            "quest.the_bell.complete", "topic.bell",
                            {"topic.bell"}),
                      topic("I taught the locket my mark.", "taught",
                            "locket.taught", "topic.taught",
                            {"topic.taught"}),
                      topic("I found a vestry behind the altar.", "ledger",
                            "found.vestry", "quest.the_struck_name.complete"),
                      topic("I set Edda Harrow's name back.", "edda_done",
                            "quest.the_struck_name.complete",
                            "topic.edda_done", {"topic.edda_done"}),
                      topic("That is all I wanted to ask.", ""),
                  }},
                 {"keepers",
                  "\"Seven doors,\" he says, \"and one keeper to each. "
                  "Every keeper knew only their own door's name. A name "
                  "that only one person holds is hard to steal. That was "
                  "the whole idea of the Wardens, and for a long time it "
                  "worked.\"",
                  {
                      topic("Seven? I have seen four.", "doors_other",
                            "", "found.chapel"),
                      topic("Ask about something else.", "hub"),
                  }},
                 {"doors_other",
                  "\"The others were never meant to be found by walking,\" "
                  "he says. \"The keepers wrote them down somewhere, in a "
                  "book. I never learned where. If I wanted to hide a "
                  "book in this keep, I would look to the chapel. It kept "
                  "its secrets closer than it ever kept its prayers.\"",
                  {
                      topic("Ask about something else.", "hub"),
                      topic("I'll go and look.", ""),
                  }},
                 {"tally",
                  "\"A mark for every night I knocked,\" he says. \"I "
                  "knock on the undercroft door at dusk, because the "
                  "Knight stopped answering and I could not make myself "
                  "stop asking. Four hundred and some. The last group is "
                  "short because I did not count the night you came.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"knight",
                  "\"Tobias Vane,\" he says. \"He took the post the year "
                  "I took the gate. Each of us was certain the other had "
                  "the easier door.\" He turns the cord at his neck "
                  "once. \"I am glad it was you who went down. I think "
                  "I would have stopped on the stair to say his name, and "
                  "he would have heard it.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"bell_done",
                  "\"I heard it from the gate.\" He closes his eyes for "
                  "a moment. \"I rang it every night of my first year "
                  "here. I stopped when I realised I was ringing for "
                  "the Knight, who could not come up.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"taught",
                  "His hand goes to the empty cord. \"Then it knows you. "
                  "That is the best protection the old make ever gave, "
                  "and I am sorry it was a thing you needed.\" He looks "
                  "at you for a while. \"Do not teach it anyone else's "
                  "name. Not even to keep them safe. A name given away "
                  "does not come back whole.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"ledger",
                  "He is silent for so long that the wind fills it. "
                  "\"Edda Harrow,\" he says. \"My grandmother's sister. "
                  "She kept the sixth door. She struck her own name from "
                  "the ledger the night before the Knight changed, so "
                  "that whatever came would find nothing to ask for. They "
                  "say she cut her tablet in two and gave the halves "
                  "to the dead, and told them never to meet.\"",
                  {
                      topic("I will bring them together.", "hub", "", "",
                            {"watcher.edda_blessing"}),
                      topic("Should it be left alone?", "edda_leave"),
                  }},
                 {"edda_leave",
                  "\"Ask who is served by a name nobody can say,\" he "
                  "says. \"I think the thing below. I do not think it "
                  "was ever her.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"edda_done",
                  "He takes the rubbing from you in both hands and does "
                  "not speak for a long time. When he gives it back, "
                  "there is a damp thumbprint on one corner. \"She would "
                  "have hated the fuss,\" he says. \"Keep it. It "
                  "remembers her better than I do.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 // Openings that depend on how far the player has come.
                 {"cleared",
                  "He looks up as you come in, and does not ask. He "
                  "has been counting your steps on the chapel stair, "
                  "you suspect. \"The Knight,\" he says. \"I heard it go "
                  "quiet.\"",
                  {
                      topic("He is at rest.", "knight", "",
                            "topic.knight", {"topic.knight"}),
                      topic("Ask about something else.", "hub"),
                      topic("Farewell, for now.", ""),
                  }},
                 {"keepsake_back",
                  "He sees the locket before he sees you. \"Do not hold "
                  "it out,\" he says. \"I would only want it.\" His hand "
                  "closes round the empty cord.",
                  {
                      topic("What should I do with it?", "locket_advice"),
                      topic("Ask about something else.", "hub"),
                      topic("Farewell, for now.", ""),
                  }},
                 {"locket_advice",
                  "\"Teach it your mark,\" he says. \"Hold it up to the "
                  "light and say what is cut over the gate. The letter "
                  "told you the same, I expect. It will make the thing "
                  "below think twice.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"after_talked",
                  "He is at the gate with, for once, his back to it. "
                  "\"You came up,\" he says. \"I thought it would take "
                  "longer, if it let you go at all.\"",
                  {
                      topic("It let me stand in its place.", "after_talked_more"),
                      topic("Ask about something else.", "hub"),
                      topic("Farewell.", ""),
                  }},
                 {"after_talked_more",
                  "\"Then there is a door down there that opens from one "
                  "side at a time, and you have decided which side you "
                  "are on.\" He looks at the ring on your hand. \"That "
                  "was my father's. He wore it on this gate for thirty "
                  "years. I thought it lost. I did not think it would "
                  "come back from there.\" He nods slowly. \"It has done "
                  "its watching. Keep it.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"after_fought",
                  "He has not moved from his stool, but he has turned it "
                  "to face the chapel. \"I heard it,\" he says. \"The "
                  "whole keep did. You look as though you carried "
                  "something up the stair.\"",
                  {
                      topic("It is finished.", "after_fought_more"),
                      topic("Ask about something else.", "hub"),
                      topic("Farewell.", ""),
                  }},
                 {"after_fought_more",
                  "\"I would have talked,\" he says, and then, because "
                  "he is honest, \"I would not have, if I had stood where "
                  "you stood. No one could ask that of you.\" He looks at "
                  "the chapel door. \"It will be quiet down there for a "
                  "long time. I am not certain that is good. Quiet is how "
                  "it began.\"",
                  {
                      topic("Ask about something else.", "hub"),
                  }},
                 {"after_neutral",
                  "He nods once, the way a man nods at weather that has "
                  "passed. \"Whatever you did, it is quiet,\" he says. "
                  "\"That will do for me.\"",
                  {
                      topic("Ask about something else.", "hub"),
                      topic("Farewell.", ""),
                  }},
             },
             {
                 {"ending.talked", "", "after_talked"},
                 {"ending.fought", "", "after_fought"},
                 {"quest.the_nameless.complete", "", "after_neutral"},
                 {"quest.the_keepsake.complete", "", "keepsake_back"},
                 {"quest.keep_cleared.complete", "", "cleared"},
             },
         },
         "An old man in a patched coat, leaning on a pike that has lost "
         "its head. A cord hangs round his neck with nothing on it."},
        // Reachable from `abyss` for as long as quest.the_nameless.complete
        // is unset — see World::reconcile(). Two of the three branches
        // resolve the quest without a fight: "relieve" ends it peacefully
        // (sets quest.the_nameless.complete directly and hands over the
        // ring as a farewell gift, not loot); "goad" hands the encounter
        // back to `attack`, unchanged from before this tree existed.
        // "Ask nothing" just leaves — the player can `talk` again later.
        {"nameless_thing", "the Nameless Thing",
         Tree{
             "start",
             {
                 {"start",
                  "It doesn't attack. It just watches you, the way "
                  "something watches whoever finally opens a door it's "
                  "been holding shut. \"You came all this way,\" it says, "
                  "\"and you still haven't asked why.\"",
                  {
                      {"Why are you here?", "explain", "", ""},
                      {"I didn't come to talk.", "", "", ""},
                      // Gated on the locket having been taught (see
                      // ui::terminal's `use silver locket`): the thing
                      // recognizes a name that is not free for the
                      // taking before it says a word.
                      {"Hold up the locket.", "locket_name", "", "",
                       "locket.taught"},
                      topic("Why did you take the locket?", "why_locket",
                            "quest.the_keepsake.complete"),
                  }},
                 {"explain",
                  "\"Something older than the keep wanted out, once. I'm "
                  "what's left standing between it and everyone who's "
                  "walked in after — the Warden, the Knight, all the ones "
                  "you've already put down were just the outer doors. "
                  "I'm the last one, and I have been for longer than "
                  "you'd believe.\"",
                  {
                      {"Let me stand in your place.", "relieve",
                       "quest.the_nameless.complete", "ring_of_the_watcher",
                       "", "", {"ending.talked", "ending.recorded"}},
                      {"That's not my problem.", "goad", "", ""},
                      {"I need to think about that.", "", "", ""},
                  }},
                 {"relieve",
                  "Something in it that might be relief loosens its "
                  "shoulders. It sets a plain iron ring into your palm — "
                  "\"Not a reward. A door only opens from one side at a "
                  "time.\" — and steps back, out past where the light "
                  "reaches, and doesn't move again.",
                  {
                      {"...", "", "", ""},
                  }},
                 // Only offered when the locket has been taught (see the
                 // gated option on "start"): the open letter's protection,
                 // witnessed by the thing that triggered it.
                 {"locket_name",
                  "It goes still in a way the room goes still. Whatever "
                  "practice was in its reaching stops mid-motion, because "
                  "it can read the hollow as well as anyone: what is kept "
                  "there is a name that has already been given, to a "
                  "keeper, on purpose. It has spent longer than you can "
                  "imagine learning to take. It has never once been "
                  "taught. \"That,\" it says at last, and its shoulders "
                  "settle, \"is the one thing down here I cannot wear.\"",
                  {
                      {"Let me stand in your place.", "relieve",
                       "quest.the_nameless.complete", "ring_of_the_watcher",
                       "", "", {"ending.talked", "ending.recorded"}},
                      {"Keep holding it, and say nothing.", "", "", ""},
                  }},
                 {"why_locket",
                  "It does not ask for the locket back. \"I could not read "
                  "it,\" it says. \"A name goes in, and no name comes out "
                  "that I can use. I thought it was broken. It was the "
                  "first thing I had ever met that would not be worn.\"",
                  {
                      topic("Why are you here?", "explain"),
                      topic("I have heard enough.", ""),
                  }},
                 {"start_named",
                  "It has turned its face toward the stair, the way a "
                  "person turns toward a sound they have heard before. "
                  "\"Someone set a name back,\" it says. \"Somewhere "
                  "above. The whole keep rang with it, very small, like "
                  "a dropped coin. Was that you?\"",
                  {
                      topic("Yes. Edda Harrow.", "edda_reaction"),
                      topic("Why are you here?", "explain"),
                      topic("Hold up the locket.", "locket_name",
                            "locket.taught"),
                      topic("I didn't come to talk.", ""),
                  }},
                 {"edda_reaction",
                  "\"Harrow,\" it says, and tries the word. It cannot "
                  "keep it. The name runs off it like water off oiled "
                  "wool. \"She was clever. She took her name out of the "
                  "world so I would have nothing to take, and you put it "
                  "back. Do you know what you have done?\"",
                  {
                      topic("Given her back to the people who loved her.",
                            "explain"),
                      topic("Nothing you can use.", "explain"),
                  }},
                 {"goad",
                  "\"Then we're done talking,\" it says, and doesn't wait "
                  "for you to agree.",
                  {
                      {"Fine.", "", "", ""},
                  }},
             },
             {
                 {"quest.the_struck_name.complete", "", "start_named"},
             },
         },
         "It stands at the edge of what the light reaches and waits."},
    };
    return npcs;
}

} // namespace

const Node *openingNode(const NpcDef &npc, const quest::Progress &progress) {
    for (const StartVariant &variant : npc.tree.variants) {
        const bool required = variant.requireFlag.empty() ||
                              quest::hasFlag(progress, variant.requireFlag);
        const bool forbidden = !variant.forbidFlag.empty() &&
                               quest::hasFlag(progress, variant.forbidFlag);
        if (required && !forbidden) {
            if (const Node *node = npc.tree.find(variant.nodeId)) return node;
        }
    }
    return npc.tree.find(npc.tree.startNodeId);
}

const NpcDef *findNpcDef(const std::string &id) {
    const auto &npcs = npcRegistry();
    auto it = std::find_if(npcs.begin(), npcs.end(),
                           [&](const NpcDef &n) { return n.id == id; });
    return it == npcs.end() ? nullptr : &(*it);
}

namespace {

void applyOption(const Option &opt, entity::Character &player,
                 quest::Progress &progress, std::ostream &out,
                 const std::string &npcName) {
    for (const std::string &flag : opt.extraFlags)
        quest::setFlag(progress, flag);
    bool flagAlreadySet = false;
    if (!opt.setFlag.empty()) {
        flagAlreadySet = quest::hasFlag(progress, opt.setFlag);
        quest::setFlag(progress, opt.setFlag);
    }
    // Item grants tied to a flag are one-time: only hand it over the first
    // time that flag gets set, so re-visiting the same dialogue branch
    // doesn't farm items.
    bool shouldGiveItem =
        !opt.giveItemId.empty() && (opt.setFlag.empty() || !flagAlreadySet);
    if (shouldGiveItem) {
        player.addItem(opt.giveItemId);
        if (const auto *def = entity::findItemDef(opt.giveItemId)) {
            out << "(" << npcName << " gives you a " << def->name << ".)\n";
        }
    }
}

} // namespace

void run(const NpcDef &npc, entity::Character &player,
         quest::Progress &progress, std::istream &in, std::ostream &out) {
    const Node *node = openingNode(npc, progress);
    while (node != nullptr) {
        out << "\n" << node->text << "\n";
        // Options a flag gates out of this conversation are simply not
        // listed — the numbering the player sees is always dense.
        std::vector<const Option *> offered;
        for (const Option &option : node->options) {
            if ((option.requireFlag.empty() ||
                 quest::hasFlag(progress, option.requireFlag)) &&
                (option.forbidFlag.empty() ||
                 !quest::hasFlag(progress, option.forbidFlag))) {
                offered.push_back(&option);
            }
        }
        for (size_t i = 0; i < offered.size(); ++i) {
            out << "  " << (i + 1) << ") " << offered[i]->text << "\n";
        }

        int choice = -1;
        for (;;) {
            out << "> ";
            std::string line;
            if (!std::getline(in, line)) return;
            try {
                choice = std::stoi(line);
            } catch (...) {
                choice = -1;
            }
            if (choice >= 1 && static_cast<size_t>(choice) <= offered.size()) {
                break;
            }
            out << "That's not one of your options.\n";
        }

        const Option &chosen = *offered[static_cast<size_t>(choice) - 1];
        applyOption(chosen, player, progress, out, npc.name);
        if (chosen.nextNodeId.empty()) {
            node = nullptr;
        } else {
            node = npc.tree.find(chosen.nextNodeId);
        }
    }
}

} // namespace keepsake::dialogue
