#ifndef VETALA_H
#define VETALA_H

#include "Monster.h"

// Whispered Name: a curse that deals CURSE_DAMAGE damage ignoring defence.
// Base stats, XP and loot come from the submitted report (see docs/V2_DESIGN_NOTES.md).
class Vetala : public Monster {
public:
    static constexpr int CURSE_DAMAGE = 2;

    Vetala();
    std::string specialAbility(Combatant& target) override;
};

#endif
