#ifndef DICE_H
#define DICE_H

#include <random>

// Source of chance for the game (critical hits and fleeing). An interface, so tests can supply
// a scripted implementation and make combat fully deterministic.
class Dice {
public:
    virtual ~Dice() = default;
    // true with probability percent/100 (0 never, 100 always)
    virtual bool roll(int percent) = 0;
};

// The real thing: std::mt19937 seeded explicitly (same seed -> same game).
class RandomDice : public Dice {
private:
    std::mt19937 engine_;
public:
    explicit RandomDice(unsigned int seed);
    RandomDice();                       // seeds from std::random_device
    bool roll(int percent) override;
};

#endif
