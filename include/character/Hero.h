//
// Created by P.C.V Saiteja on 23/10/26.
//

#ifndef OOPS_HERO_H
#define OOPS_HERO_H
#include <string>
#include "../entities/Combatant.h"
#include "../inventory_items/Inventory.h"
#include "Stats.h"
#include "../inventory_items/Item.h"
#include <iostream>

// The player. Is-a Combatant; has-a Stats, Inventory and equipped Item (composition).
class Hero : public Combatant {
private:
    std::string name_;
    int experience;
    Stats heroStats;
    Inventory heroBag;
    Item equippedItem;

    // Static counter semantics: the number of Hero objects that are ALIVE right now.
    // Constructors (including copy) increment it, the destructor decrements it, and
    // assignment leaves it unchanged because it creates no new object.
    static int count;
public:
    explicit Hero (const std::string &name);        // throws std::invalid_argument for an empty name
    Hero (const Hero& other);                       // counted as a new live Hero
    Hero& operator=(const Hero& other) = default;   // no new object, so the count is unchanged
    ~Hero () override;

    // Combatant interface
    std::string name() const override;
    int attackPower() const override;               // base attack + equipped weapon power
    int defencePower() const override;
    bool isAlive() const override;
    void takeDamage(int damage) override;

    std::string getName () const;
    Hero& rename(const std::string& newName);       // throws std::invalid_argument for an empty name
    int getExperience() const;
    const Stats& getStats() const;
    const Inventory& getBag() const;
    const Item& equipped() const;

    Hero& pickUp(const Item& item);                 // chainable, best-effort (ignored if the bag is full)
    bool canCarry() const;                          // true while the bag has a free slot
    bool tryPickUp(const Item& item);               // false if the bag is full
    Hero& heal(int amount);
    Hero& gainXP(int amount);                       // negative throws std::invalid_argument; 0 does nothing

    bool equip(int index);                          // false: bad slot or not a weapon
    bool usePotion();                               // false: no potion in the bag

    static int heroCount();

    friend std::ostream& operator<< (std::ostream& o, const Hero& hero);
};

#endif //OOPS_HERO_H
