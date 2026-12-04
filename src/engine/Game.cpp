#include "../../include/engine/Game.h"
#include <limits>
#include <stdexcept>
#include <utility>

int calcNormalDamage(int atk, int def) {
    int dmg=atk-def;
    return (dmg<1)?1:dmg;
}

int calcCritDamage(int atk, int def) {
    int dmg=(atk-def)*2;
    return (dmg<1)?1:dmg;
}

Game::Game(std::istream& in, std::ostream& out, std::unique_ptr<Dice> dice)
    : hero_("Hero"),
      dungeon_(6),
      currentRoom_(0),
      previousRoom_(0),
      turnCount_(0),
      running_(true),
      in_(in),
      out_(out),
      dice_(dice ? std::move(dice) : std::make_unique<RandomDice>())
{
    dungeon_.buildDefault();
}

// ---------------------------------------------------------------- read-only state
const Hero& Game::hero() const { return hero_; }
const Dungeon& Game::dungeon() const { return dungeon_; }
int Game::currentRoom() const { return currentRoom_; }
int Game::turnCount() const { return turnCount_; }
bool Game::isRunning() const { return running_; }

// ---------------------------------------------------------------- input helpers
// Reads one integer. Bad text is discarded up to the end of the line (Invalid); end of input is
// reported as Closed so that no caller can loop forever on a dead stream.
Game::InputStatus Game::readInt(int& value) {
    in_ >> value;
    if (in_) {
        return InputStatus::Ok;
    }
    if (in_.eof()) {
        return InputStatus::Closed;
    }
    in_.clear();
    in_.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return InputStatus::Invalid;
}

Game::InputStatus Game::readMenuChoice(int& choice) {
    out_ << "Enter your choice: ";
    InputStatus status = readInt(choice);
    if (status == InputStatus::Ok && (choice < 1 || choice > 9)) {
        return InputStatus::Invalid;
    }
    return status;
}

void Game::closeInput() {
    out_ << "\nInput closed. Leaving the dungeon." << std::endl;
    running_ = false;
}

bool Game::introduceHero() {
    out_ << "So you have accepted my challenge...\n";
    out_ << "Enter your name to continue: ";
    std::string heroName;
    if (!(in_ >> heroName)) {
        closeInput();
        return false;
    }
    hero_.rename(heroName);     // renaming keeps the one Hero object (no temporary Hero is built)
    out_ << "Welcome " << hero_.name() << " to the Dungeon!" << std::endl;
    out_ << "You stand in " << dungeon_[currentRoom_].name()
         << "\nCurrent room: " << dungeon_[currentRoom_];
    return true;
}

void Game::showMenu() {
    out_ << "\n========================================\n"
         << "Options:\n"
         << "1. Look around\n"
         << "2. Move\n"
         << "3. Fight\n"
         << "4. Inventory\n"
         << "5. Equip weapon\n"
         << "6. Use potion\n"
         << "7. Pick up loot\n"
         << "8. Hero status\n"
         << "9. Quit\n"
         << "\n========================================\n";
}

// ---------------------------------------------------------------- main loop
void Game::run() {
    if (!introduceHero()) {
        return;
    }

    while (running_) {
        showMenu();

        int choice = 0;
        InputStatus status = readMenuChoice(choice);
        if (status == InputStatus::Closed) {
            closeInput();
            break;
        }
        if (status == InputStatus::Invalid) {
            out_ << "Invalid entry" << std::endl;
            continue;
        }

        ++turnCount_;
        out_ << "\n\n" << std::endl;
        try {
            dispatch(choice);
        } catch (const std::out_of_range& e) {
            // a recoverable bad selection: report it and return to the menu
            out_ << "Invalid selection: " << e.what() << std::endl;
        }
    }
}

void Game::dispatch(int choice) {
    switch (choice) {
        case 1: lookAround(); break;
        case 2: moveHero(); break;
        case 3: fightCurrentMonster(); break;
        case 4: showInventory(); break;
        case 5: equipWeapon(); break;
        case 6: usePotion(); break;
        case 7: pickUpLoot(); break;
        case 8: showHeroStatus(); break;
        case 9:
            out_ << "You have quit" << std::endl;
            running_ = false;
            break;
        default:
            break;      // readMenuChoice only lets 1-9 through
    }
}

