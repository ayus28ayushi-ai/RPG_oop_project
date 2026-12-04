#include "../../include/world/Pishacha.h"
using namespace std;

// stats, XP reward and loot exactly as in the report: HP 20 / Attack 5 / Defence 1 / XP 30
Pishacha::Pishacha()
    : Monster("Pishacha", 20, 5, 1, 30, Item("Sanjivani Elixir", "POTION", 30)) {}

string Pishacha::specialAbility(Combatant& target) {
    target.takeDamage(DRAIN_DAMAGE);
    healSelf(DRAIN_DAMAGE);
    return name() + " tears into your flesh and drains " + to_string(DRAIN_DAMAGE) + " HP! (Flesh-Feast)";
}
