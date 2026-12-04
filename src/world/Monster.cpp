#include "../../include/world/Monster.h"
#include <stdexcept>
using namespace std;

int Monster::defeatedCount = 0;

// the Stats constructor validates hp/attack/defense; the other arguments are checked here
static const string& checkedName(const string& name) {
    if (name.empty()) {
        throw invalid_argument("Monster name cannot be empty");
    }
    return name;
}

static int checkedXp(int xp) {
    if (xp < 0) {
        throw invalid_argument("Monster XP reward cannot be negative");
    }
    return xp;
}

Monster::Monster(const string& name, int hp, int attack, int defense, int xpReward, const Item& loot)
    : monsterName(checkedName(name)),
      monsterStats(hp, hp, attack, defense, 1),
      rewardXp(checkedXp(xpReward)),
      monsterLoot(loot),
      lootTaken(false),
      counted(false),
      attacksMade(0) {}


string Monster::name() const { return monsterName; }
int Monster::attackPower() const { return monsterStats.getAttack(); }
int Monster::defencePower() const { return monsterStats.getDefence(); }
const Stats& Monster::stats() const { return monsterStats; }
int Monster::xpReward() const { return rewardXp; }
const Item& Monster::loot() const { return monsterLoot; }
int Monster::defeated() { return defeatedCount; }

// damage is passed to Stats, which stops HP at 0 (and rejects negative damage)
void Monster::takeDamage(int n) {
    monsterStats.takeDamage(n);
}

bool Monster::isAlive() const { return monsterStats.getHp() > 0; }

bool Monster::hasLoot() const {
    return !isAlive() && !lootTaken && monsterLoot.getName() != "None";
}

// the loot can be taken exactly once
Item Monster::takeLoot() {
    if (!hasLoot()) {
        return Item();
    }
    lootTaken = true;
    return monsterLoot;
}

// counts the monster once, and only when it is really dead
void Monster::markDefeated() {
    if (!isAlive() && !counted) {
        counted = true;
        defeatedCount++;
    }
}

string Monster::afterAttack(Combatant& target) {
    attacksMade++;
    if (attacksMade % ABILITY_INTERVAL == 0) {
        return specialAbility(target);      // virtual call: runs the derived class's version
    }
    return "";
}

string Monster::specialAbility(Combatant&) { return ""; }

bool Monster::isFinalBoss() const { return false; }

void Monster::healSelf(int amount) {
    monsterStats.heal(amount);
}

ostream& operator<<(ostream& out, const Monster& m) {
    out << m.monsterName << " [" << m.monsterStats << "] XP reward " << m.rewardXp;
    if (!m.isAlive()) {
        out << " (defeated)";
    }
    else {
        out << ", drops " << m.monsterLoot;
    }
    return out;
}
