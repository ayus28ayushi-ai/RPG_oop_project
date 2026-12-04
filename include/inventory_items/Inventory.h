#ifndef INVENTORY_H
#define INVENTORY_H

#include <iostream>
#include "Item.h"

// A bag backed by a raw dynamic array. This class deliberately keeps the Rule of Three
// (copy constructor, copy assignment, destructor) as the course's deep-copy demonstration.
//
// Error policy:
//   * invalid capacity            -> std::invalid_argument (constructor)
//   * invalid index in operator[] -> std::out_of_range
//   * a full bag / empty item     -> NOT exceptional: tryAdd() returns false, operator+= ignores it
class Inventory {
private:
    // member variables
    Item* items;
    int capacity;
    int count;

    // allocates a new array of 'cap' slots holding copies of the first 'n' source items;
    // frees the new array itself if copying throws, so nothing leaks
    static Item* cloneItems(const Item* source, int n, int cap);
    
public:
    // constructors and destructors
    explicit Inventory(int cap = 10);               // throws std::invalid_argument unless 1 <= cap <= 100
    Inventory(const Inventory& other);
    ~Inventory();
    
    // getters and bool functions
    int getSize() const;
    int getCapacity() const;
    bool isFull() const;
    bool removeAt(int position);                    // false when the position is invalid
    bool tryAdd(const Item& item);                  // false when the bag is full or the item is empty

    //operator overloading functions
    Inventory& operator=(const Inventory& other);   // allocate first, commit after: strong guarantee
    Inventory& operator+=(const Item& item);        // best-effort add (use tryAdd to learn the result)
    Item& operator[](int position);                 // throws std::out_of_range
    const Item& operator[](int position) const;     // throws std::out_of_range
    bool operator==(const Inventory& other) const;
    bool operator!=(const Inventory& other) const;
    friend std::istream& operator>>(std::istream& in, Inventory& bag);
    friend std::ostream& operator<<(std::ostream& out, const Inventory& bag);

};

#endif
