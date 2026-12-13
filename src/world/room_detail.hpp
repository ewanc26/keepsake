#ifndef KEEPSAKE_WORLD_ROOM_DETAIL_HPP
#define KEEPSAKE_WORLD_ROOM_DETAIL_HPP

#include <string>
#include <unordered_map>

#include "world/location.hpp"

namespace keepsake::world {

// Fills in the examinable details, search finds and flag-gated description
// lines of the hand-authored rooms. All of it is static content keyed on
// quest flags, so none of it is saved: a player's state is only ever the
// flags it reads. Called once from World::createDefault().
void populateRoomDetail(std::unordered_map<std::string, Location> &rooms);

} // namespace keepsake::world

#endif
