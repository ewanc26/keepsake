#ifndef KEEPSAKE_ENTITY_CHARACTER_HPP
#define KEEPSAKE_ENTITY_CHARACTER_HPP

#include <string>
#include <vector>

namespace keepsake::entity {

struct ItemStack {
    std::string itemId;
    int count = 1;
};

// A static item definition. `consumable` items are removed on use and heal
// `healAmount`; non-consumable items with a nonzero `attackBonus` or
// `defenseBonus` are a one-time permanent upgrade applied (and then removed
// from the inventory) on use — there is no equipment-slot system in Phase 1,
// just this one-shot shortcut. An item with neither is a quest item: `use`
// on it is a no-op.
struct ItemDef {
    std::string id;
    std::string name;
    std::string description;
    bool consumable = false;
    int healAmount = 0;
    int attackBonus = 0;
    int defenseBonus = 0;
    // A readable item is a lore note (journal pages, inscriptions): `use`
    // prints its description and keeps it — it can be re-read any number
    // of times and is never consumed. Orthogonal to the existing rules:
    // readable items have no bonuses and aren't consumables. See the
    // note.* items in character.cpp and the seeded cache spots in
    // world.cpp — which of them your world contains is up to your seed.
    bool readable = false;
    // A keepsake is re-usable like a readable note, and carries a line that
    // depends on whose character holds it (see keepsakeLine()). Orthogonal
    // to the other flags: keepsakes have no bonuses and are never consumed.
    bool keepsake = false;
};

// A `combine <a> with <b>` recipe. Order does not matter to the player;
// both ingredients are consumed and `resultId` is added.
struct Recipe {
    std::string firstId;
    std::string secondId;
    std::string resultId;
    std::string message;
};

// Returns the recipe joining the two items in either order, or nullptr.
const Recipe *findRecipe(const std::string &a, const std::string &b);

const ItemDef *findItemDef(const std::string &id);
const std::vector<ItemDef> &allItemDefs();

// The identity-tied sentence a keepsake adds when examined or used. Derived
// from the character's own `worldSeed`, which is pinned to the character, so
// the same keepsake reads the same on every machine and survives an import
// (unlike the gate mark, which follows the importing identity). Empty for
// an item that is not a keepsake or a character with no seed yet.
std::string keepsakeLine(const ItemDef &item, const std::string &worldSeed);

struct Character {
    std::string className = "Wanderer";
    int level = 1;
    int xp = 0;
    int hp = 20;
    int maxHp = 20;
    int attack = 4;
    int defense = 1;
    // Set at character creation from identity::deriveSeed("world") — see
    // src/identity/identity.hpp. Phase 3 will use it to bias world
    // generation by account signal instead of just anchoring the save.
    std::string worldSeed;
    // The identity-derivation version that produced worldSeed: 0 is the
    // legacy FNV-1a identity hash from before #10, 1 is the current
    // versioned SHA-256 derivation. Stored with the character so a world
    // can be attributed to the exact rule that made it, even after the
    // derivation is bumped; a character's seed is never re-derived.
    int derivationVersion = 0;
    // Set once at character creation (see util::isoNow()); preserved
    // across saves so a click.croft.rpg.character record's createdAt
    // reflects when the character was actually created, not when it was
    // last synced. Empty for a character that predates this field.
    std::string createdAt;
    std::vector<ItemStack> inventory;

    void addItem(const std::string &itemId, int count = 1);
    // Returns false and leaves the inventory unchanged if there isn't
    // enough of the item.
    bool removeItem(const std::string &itemId, int count = 1);
    int itemCount(const std::string &itemId) const;

    // Applies XP and handles level-up (flat curve: level * 20 XP to the
    // next level, +5 max HP and +1 attack/defense per level).
    void gainXp(int amount);
};

} // namespace keepsake::entity

#endif
