#ifndef MONSTER_H
#define MONSTER_H

#include <iostream>
#include <string>
#include "../entities/Combatant.h"
#include "../inventory_items/Item.h"
#include "../character/Stats.h"

// Enemy base class. Is-a Combatant; has-a Stats and a loot Item (composition).
// Monsters are polymorphic and are owned through std::unique_ptr<Monster> (see Room), so
// copying is disabled: a copy through a base reference could slice off the derived part.
//
// Subclasses (Pishacha, Vetala, Rakshasa, Vritra) override specialAbility() and isFinalBoss().
class Monster : public Combatant {
private:
    std::string monsterName;
    Stats monsterStats;
    int rewardXp;
    Item monsterLoot;
    bool lootTaken;
    bool counted;
    // makes sure one monster is counted as defeated only once
    int attacksMade;

    // Static counter semantics: total number of monsters defeated since program start. Each
    // monster is counted at most once (markDefeated), and the total is never decremented, even
    // when a defeated monster object is later destroyed.
    static int defeatedCount;
public:
    // a monster uses its special ability on every ABILITY_INTERVAL-th attack
    static constexpr int ABILITY_INTERVAL = 3;

    // Throws std::invalid_argument for an empty name, hp < 1, attack < 0, defense < 0 or xpReward < 0.
    Monster(const std::string& name = "Unknown", int hp = 1, int attack = 1,
            int defense = 0, int xpReward = 0, const Item& loot = Item());

    Monster(const Monster&) = delete;
    Monster& operator=(const Monster&) = delete;
    ~Monster() override = default;

    // Combatant interface
    std::string name() const override;
    int attackPower() const override;
    int defencePower() const override;
    bool isAlive() const override;
    void takeDamage(int n) override;

    const Stats& stats() const;
    int xpReward() const;
    const Item& loot() const;                  // the item this monster carries (even after it was taken)
    static int defeated();

    // Loot: only available once the monster is dead, and only until it has been taken.
    bool hasLoot() const;
    Item takeLoot();                           // empty Item() if there is nothing to take

    void markDefeated();

    // ---- polymorphic behaviour ----
    // Counts one attack made by this monster and, on every ABILITY_INTERVAL-th one, triggers
    // specialAbility() through the virtual call. Returns the text describing the ability
    // ("" when it was not triggered).
    std::string afterAttack(Combatant& target);

    // Monster-specific ability. The base monster has none. Overridden by each named monster.
    virtual std::string specialAbility(Combatant& target);

    // True only for the monster whose defeat wins the game (Vritra).
    virtual bool isFinalBoss() const;

    friend std::ostream& operator<<(std::ostream& out, const Monster& m);

protected:
    void healSelf(int amount);                 // for abilities that restore the monster's own HP
};

#endif
