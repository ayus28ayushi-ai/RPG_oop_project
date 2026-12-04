#include "../../include/inventory_items/Inventory.h"
#include <stdexcept>
#include <string>
using namespace std;

// helper used by the copy constructor and the assignment operator
Item* Inventory::cloneItems(const Item* source, int n, int cap) {
    Item* fresh = new Item[cap];
    try {
        for (int i = 0; i < n; i++) {
            fresh[i] = source[i];
        }
    } catch (...) {
        delete[] fresh;     // a copy failed half-way: release the new array, then rethrow
        throw;
    }
    return fresh;
}

// constructor 
Inventory::Inventory(int cap) : items(nullptr), capacity(cap), count(0) {
    // validating the capacity
    if (cap < 1 || cap > 100) {
        throw invalid_argument("Inventory capacity must be between 1 and 100");
    }
    items = new Item[capacity];
}

// copy constructor (deep copy)
Inventory::Inventory(const Inventory& other)
    : items(cloneItems(other.items, other.count, other.capacity)),
      capacity(other.capacity),
      count(other.count) {}

// destructor
Inventory::~Inventory() {
    delete[] items;
}

// getters and bool functions
int Inventory::getSize() const {
    return count;
}

int Inventory::getCapacity() const {
    return capacity;
}

bool Inventory::isFull() const {
    return count == capacity;
}

// removes the item at the position and moves further right items to left
bool Inventory::removeAt(int position) {
    // checking the bounds
    if (position < 0 || position >= count) {
        return false;
    }
    for (int i = position; i < count - 1; i++) {
        items[i] = items[i + 1];
    }
    items[count - 1] = Item();      // clear the vacated slot
    count--;
    return true;
}

// adds an item and reports whether it was stored
bool Inventory::tryAdd(const Item& item) {
    if (item.getName() == "None" || count == capacity) {
        return false;
    }
    items[count] = item;
    count++;
    return true;
}

// assignment operator overloading function
// The replacement array is built BEFORE the old one is released, so if allocation or copying
// throws, *this is left completely untouched (no dangling pointer, no double delete).
Inventory& Inventory::operator=(const Inventory& other) {
    if (this != &other) {
        Item* fresh = cloneItems(other.items, other.count, other.capacity);
        delete[] items;
        items = fresh;
        capacity = other.capacity;
        count = other.count;
    }
    return *this;
}

// add operator overloading function  
Inventory& Inventory::operator+=(const Item& item) {
    tryAdd(item);   // an empty item or a full bag is an ordinary game situation, not an error
    return *this;
}

// subscript operator overloading function  
Item& Inventory::operator[](int position) {
    // checking the bounds
    if (position < 0 || position >= count) {
        throw out_of_range("Inventory position " + to_string(position) + " is out of range");
    }
    return items[position];
}

// subscript operator overloading function (read only)
const Item& Inventory::operator[](int position) const {
    // checking the bounds
    if (position < 0 || position >= count) {
        throw out_of_range("Inventory position " + to_string(position) + " is out of range");
    }
    return items[position];
}

// equality operator overloading function
bool Inventory::operator==(const Inventory& other) const {
    // validating the size
    if (count != other.count) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        if (!(items[i] == other.items[i])) {
            return false;
        }
    }
    return true;
}

// inequality operator overloading function
bool Inventory::operator!=(const Inventory& other) const {
    return !(*this == other);
}

// input operator overloading function (a number, then that many items)
// Bad input is reported through the stream's failbit, like any other stream extraction.
istream& operator>>(istream& in, Inventory& bag) {
    int howMany;
    in >> howMany;
 
    if (!in) {
        return in;
    }
    // invalid count, or not enough free space for all the items
    if (howMany < 0 || howMany > bag.capacity - bag.count) {
        in.setstate(ios::failbit);
        return in;
    }
 
    for (int i = 0; i < howMany; i++) {
        Item item;
        in >> item;
        
        if (!in) {
            return in;
        }
        bag += item;
    }
    return in;
}

// output operator overloading function
ostream& operator<<(ostream& out, const Inventory& bag) {
    out << "Inventory (" << bag.count << "/" << bag.capacity << ")" << endl;
    if (bag.count == 0) {
        out << "  Bag is empty" << endl;
    } else {
        for (int i = 0; i < bag.count; i++) {
            out << "  [" << i << "] " << bag.items[i] << endl;
        }
    }
    return out;
}
