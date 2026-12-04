#ifndef VRITRA_H
#define VRITRA_H

#include "Monster.h"

// Molten Breath: deals BREATH_DAMAGE damage ignoring defence.
// Base stats, XP and loot come from the submitted report (see docs/V2_DESIGN_NOTES.md).
class Vritra : public Monster {
public:
    static constexpr int BREATH_DAMAGE = 4;

    Vritra();
    std::string specialAbility(Combatant& target) override;
    bool isFinalBoss() const override;          // defeating Vritra wins the game
};

#endif
