#ifndef DUNGEON_H
#define DUNGEON_H

#include "Room.h"

// the dungeon owns a dynamic array of Rooms and is never copied
class Dungeon {
private:
    Room* rooms;
    int roomCount;
    void checkRoom(int roomNumber) const;           // throws std::out_of_range
public:
    explicit Dungeon(int count = 6);                // throws std::invalid_argument if count < 1
    ~Dungeon();

    // copying is disabled: two Dungeons must never free the same array
    Dungeon(const Dungeon& other) = delete;
    Dungeon& operator=(const Dungeon& other) = delete;

    int size() const;
    Room& operator[](int roomNumber);               // throws std::out_of_range
    const Room& operator[](int roomNumber) const;   // throws std::out_of_range

    // Validated map building: both rooms must exist (std::out_of_range) and the direction must
    // be 0-3 (std::invalid_argument). Links one way only; call it twice for a two-way passage.
    void connectRooms(int from, int direction, int to);

    // builds the six-room map from the blueprint (throws std::logic_error with fewer than 6 rooms)
    void buildDefault();
};

#endif
