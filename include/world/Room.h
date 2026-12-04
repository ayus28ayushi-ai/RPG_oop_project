#ifndef ROOM_H
#define ROOM_H

#include <iostream>
#include <memory>
#include "Monster.h"
#include "../inventory_items/Item.h"



const int NORTH = 0;
const int EAST = 1;
const int SOUTH = 2;
const int WEST = 3;
const int DIRECTIONS = 4;
const int NO_EXIT = -1;


// A room owns its monster through std::unique_ptr<Monster>, so a derived monster (Pishacha,
// Vritra, ...) is stored without slicing. Because of that a Room is move-only: copying a Room
// would have to copy (clone) a polymorphic monster, which the game never needs.
class Room {
private:
    std::string roomName;
    std::string roomDescription;
    std::unique_ptr<Monster> roomMonster;           // null when the room has no monster
    Item roomLoot;                                  // loot lying in the room itself (rooms without a monster)
    bool lootPresent;
    int exits[DIRECTIONS];
public:

    Room(const std::string& name = "Empty Room", const std::string& description = "");

    std::string name() const;
    std::string description() const;

    // exits
    // throws std::invalid_argument for a direction outside 0-3 or a room number below NO_EXIT.
    // (Whether the destination room really exists is checked by Dungeon::connectRooms.)
    Room& setExit(int direction, int roomNumber);   // returns *this so calls can be chained
    int exit(int direction) const;                  // -1 when there is no exit or a bad direction

    // monster: the room takes ownership of the monster it is given
    void setMonster(std::unique_ptr<Monster> m);    // throws std::invalid_argument if m is null
    Monster* monster();                             // non-owning access; nullptr when there is no monster
    const Monster* monster() const;
    bool hasLiveMonster() const;

    // loot: ONE path for every room. It is either the room's own loot, or the loot of the
    // defeated monster standing here; it can be taken only once.
    void setLoot(const Item& item);
    bool hasLoot() const;
    Item takeLoot();                                // empty Item() when there is nothing to take

    friend std::ostream& operator<<(std::ostream& out, const Room& r);
};

#endif