// ---------------------------------------------------------------- simple actions
void Game::lookAround() {
    out_ << dungeon_[currentRoom_] << std::endl;
}

void Game::moveHero() {
    out_ << "\nTo move\n"
         << "North - enter 0\n"
         << "East - enter 1\n"
         << "South - enter 2\n"
         << "West - enter 3\n";
    while (true) {
        out_ << "Enter your choice: ";
        int dir;
        InputStatus status = readInt(dir);
        if (status == InputStatus::Closed) {
            closeInput();
            return;
        }
        if (status == InputStatus::Invalid || dir < 0 || dir > 3) {
            out_ << "Invalid input, out of bounds.\n";
            continue;
        }
        int nextRoom = dungeon_[currentRoom_].exit(dir);
        if (nextRoom == NO_EXIT) {
            out_ << "There is no exit in that direction.\nPlease choose a different direction.\n";
            continue;
        }
        previousRoom_ = currentRoom_;
        currentRoom_ = nextRoom;
        out_ << "\nYou moved to a new room!\n";
        out_ << dungeon_[currentRoom_] << std::endl;
        return;
    }
}

void Game::showInventory() {
    out_ << "--------Hero Inventory---------" << std::endl;
    out_ << hero_.getBag() << std::endl;
}

void Game::equipWeapon() {
    showInventory();
    out_ << "Enter slot number: ";
    int slot;
    InputStatus status = readInt(slot);
    if (status == InputStatus::Closed) {
        closeInput();
        return;
    }
    if (status == InputStatus::Invalid) {
        out_ << "Invalid entry" << std::endl;
        return;
    }
    if (hero_.equip(slot)) {
        // read the name from the equipped item: no need to copy the whole bag
        out_ << "Weapon wielded: " << hero_.equipped().getName() << std::endl;
    } else {
        out_ << "Slot out of bounds or item not a weapon." << std::endl;
    }
}

void Game::usePotion() {
    if (hero_.usePotion()) {
        out_ << "Potion used. Hero healed." << std::endl;
        out_ << "Updated HP: " << hero_.getStats().getHp() << "/" << hero_.getStats().getMaxHp() << std::endl;
    } else {
        out_ << "No potions available." << std::endl;
    }
}

void Game::pickUpLoot() {
    Room& room = dungeon_[currentRoom_];
    if (!room.hasLoot()) {
        out_ << "There is nothing to pick up." << std::endl;
        return;
    }
    // check the space first: a failed pickup must not use up the loot
    if (!hero_.canCarry()) {
        out_ << "Inventory is full. Cannot pick up more items." << std::endl;
        return;
    }
    Item lootItem = room.takeLoot();
    hero_.tryPickUp(lootItem);
    out_ << "You picked up: " << lootItem.getName() << "." << std::endl;
}

void Game::showHeroStatus() {
    out_ << "---------Hero Status---------" << std::endl;
    out_ << hero_ << std::endl;
}

// ---------------------------------------------------------------- combat
// One attack from any Combatant to any other. Because both parameters are base-class references,
// attackPower(), defencePower() and takeDamage() are resolved at run time for the real objects
// (Hero, Pishacha, Vritra, ...). The damage function arrives as a function pointer.
int Game::strike(const Combatant& attacker, Combatant& defender, DamageFunc damageFn) {
    int damage = damageFn(attacker.attackPower(), defender.defencePower());
    defender.takeDamage(damage);
    return damage;
}

// The monster hits the hero, then its ability may fire (virtual call). Returns false if the
// hero died, which also ends the game.
bool Game::monsterAttack(Monster& mon, const std::string& verb, const std::string& ending) {
    int damage = strike(mon, hero_, calcNormalDamage);
    out_ << mon.name() << " " << verb << " " << damage << " damage" << ending << std::endl;

    std::string abilityText = mon.afterAttack(hero_);
    if (!abilityText.empty()) {
        out_ << abilityText << std::endl;
    }

    if (!hero_.isAlive()) {
        showGameOver();
        running_ = false;
        return false;
    }
    return true;
}

