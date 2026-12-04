#include "../../include/inventory_items/Item.h"
#include <stdexcept>
using namespace std;

int Item::itemCount = 0;

// constructor: invalid arguments are rejected instead of being silently replaced
Item::Item(string name, string type, int power) {

    if (name == "") {
        throw invalid_argument("Item name cannot be empty");
    }

    // validation for the type since it must be WEAPON or POTION
    if (type != "WEAPON" && type != "POTION") {
        throw invalid_argument("Item type must be WEAPON or POTION, got '" + type + "'");
    }

    // power cannot be negative
    if (power < 0) {
        throw invalid_argument("Item power cannot be negative");
    }

    itemName = name;
    itemType = type;
    itemPower = power;

    if (name != "None") {
        itemCount++;
    }
}

//getter functions 
string Item::getName() const { 
    return itemName; 
}
string Item::getType() const {
     return itemType; 
}
int Item::getPower() const {
     return itemPower; 
}
int Item::getTotalCreated() {
     return itemCount; 
}

//equality operator overloading function
bool Item::operator==(const Item& other) const {
    return itemName == other.itemName
        && itemType == other.itemType
        && itemPower == other.itemPower;
}

//output operator overloading function
ostream& operator<<(ostream& out, const Item& item) {
    out << item.itemName << " (" << item.itemType
        << ", power " << item.itemPower << ")";
    return out;
}

//input operator overloading function
istream& operator>>(istream& in, Item& item) {
    string name, type;
    int power;
    in >> name >> type >> power;
 
    if (!in) {
        return in;
    }
 
    // the type must be WEAPON or POTION and the power cannot be negative
    if ((type != "WEAPON" && type != "POTION") || power < 0) {
        // stream operators report bad input through the stream state, not exceptions
        in.setstate(ios::failbit);
        return in;
    }
 
    // everything is valid, so the item is changed
    item.itemName = name;
    item.itemType = type;
    item.itemPower = power;
    return in;
}
