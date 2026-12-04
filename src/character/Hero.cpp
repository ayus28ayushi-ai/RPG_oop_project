//
// Created by P.C.V Saiteja on 23/10/26.
//

#include "../../include/character/Hero.h"
#include"../../include/inventory_items/Item.h"
#include <stdexcept>
#include <string>

int Hero::count = 0;

Hero::Hero( const std::string &name)
    :   name_(name),
        experience(0),
        heroStats(40, 40, 6, 2, 1),
        heroBag(),
        equippedItem("Rusty Sword", "WEAPON", 3){
    if (name.empty()) {
        throw std::invalid_argument("Hero name cannot be empty");
    }
    heroBag += Item("Healing Potion", "POTION", 20);
    count++;    // only reached when construction succeeded
}

Hero::Hero(const Hero& other)
    :   Combatant(other),
        name_(other.name_),
        experience(other.experience),
        heroStats(other.heroStats),
        heroBag(other.heroBag),
        equippedItem(other.equippedItem) {
    count++;
}

Hero::~Hero() {
    count--;
}

const Stats &Hero::getStats() const {
    return heroStats;
}

const Inventory &Hero::getBag() const {
    return heroBag;
}

const Item &Hero::equipped() const {
    return equippedItem;
}

std::string Hero::name() const {
    return name_;
}

std::string Hero::getName() const {
    return name();
}

Hero& Hero::rename(const std::string& newName) {
    if (newName.empty()) {
        throw std::invalid_argument("Hero name cannot be empty");
    }
    name_ = newName;
    return *this;
}

int Hero::getExperience() const {
    return experience;
}

Hero& Hero::heal(int amount) {
    heroStats.heal(amount);
    return *this;
}

void Hero::takeDamage(int damage) {
    heroStats.takeDamage(damage);
}

bool Hero::isAlive() const {
    return heroStats.getHp() > 0;
}

bool Hero::canCarry() const {
    return !heroBag.isFull();
}

bool Hero::tryPickUp(const Item& item) {
    return heroBag.tryAdd(item);
}

Hero& Hero::pickUp(const Item& item) {
    tryPickUp(item);
    return *this;
}

Hero& Hero::gainXP(int amount) {
    if (amount < 0) {
        throw std::invalid_argument("XP cannot be negative");
    }

    experience += amount;

    // keep levelling until the remaining XP is below the next threshold
    while (experience >= heroStats.getLevel() * 40) {
        experience -= heroStats.getLevel() * 40;
        ++heroStats;
    }
    return *this;
}

bool Hero::equip(int index) {
    if (index < 0 || index >= heroBag.getSize()) {
        return false;
    }

    const Item &item = heroBag[index];

    if (item.getType() != "WEAPON") {
        return false;
    }
    equippedItem = item;
    return true;
}

bool Hero::usePotion() {
    for (int i = 0; i < heroBag.getSize(); i++) {
        if (heroBag[i].getType() == "POTION") {
            heroStats.heal(heroBag[i].getPower());
            heroBag.removeAt(i);
            return true;
        }
    }
    return false;
}

int Hero::attackPower() const {
    return heroStats.getAttack() + equippedItem.getPower();
}

int Hero::defencePower() const {
    return heroStats.getDefence();
}

int Hero::heroCount() {
    return count;
}

std::ostream& operator<<(std::ostream& o, const Hero& hero) {
    o << "Hero: "<< hero.getName() << std::endl;
    o << "XP: " << hero.getExperience() << std::endl;
    o << hero.getStats() << std::endl;
    o << "Attack Power: " << hero.attackPower() << std::endl;
    o << "Equipped Weapon: " << hero.equippedItem << std::endl;
    o << "Inventory:\n" << hero.getBag();

    return o;
}
