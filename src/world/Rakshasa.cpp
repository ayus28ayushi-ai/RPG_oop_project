#include "../../include/world/Rakshasa.h"
using namespace std;

// stats, XP reward and loot exactly as in the report: HP 45 / Attack 9 / Defence 3 / XP 70
Rakshasa::Rakshasa()
    : Monster("Rakshasa", 45, 9, 3, 70, Item("Amrit Kalash", "POTION", 40)) {}

string Rakshasa::specialAbility(Combatant& target) {
    (void)target;   // this ability only affects the Rakshasa itself
    healSelf(REGROW_HEAL);
    return name() + " weaves maya and its wounds close, restoring up to " + to_string(REGROW_HEAL) + " HP! (Maya Regrowth)";
}
