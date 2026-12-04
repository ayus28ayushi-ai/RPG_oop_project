#ifndef COMBATANT_H
#define COMBATANT_H

#include <string>

// Abstract base class for everything that can take part in combat (Hero and Monster).
// It holds only the behaviour that is genuinely common to both sides of a fight; combat code
// that works on a Combatant& is dispatched at run time (dynamic binding) to the real type.
//
// The destructor is public and virtual, so a derived object deleted through a Combatant* or
// std::unique_ptr<Monster> is destroyed completely.
// Copying is protected: a Combatant can only be copied by a derived class, which prevents
// accidental slicing through a base-class reference.
class Combatant {
public:
    virtual ~Combatant() = default;

    virtual std::string name() const = 0;
    virtual int attackPower() const = 0;        // total attack used in the damage formula
    virtual int defencePower() const = 0;       // defence used in the damage formula
    virtual bool isAlive() const = 0;
    virtual void takeDamage(int amount) = 0;    // throws std::invalid_argument if amount < 0

protected:
    Combatant() = default;
    Combatant(const Combatant&) = default;
    Combatant& operator=(const Combatant&) = default;
};

#endif
