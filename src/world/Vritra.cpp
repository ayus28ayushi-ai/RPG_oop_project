#include "../../include/world/Vritra.h"
using namespace std;

// stats, XP reward and loot exactly as in the report: HP 60 / Attack 11 / Defence 5 / XP 200
Vritra::Vritra()
    : Monster("Vritra", 60, 11, 5, 200, Item("Swarna Mukut", "WEAPON", 0)) {}

string Vritra::specialAbility(Combatant& target) {
    target.takeDamage(BREATH_DAMAGE);
    return name() + " exhales a river of molten light for " + to_string(BREATH_DAMAGE) + " damage! (Molten Breath)";
}

bool Vritra::isFinalBoss() const { return true; }