// A defeated monster's loot goes straight into the bag when there is room. Otherwise it stays
// in the room and can be collected later with option 7.
void Game::collectMonsterLoot() {
    Room& room = dungeon_[currentRoom_];
    if (!room.hasLoot()) {
        return;
    }
    if (!hero_.canCarry()) {
        out_ << "Your bag is full, so the loot stays here. Make space, then choose 'Pick up loot'." << std::endl;
        return;
    }
    Item lootItem = room.takeLoot();
    hero_.tryPickUp(lootItem);
    out_ << "You collected: " << lootItem.getName() << "." << std::endl;
}

// returns false when the fight is over
bool Game::heroAttack(Monster& mon) {
    DamageFunc damageFn = calcNormalDamage;
    if (dice_->roll(CRIT_CHANCE_PERCENT)) {
        damageFn = calcCritDamage;
        out_ << "CRITICAL HIT!" << std::endl;
    }
    int heroDmg = strike(hero_, mon, damageFn);
    out_ << "You hit " << mon.name() << " for " << heroDmg << " damage." << std::endl;

    if (!mon.isAlive()) {
        out_ << "You defeated " << mon.name() << "!" << std::endl;
        mon.markDefeated();
        hero_.gainXP(mon.xpReward());
        collectMonsterLoot();

        if (mon.isFinalBoss()) {
            showVictory(mon);
            running_ = false;
        }
        return false;
    }
    return monsterAttack(mon, "struck back for", ".");
}

void Game::fightCurrentMonster() {
    Room& room = dungeon_[currentRoom_];
    if (!room.hasLiveMonster()) {
        out_ << "No monster in the room." << std::endl;
        return;
    }

    out_ << "-Fight Started-" << std::endl;
    Monster& mon = *room.monster();     // the room is non-const, so no const_cast is needed
    bool inCombat = true;
    while (inCombat && hero_.isAlive() && mon.isAlive()) {
        out_ << "Actions:\n"
             << "0 - Attack\n"
             << "1 - Heal\n"
             << "2 - Flee\n"
             << "Enter your action: ";
        int action;
        InputStatus status = readInt(action);
        if (status == InputStatus::Closed) {
            closeInput();
            return;
        }
        if (status == InputStatus::Invalid || action < 0 || action > 2) {
            out_ << "Input out of bounds." << std::endl;
            continue;
        }

        switch (action) {
            case 0:
                inCombat = heroAttack(mon);
                break;
            case 1:
                if (hero_.usePotion()) {
                    out_ << "Potion used. Current HP: " << hero_.getStats().getHp()
                         << "/" << hero_.getStats().getMaxHp() << std::endl;
                } else {
                    out_ << "No potions available." << std::endl;
                }
                inCombat = monsterAttack(mon, "attacked you for", " while you drank!");
                break;
            case 2:
                if (dice_->roll(FLEE_CHANCE_PERCENT)) {
                    out_ << "You successfully fled back to the previous room!" << std::endl;
                    currentRoom_ = previousRoom_;
                    inCombat = false;
                } else {
                    out_ << "Escape failed! " << mon.name() << " blocked your exit!" << std::endl;
                    inCombat = monsterAttack(mon, "hit you for", "!");
                }
                break;
        }
    }
}

void Game::showVictory(const Monster& boss) {
    out_ << "\n=========================================\n"
         << "  VICTORY! You defeated " << boss.name() << "!\n"
         << "  Turns taken: " << turnCount_ << "\n"
         << "  Monsters defeated: " << Monster::defeated() << "\n"
         << "=========================================" << std::endl;
}

void Game::showGameOver() {
    out_ << "\n=========================================\n"
         << "  GAME OVER! You perished in battle...\n"
         << "=========================================" << std::endl;
}
