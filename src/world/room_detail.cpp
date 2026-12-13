#include "world/room_detail.hpp"

namespace keepsake::world {

namespace {

// Flag names used below, by meaning:
//   seen.<room>      set on the first entry, again.<room> on the second,
//   known.<room>     on the third. They stand in for time spent.
//   found.<room>     the room's `search` find has been taken.
//   ending.talked / ending.fought / ending.recorded
//                    how the Nameless Thing was resolved.

Location &at(std::unordered_map<std::string, Location> &rooms,
             const char *id) {
    return rooms.at(id);
}

} // namespace

void populateRoomDetail(std::unordered_map<std::string, Location> &rooms) {
    {
        Location &r = at(rooms, "gatehouse");
        r.details = {
            {"gate", {"hinge", "door", "oak"},
             "The oak is thick and was well made. The bolt on the inside "
             "is unbroken and the hinge was not forced. Whoever came "
             "through was let in.",
             "", ""},
            {"mark", {"lintel", "characters", "line", "carving"},
             "The characters over the gate are cut small and deep, in a "
             "hand that was in no hurry. Thumbs have polished the "
             "grooves, as though people came by to check it was still "
             "there.",
             "", ""},
            {"stone", {"paving", "flagstone"},
             "A flat stone the size of a loaf, worn smooth on top. It was "
             "set here to hold a letter down and for nothing else.",
             "", "found.gatehouse"},
            {"stone", {"paving", "flagstone"},
             "The stone is back where it was, with a hollow underneath "
             "that nobody would find by chance.",
             "found.gatehouse", ""},
        };
        r.hidden = {
            {"You lift the stone the letter sat under. The flagstone "
             "beneath has been hollowed out, and a folded rota lies in "
             "the dry dust.",
             "found.gatehouse", "note.keepers_rota", {}, ""},
        };
        r.lines = {
            {"Someone has swept the threshold since you last came "
             "through.",
             "quest.keep_cleared.complete", ""},
            {"You know by now which flagstone rocks underfoot and how the "
             "wind finds the one good hinge.",
             "known.gatehouse", ""},
        };
    }
    {
        Location &r = at(rooms, "courtyard");
        r.details = {
            {"well", {"rope", "bucket"},
             "The well is deep enough that a dropped pebble takes a count "
             "of seven to answer. The rope is taut and the bucket is "
             "gone.",
             "", ""},
            {"tally", {"rim", "marks", "scratches"},
             "Tally marks run round the well's rim, hundreds of them, "
             "grouped in fives. The last group is one short.",
             "found.courtyard", ""},
            {"weeds", {"flagstones", "paving"},
             "The weeds have split the paving into a map of small "
             "countries. A path of bare stone runs from the gate to the "
             "chapel door, where feet have kept it clear.",
             "", ""},
        };
        r.hidden = {
            {"You run a hand round the well's rim and find scratches "
             "under the moss: tally marks, hundreds of them, in fives. "
             "The last group is one short.",
             "found.courtyard", "", {"watcher.tally"}, ""},
        };
        r.lines = {
            {"The Watcher has moved his stool nearer the chapel door.",
             "quest.keep_cleared.complete", "quest.the_nameless.complete"},
            {"The bell carries across the yard now, and the Watcher looks "
             "up each time it speaks.",
             "quest.the_bell.complete", ""},
            {"The Watcher sits with the gate at his back for the first "
             "time.",
             "quest.the_nameless.complete", ""},
            {"You could walk the yard blind by now, with the gate behind "
             "you and the well at your elbow.",
             "known.courtyard", ""},
        };
    }
    {
        Location &r = at(rooms, "watchtower_base");
        r.details = {
            {"rope", {"bell rope"},
             "Frayed to a few strands. It would take your weight once, "
             "perhaps.",
             "", ""},
            {"stair", {"steps", "wall"},
             "Each step is dished at the centre by generations of boots. "
             "At shoulder height a ringer has scratched his rounds into "
             "the wall, a short stroke for every watch he kept.",
             "", ""},
        };
        r.lines = {
            {"From above comes the scrape of something large shifting its "
             "weight.",
             "quest.the_bell.started", "quest.the_bell.complete"},
            {"Wind still comes down the stairwell, and it carries the "
             "bell's low note with it.",
             "quest.the_bell.complete", ""},
        };
    }
    {
        Location &r = at(rooms, "watchtower_top");
        r.details = {
            {"bell", {"clapper"},
             "The bell is the size of a cart wheel turned on end. Its "
             "clapper is bound in feathers and twine, so tightly that "
             "it must have taken weeks.",
             "", "quest.the_bell.complete"},
            {"bell", {"clapper"},
             "The bell hangs clean. Struck, it throws its note out over "
             "the marsh, and something far off answers with a gull's "
             "cry.",
             "quest.the_bell.complete", ""},
            {"nest", {"sticks", "brass", "bones"},
             "Spoons, buckles, a monocle, a thimble. The crow takes "
             "anything that holds the light.",
             "", "quest.the_bell.complete"},
        };
        r.hidden = {
            {"Under the place where the nest sat, wedged in the corner "
             "of the frame, is the ringer's log, swollen with damp.",
             "found.watchtower_top", "note.ringers_log", {},
             "quest.the_bell.complete"},
        };
        r.lines = {
            {"The nest smells of old meat and polished metal.", "",
             "quest.the_bell.complete"},
        };
    }
    {
        Location &r = at(rooms, "armory");
        r.details = {
            {"racks", {"rack", "weapons"},
             "Most of the weapons have rusted to the racks. Pulled free, "
             "they would crumble in your hand.",
             "", ""},
            {"chalk", {"names", "marks"},
             "Over each rack a name is chalked, some fresh enough to "
             "smudge. The newest rack has no name above it.",
             "", ""},
        };
        r.hidden = {
            {"Under the lowest rack, where the dust lies deepest, is a "
             "square of oilcloth. Inside is a whetstone, dry and flat.",
             "found.armory", "whetstone", {}, ""},
        };
        r.lines = {
            {"You have stopped flinching at how the racks creak.",
             "known.armory", ""},
        };
    }
    {
        Location &r = at(rooms, "chapel");
        r.details = {
            {"altar", {"cloth", "candles"},
             "A slab of grey stone under a cloth worn to threads. Candle "
             "stubs sit in the wax of their own runoff, and one of them "
             "was lit recently.",
             "", ""},
            {"window", {"glass", "windows", "figure"},
             "Most of the glass is gone. What is left shows a figure with "
             "the face scratched out and both hands held open, to show "
             "that they are empty.",
             "", ""},
            {"panel", {"wainscot", "passage"},
             "The panel behind the altar stands open on a narrow passage "
             "to the east. Cold air that smells of ink comes through.",
             "chapel.vestry_open", ""},
        };
        r.hidden = {
            {"Behind the altar a panel of the wainscot has a thumb-hollow "
             "worn into it. It slides, and cold air that smells of ink "
             "comes out of a narrow passage leading east.",
             "found.chapel", "", {"chapel.vestry_open"}, ""},
        };
        r.lines = {
            {"A panel behind the altar stands open on a passage east.",
             "chapel.vestry_open", ""},
            {"The stair down seems quieter than it did.",
             "quest.keep_cleared.complete", "quest.the_nameless.complete"},
            {"A candle burns on the altar that you did not light.",
             "quest.the_nameless.complete", ""},
        };
    }
    {
        Location &r = at(rooms, "undercroft");
        r.details = {
            {"post", {"alcove", "floor"},
             "The Knight's post is a stone alcove. The floor in front of "
             "it is worn into two shallow prints, where one pair of feet "
             "has stood for a very long time.",
             "", ""},
        };
        r.lines = {
            {"The cold seems to lean toward you.", "",
             "quest.keep_cleared.complete"},
            {"The Knight's armour lies where it fell, with nothing in it "
             "but dust.",
             "quest.keep_cleared.complete", ""},
        };
    }
    {
        Location &r = at(rooms, "crypt_stair");
        r.details = {
            {"wall", {"scratches", "marks", "writing"},
             "The stone is rough here. In places it has been scored, "
             "recently, by something that pressed hard.",
             "", ""},
        };
        r.lines = {
            {"Below you, something has stopped holding its breath.",
             "quest.the_keepsake.complete", "quest.the_nameless.complete"},
        };
    }
    {
        Location &r = at(rooms, "crypt");
        r.details = {
            {"bones", {"skeletons", "skulls", "scatter"},
             "The bones are old and have long since come apart. A few of "
             "the skulls have been turned to face the door, one at a "
             "time, over a long period.",
             "", ""},
            {"rubble", {"niche", "west wall", "doorway"},
             "The rubble in the west wall is stacked too tidily to be a "
             "collapse. Behind it is a doorway.",
             "quest.the_struck_name.started", ""},
        };
        r.lines = {
            {"Now that you know to look, the rubble in the west wall is "
             "stacked too neatly to be a collapse.",
             "quest.the_struck_name.started", ""},
        };
    }
    {
        Location &r = at(rooms, "bone_chamber");
        r.details = {
            {"skulls", {"skull", "numbers", "gap"},
             "Each skull has a number inked on the brow in a keeper's "
             "neat hand. The numbers run in order with one gap, and the "
             "skull after the gap has been moved and put back facing the "
             "wrong way.",
             "", ""},
            {"cuirass", {"peg", "armour", "armor"},
             "Stiff leather, shaped to a chest narrower than yours. Whoever "
             "wore it oiled it regularly until the very end.",
             "", ""},
        };
        r.hidden = {
            {"In the jaw of the skull that faces the wrong way, wrapped "
             "in a scrap of cloth, you find the right half of a slate "
             "tablet.",
             "found.bone_chamber", "name_shard_right", {},
             "quest.the_struck_name.started"},
        };
    }
    {
        Location &r = at(rooms, "collapsed_passage");
        r.details = {
            {"webbing", {"web", "strands", "silk"},
             "Pull at a strand and the whole span trembles. Something far "
             "off answers in kind.",
             "", ""},
        };
        r.hidden = {
            {"Under the rubble lies a keeper's pack, rotted flat. In the "
             "lining a clay vial has survived.",
             "found.collapsed_passage", "health_potion", {}, ""},
        };
    }
    {
        Location &r = at(rooms, "spider_den");
        r.details = {
            {"bundles", {"bones", "ornaments", "silk"},
             "Each bundle is wrapped with care and hung in order of size. "
             "Whatever hung them meant them to be kept, and had no "
             "interest in eating them.",
             "", ""},
        };
        r.lines = {
            {"The silk is slack in places where something used to keep "
             "it tight.", "", "quest.keep_cleared.complete"},
        };
    }
    {
        Location &r = at(rooms, "flooded_tunnel");
        r.details = {
            {"water", {"surface", "ripple"},
             "The water is black and warmer than it should be this far "
             "down. The surface keeps its ripple long after you stop "
             "moving.",
             "", ""},
        };
        r.lines = {
            {"The water has gone still, and stays still.",
             "quest.the_keepsake.complete", ""},
        };
    }
    {
        Location &r = at(rooms, "sealed_vault");
        r.details = {
            {"niches", {"niche", "shelf", "wall"},
             "Niches line the wall at hand height, each just big enough "
             "for a bowl or a locket. Most are empty. The one at the end "
             "is worn smooth by a hand.",
             "", ""},
        };
        r.lines = {
            {"The vault door stands open on the stair now, and the dry "
             "air has begun to move.",
             "quest.the_keepsake.complete", ""},
        };
    }
    {
        Location &r = at(rooms, "abyssal_stair");
        r.details = {
            {"steps", {"stair", "walls"},
             "The steps are cut too evenly to be natural. Each one is "
             "worn at its outer edge, as though a great many people went "
             "down and very few came back.",
             "", ""},
        };
        r.lines = {
            {"The stair is quiet. Your own footsteps are the only ones "
             "on it.",
             "quest.the_nameless.complete", ""},
        };
    }
    {
        Location &r = at(rooms, "abyss");
        r.details = {
            {"floor", {"scoring", "rows", "lines"},
             "The floor is scored in long rows. Each row is a little "
             "less wrong than the one before it.",
             "", "quest.the_nameless.complete"},
            {"floor", {"scoring", "rows", "lines"},
             "The scoring stops at the last clean line. Nothing has been "
             "added since.",
             "quest.the_nameless.complete", ""},
        };
        r.lines = {
            {"The place is empty, but gently so, as a room is after "
             "someone has been allowed to leave it.",
             "ending.talked", ""},
            {"The silence here has weight. Whatever stood on this floor "
             "did not leave quietly, and the stone remembers it.",
             "ending.fought", ""},
            {"The place is empty.", "quest.the_nameless.complete",
             "ending.recorded"},
        };
    }
    {
        Location &r = rooms["vestry"] = Location{
            "vestry",
            "the Vestry",
            "A narrow room behind the altar, lined floor to ceiling with "
            "pigeonholes. It smells of ink and cold stone. A lectern "
            "faces a window that was bricked up before anyone now living "
            "was born.",
            {{"west", "chapel"}},
            {},
            std::nullopt,
            std::nullopt,
            {},
            {},
            {},
            {}};
        r.details = {
            {"lectern", {"ledger", "book"},
             "A ledger lies open on the lectern, its pages swollen with "
             "damp. Names run down the left margin and beside each one "
             "the door that keeper stood at. Seven doors are listed, and "
             "only the sixth has a name struck out. A note in the margin "
             "reads: 'E.H. asked that it be left unfinished.'",
             "", ""},
            {"pigeonholes", {"holes", "shelves", "rolls"},
             "Most are stuffed with rolls of paper gone to felt. One "
             "holds a single slate shard, filed like a letter.",
             "", "found.vestry"},
            {"pigeonholes", {"holes", "shelves", "rolls"},
             "Most are stuffed with rolls of paper gone to felt. One "
             "stands empty.",
             "found.vestry", ""},
            {"window", {"bricks"},
             "The brick is laid course over course, with mortar thick as a "
             "wrist, by someone who wanted the light kept out, or "
             "something kept in.",
             "", ""},
        };
        r.hidden = {
            {"You draw the slate shard from its pigeonhole. It is the "
             "left half of a tablet, chiselled with the start of a name. "
             "The ledger beside it says the other half was taken down "
             "among the dead.",
             "found.vestry", "name_shard_left",
             {"quest.the_struck_name.started"}, ""},
        };
        r.lines = {
            {"The quiet here is the kind a room has when it was made for "
             "one person to write in.",
             "known.vestry", ""},
            {"The struck line in the ledger has been written in again, "
             "in a hand that is a little like yours.",
             "quest.the_struck_name.complete", ""},
        };
    }
    {
        Location &r = rooms["names_wall"] = Location{
            "names_wall",
            "the Wall of Names",
            "A long, low chamber whose walls are cut into small square "
            "plaques, each bearing a single name. There are hundreds of "
            "them in rows that run back into the dark. The air is dry "
            "and entirely still.",
            {{"east", "crypt"}},
            {},
            std::nullopt,
            std::nullopt,
            {},
            {},
            {},
            {}};
        r.details = {
            {"plaques", {"names", "wall", "rows"},
             "Every plaque is one name in the same plain letters. Some "
             "have been touched so often that the letters have gone "
             "soft.",
             "", ""},
            {"gap", {"blank", "groove", "sixth row", "plaque"},
             "One plaque in the sixth row is blank, and the stone round "
             "it is rubbed bright. Beneath it a groove the width of a "
             "slate tablet waits.",
             "", "quest.the_struck_name.complete"},
            {"gap", {"blank", "groove", "sixth row", "plaque"},
             "The sixth-row plaque reads EDDA HARROW. The letters look "
             "as if they were always there.",
             "quest.the_struck_name.complete", ""},
        };
        r.lines = {
            {"Among so many names, one is warm to the touch.",
             "quest.the_struck_name.complete", ""},
        };
    }
}

} // namespace keepsake::world
