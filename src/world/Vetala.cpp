#include "../../include/world/Vetala.h"
using namespace std;

// stats, XP reward and loot exactly as in the report: HP 30 / Attack 7 / Defence 2 / XP 45
Vetala::Vetala()
    : Monster("Vetala", 30, 7, 2, 45, Item("Amrit Kalash", "POTION", 40)) {}

string Vetala::specialAbility(Combatant& target) {
    target.takeDamage(CURSE_DAMAGE);
    return name() + " whispers your name and the curse burns you for " + to_string(CURSE_DAMAGE) + " damage! (Whispered Name)";
}
