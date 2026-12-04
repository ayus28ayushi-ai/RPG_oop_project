#include "../../include/engine/Dice.h"

RandomDice::RandomDice(unsigned int seed) : engine_(seed) {}

RandomDice::RandomDice() : engine_(std::random_device{}()) {}

bool RandomDice::roll(int percent) {
    std::uniform_int_distribution<int> d100(0, 99);
    return d100(engine_) < percent;
}
