#ifndef PISHACHA_H
#define PISHACHA_H

#include "Monster.h"

// Flesh-Feast: drains the target. Deals DRAIN_DAMAGE damage that ignores defence and heals the Pishacha by the same amount.
// Base stats, XP and loot come from the submitted report (see docs/V2_DESIGN_NOTES.md).
class Pishacha : public Monster {
public:
    static constexpr int DRAIN_DAMAGE = 3;

    Pishacha();
    std::string specialAbility(Combatant& target) override;
};

#endif
