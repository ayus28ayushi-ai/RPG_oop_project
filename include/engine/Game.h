#ifndef GAME_H
#define GAME_H
#include <iostream>
#include <memory>
#include <string>
#include "../character/Hero.h"
#include "../world/Dungeon.h"
#include "Dice.h"

// damage calculation functions; the fight picks one through a function pointer
int calcNormalDamage(int atk, int def);     // max(1, atk - def)
int calcCritDamage(int atk, int def);       // critical hit: the damage is doubled (minimum 1)
using DamageFunc = int(*)(int, int);

// Game has-a Hero and has-a Dungeon (composition). All console I/O goes through the streams
// it is given, so the whole game can be driven by a test.
class Game{

    private:
        enum class InputStatus { Ok, Invalid, Closed };

        Hero hero_;
        Dungeon dungeon_;
        int currentRoom_;
        int previousRoom_;
        int turnCount_;     // one turn = one valid menu selection (1-9), whatever its outcome
        bool running_;
        std::istream& in_;
        std::ostream& out_;
        std::unique_ptr<Dice> dice_;

        // input
        InputStatus readInt(int& value);            // Closed on end of input, Invalid on bad text
        InputStatus readMenuChoice(int& choice);    // Invalid also covers numbers outside 1-9
        bool introduceHero();                       // false if the input closed before a name was read
        void showMenu();

        // menu actions
        void dispatch(int choice);
        void lookAround();
        void moveHero();
        void fightCurrentMonster();
        void showInventory();
        void equipWeapon();
        void usePotion();
        void pickUpLoot();
        void showHeroStatus();

        // combat helpers (they work through Combatant references, so calls are dispatched virtually)
        int strike(const Combatant& attacker, Combatant& defender, DamageFunc damageFn);
        bool heroAttack(Monster& mon);              // false when the fight is over
        bool monsterAttack(Monster& mon, const std::string& verb, const std::string& ending);
        void collectMonsterLoot();
        void showVictory(const Monster& boss);
        void showGameOver();
        void closeInput();
    
    public:
        static constexpr int CRIT_CHANCE_PERCENT = 20;
        static constexpr int FLEE_CHANCE_PERCENT = 50;

        // dice == nullptr -> a RandomDice seeded from std::random_device
        explicit Game(std::istream& in = std::cin, std::ostream& out = std::cout,
                      std::unique_ptr<Dice> dice = nullptr);
        void run();

        // read-only view of the state (used by the tests)
        const Hero& hero() const;
        const Dungeon& dungeon() const;
        int currentRoom() const;
        int turnCount() const;
        bool isRunning() const;
};

#endif
