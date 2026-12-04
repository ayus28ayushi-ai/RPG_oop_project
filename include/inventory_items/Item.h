#ifndef ITEM_H
#define ITEM_H

#include <iostream>
#include <string>

// An item is either a "WEAPON" or a "POTION".
// Validation: the main constructor throws std::invalid_argument for an empty name, a type other
// than WEAPON/POTION, or a negative power. The default item ("None", POTION, 0) is the valid
// "empty slot" value used by Inventory's array.
class Item {
private:
    // member variables
    std::string itemName;
    std::string itemType;
    int itemPower;
    // Static counter semantics: number of NAMED items (name != "None") built through the main
    // constructor since program start. Copies and empty slots are not counted.
    static int itemCount;
public:
    // constructors (no destructor needed: Item owns no raw resources, so the compiler's is correct)
    Item(std::string name = "None", std::string type = "POTION", int power = 0);

    // getters
    std::string getName() const;
    std::string getType() const;
    int getPower() const;
    static int getTotalCreated();

    // overloading functions
    friend std::ostream& operator<<(std::ostream& out, const Item& item);
    friend std::istream& operator>>(std::istream& in, Item& item);
    bool operator==(const Item& other) const;

};

#endif
