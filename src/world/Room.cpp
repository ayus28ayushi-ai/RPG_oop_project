#include "../../include/world/Room.h"
#include <stdexcept>
using namespace std;


Room::Room(const string& name, const string& description)
    : roomName(name), roomDescription(description), roomMonster(nullptr),
      roomLoot(), lootPresent(false) {
    for (int i = 0; i < DIRECTIONS; i++) {
        exits[i] = NO_EXIT;
    }
}

string Room::name() const { return roomName; }
string Room::description() const { return roomDescription; }

// *this is returned to allow chaining
Room& Room::setExit(int direction, int roomNumber) {
    if (direction < 0 || direction >= DIRECTIONS) {
        throw invalid_argument("Invalid exit direction");
    }
    if (roomNumber < NO_EXIT) {
        throw invalid_argument("Invalid destination room number");
    }
    exits[direction] = roomNumber;
    return *this;
}

int Room::exit(int direction) const {
    if (direction < 0 || direction >= DIRECTIONS) {
        return NO_EXIT;
    }
    return exits[direction];
}

void Room::setMonster(unique_ptr<Monster> m) {
    if (!m) {
        throw invalid_argument("setMonster needs a monster");
    }
    roomMonster = std::move(m);
}

Monster* Room::monster() { return roomMonster.get(); }
const Monster* Room::monster() const { return roomMonster.get(); }

bool Room::hasLiveMonster() const { return roomMonster && roomMonster->isAlive(); }

void Room::setLoot(const Item& item) {
    roomLoot = item;
    lootPresent = true;
}

bool Room::hasLoot() const {
    return lootPresent || (roomMonster && roomMonster->hasLoot());
}

// the loot can be taken only once. The caller (Game) checks that the hero has space first, so
// loot is never consumed by a failed pickup.
Item Room::takeLoot() {
    if (lootPresent) {
        lootPresent = false;
        return roomLoot;
    }
    if (roomMonster) {
        return roomMonster->takeLoot();     // an empty Item() if the monster has nothing left
    }
    return Item();
}

ostream& operator<<(ostream& out, const Room& r) {
    const char* dirNames[DIRECTIONS] = {"North", "East", "South", "West"};
    out << "=== " << r.roomName << " ===" << endl;
    out << r.roomDescription << endl;
    out << "Exits:";
    bool any = false;
    for (int i = 0; i < DIRECTIONS; i++) {
        if (r.exits[i] != NO_EXIT) {
            out << " " << dirNames[i] << "(" << r.exits[i] << ")";
            any = true;
        }
    }
    if (!any) {
        out << " none";
    }
    out << endl;
    if (r.hasLiveMonster()) {
        out << "Monster: " << *r.roomMonster << endl;
    }
    else if (r.roomMonster) {
        out << "The remains of the " << r.roomMonster->name() << " lie here." << endl;
    }
    if (r.lootPresent) {
        out << "Loot: " << r.roomLoot << endl;
    }
    else if (r.roomMonster && r.roomMonster->hasLoot()) {
        out << "Loot: " << r.roomMonster->loot() << endl;
    }
    return out;
}
