#ifndef RAKSHASA_H
#define RAKSHASA_H

#include "Monster.h"

// Maya Regrowth: the demon's illusion-magic mends it, restoring REGROW_HEAL HP (never above max HP).
// Base stats, XP and loot come from the submitted report (see docs/V2_DESIGN_NOTES.md).
class Rakshasa : public Monster {
public:
    static constexpr int REGROW_HEAL = 5;

    Rakshasa();
    std::string specialAbility(Combatant& target) override;
};

#endif
