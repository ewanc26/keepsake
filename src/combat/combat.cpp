#include "combat/combat.hpp"

#include <algorithm>
#include <random>

namespace keepsake::combat {

namespace {

const std::vector<EnemyDef> &enemyRegistry() {
    static const std::vector<EnemyDef> enemies = {
        {"hollow_knight", "the Hollow Knight", 24, 4, 1, 45, "",
         "Plate armour with nothing inside that you can see, standing at a post it has not left in a very long time. The helm turns to follow you, half a second late.",
         "The Hollow Knight sets its feet and lifts its sword with both hands."},
        {"skeletal_thrall", "a skeletal thrall", 16, 3, 0, 18, "",
         "A heap of bones that has agreed to be a soldier. The jaw hangs and swings, and its grip on the short blade is better than the rest of it deserves.",
         "The thrall draws its arm back, and the whole frame creaks."},
        {"cave_spider", "a cave spider", 10, 2, 0, 10, "silk_gloves",
         "Low and pale, with legs that fold under it like a sprung trap. It watches you with too many eyes, and none of them blink.",
         "The spider gathers itself on its back legs."},
        // Side quest "the_bell" (see quest.cpp); watchtower content, never
        // part of the main line.
        {"carrion_crow", "a carrion crow", 14, 3, 0, 20, "brass_spyglass",
         "A crow the size of a hound. It has worked the tower's brass into its plumage, so that it glints when it turns, and it holds your gaze on purpose.",
         "The crow spreads its wings until they fill the doorway."},
        {"tunnel_crawler", "the tunnel crawler", 20, 5, 1, 25, "steel_sword",
         "Something long and armoured that lives mostly under the water. What shows is a plated back and a mouth that opens sideways.",
         "The water ahead of you swells and drains away."},
        {"rot_warden", "the Rot Warden", 40, 6, 2, 80, "silver_locket",
         "A tall figure in the remains of a keeper's robe, its hands bound with rotted cord. It stands before the door as if the door were the only thing it was ever given.",
         "The Warden lifts its bound hands and the cord begins to part."},
        {"nameless_thing", "the Nameless Thing", 60, 8, 3, 150,
         "ring_of_the_watcher",
         "It has a shape in the way a coat on a hook has a shape. Nothing in the face holds still long enough to be a face.",
         "The Nameless Thing turns your own posture back at you, a moment before you move."},
    };
    return enemies;
}

std::mt19937 &rng() {
    static std::mt19937 engine{std::random_device{}()};
    return engine;
}

int rollDamage(int attack, int defense) {
    std::uniform_int_distribution<int> variance(-2, 2);
    int base = attack - defense + variance(rng());
    return std::max(1, base);
}

} // namespace

const EnemyDef *findEnemyDef(const std::string &id) {
    const auto &enemies = enemyRegistry();
    auto it = std::find_if(enemies.begin(), enemies.end(),
                           [&](const EnemyDef &e) { return e.id == id; });
    return it == enemies.end() ? nullptr : &(*it);
}

Result run(entity::Character &player, const EnemyDef &enemyDef,
           std::ostream &out) {
    int enemyHp = enemyDef.hp;

    out << "You square off against " << enemyDef.name << ".\n";

    // Every third exchange the enemy telegraphs a heavy blow (EnemyDef::
    // telegraph) and throws it with half again its usual attack. You see
    // it coming and brace, which takes half your defence off the damage;
    // for any enemy that out-hits your defence the blow still lands harder
    // than an ordinary strike.
    int round = 0;
    while (player.hp > 0 && enemyHp > 0) {
        ++round;
        const bool heavy = round % 3 == 0 && !enemyDef.telegraph.empty();
        if (heavy) out << enemyDef.telegraph << "\n";
        int dealt = rollDamage(player.attack, enemyDef.defense);
        enemyHp = std::max(0, enemyHp - dealt);
        out << "You strike " << enemyDef.name << " for " << dealt
            << " damage. (" << enemyHp << "/" << enemyDef.hp << " HP)\n";
        if (enemyHp == 0) break;

        int taken = heavy ? std::max(1, rollDamage(enemyDef.attack * 3 / 2,
                                                   player.defense) -
                                            player.defense / 2)
                          : rollDamage(enemyDef.attack, player.defense);
        player.hp = std::max(0, player.hp - taken);
        out << enemyDef.name << (heavy ? " lands the heavy blow for "
                                       : " strikes back for ")
            << taken << " damage. (" << player.hp << "/" << player.maxHp
            << " HP)\n";
    }

    if (player.hp == 0) {
        out << "\nYou collapse. Everything goes dark.\n";
        return Result::Defeat;
    }

    out << "\n" << enemyDef.name << " falls.\n";
    player.gainXp(enemyDef.xpReward);
    out << "You gain " << enemyDef.xpReward << " XP.\n";
    if (!enemyDef.lootItemId.empty()) {
        player.addItem(enemyDef.lootItemId);
        out << "It drops something.\n";
    }
    return Result::Victory;
}

} // namespace keepsake::combat
