# ⚔️ RealmForge: A Console Fantasy RPG in C++

A modular, text-based fantasy RPG developed in C++17, set in an Indian-mythology dungeon. The project demonstrates core Object-Oriented Programming (OOP) principles — encapsulation, dynamic memory management, operator overloading, composition, **inheritance, abstract classes and runtime polymorphism**, exceptions, static members and function pointers — inside a zero-dependency console game.

---

## Gameplay Overview

Explore a 6-room dungeon, starting at **Mahadwar, the Grand Gateway** and ending in **Vritra's Lair**. Collect loot, manage your inventory, level up, and fight the four monsters — **Pishacha, Vetala, Rakshasa and Vritra** — in round-based combat. Defeat the serpent-dragon **Vritra** to win and claim the *Swarna Mukut*.

### World Map Layout
```text
[0: Mahadwar] --- [1: Shastragar] --------- [2: Pishacha Gufa]
                        |
                  [3: Shmashan Ghat] --- [4: Rakshasa Chhavni] --- [5: Vritra's Lair]
```

### Rooms, Monsters and Loot

| # | Room | Monster (HP / Atk / Def / XP) | Loot |
|--:|---|---|---|
| 0 | Mahadwar, the Grand Gateway | — | Sanjivani Elixir (POTION, 30) |
| 1 | Shastragar, the Forgotten Armoury | — | Iron Khanda (WEAPON, 4) |
| 2 | Pishacha Gufa, the Flesh-Eater's Cave | **Pishacha** (20 / 5 / 1 / 30) | Sanjivani Elixir (POTION, 30) |
| 3 | Shmashan Ghat, the Cremation Ground | **Vetala** (30 / 7 / 2 / 45) | Amrit Kalash (POTION, 40) |
| 4 | Rakshasa Chhavni, the Demon Fortress | **Rakshasa** (45 / 9 / 3 / 70) | Amrit Kalash (POTION, 40) |
| 5 | Vritra's Lair | **Vritra** (60 / 11 / 5 / 200) | Swarna Mukut (WEAPON, 0) |

Hero start: level 1, 40 HP, base attack 6, defence 2, **Rusty Sword** (power 3) equipped, one **Healing Potion** (power 20) in a 10-slot bag.

### Menu
`1` Look around · `2` Move · `3` Fight · `4` Inventory · `5` Equip weapon · `6` Use potion · `7` Pick up loot · `8` Hero status · `9` Quit

### Key Mechanics
* **Levelling:** threshold is `level × 40 XP`; each level gives +10 max HP, +2 attack, +1 defence and a full heal. One reward can trigger several level-ups.
* **Combat:** damage is `max(1, attack − defence)`; the hero has a 20% critical chance (damage doubled, chosen through a function pointer); fleeing succeeds 50% of the time and returns you to the previous room; a failed flee lets the monster attack.
* **Loot:** a defeated monster's loot goes straight into your bag if there is space. If the bag is full it **stays in the room** — free a slot and use option 7. Loot can be collected only once.
* **Monster abilities (new in V2):** every 3rd attack a monster uses its own special ability — see `docs/V2_DESIGN_NOTES.md` (these are documented proposals pending owner approval).
* **Turns:** one turn = one valid menu selection (1–9), regardless of what it does.
* **Input:** invalid text never crashes the game, and closing the input (EOF / Ctrl-D) ends it cleanly.

---

## Architecture

```text
              Combatant (abstract, virtual destructor)
                 /       \
              Hero       Monster ──── has-a Stats, loot Item
                           |
        +------------+-----+------+-----------+
     Pishacha      Vetala      Rakshasa     Vritra
```

Composition is unchanged: `Hero` has `Stats`, `Inventory` and an equipped `Item`; `Monster` has `Stats` and loot; `Room` owns its monster; `Dungeon` owns an array of `Room`; `Game` has a `Hero` and a `Dungeon`.

**Runtime polymorphism in combat:** `Game::strike(const Combatant& attacker, Combatant& defender, DamageFunc)` is used for *both* the hero's and the monsters' attacks; `attackPower()`, `defencePower()` and `takeDamage()` are resolved at run time. After each monster attack, `Monster::afterAttack()` calls the virtual `specialAbility()`, so each named monster runs its own override. Victory is detected through the virtual `Monster::isFinalBoss()` (only `Vritra` overrides it) — no code branches on monster names.

### OOP Concept Mapping

| Concept | Where |
| :--- | :--- |
| Abstract class, pure virtual functions, virtual destructor | `Combatant` — `include/entities/Combatant.h` |
| Public inheritance + `override` | `Hero` (`character/Hero.*`), `Monster` (`world/Monster.*`), `Pishacha`/`Vetala`/`Rakshasa`/`Vritra` (`world/*.h`) |
| Virtual functions / dynamic binding | `Game::strike`, `Monster::specialAbility`, `Monster::isFinalBoss` (`engine/Game.cpp`, `world/Monster.cpp`) |
| Polymorphic ownership, no slicing (RAII) | `Room::roomMonster` is `std::unique_ptr<Monster>`; `Room` is move-only |
| Template-method style hook | `Monster::afterAttack` (non-virtual) → `specialAbility` (virtual) |
| Abstract interface with two implementations | `Dice` / `RandomDice` (`engine/Dice.*`, `std::mt19937`) |
| Exceptions | see table below |
| Dynamic array, Rule of Three, deep copy, strong exception safety | `Inventory` (raw `Item*`; allocate-then-commit assignment) |
| Dynamic room array, disabled copying | `Dungeon` |
| Operator overloading | `Item`, `Inventory` (`+=`, `[]`, `==`, `!=`, `<<`, `>>`), `Stats` (`++` pre/post, `+=`, `==`, `<<`), `Hero`, `Monster`, `Room` (`<<`) |
| Static members | `Item::itemCount`, `Hero::count` (live Heroes), `Monster::defeatedCount` |
| `this`, chaining, const-correctness | `Room::setExit`, `Hero::pickUp/heal/gainXP/rename`; const getters throughout |
| Function pointers | `DamageFunc` — `calcNormalDamage` / `calcCritDamage` |

### Exception policy

| Exception | Thrown for |
| :--- | :--- |
| `std::invalid_argument` | invalid `Item`, `Stats`, `Monster`, `Hero` (empty name), `Inventory` capacity, `Dungeon` size, bad exit direction, negative damage/heal/XP, null monster |
| `std::out_of_range` | invalid `Inventory` index, invalid room number, invalid `connectRooms` destination |
| `std::logic_error` | `Dungeon::buildDefault()` on a dungeon with fewer than 6 rooms |

Ordinary game outcomes are **not** exceptions: full bag, no potion, non-weapon equip, blocked exit, failed flee all return `false`/messages. `Game::run()` catches `std::out_of_range` per menu action and returns to the menu; `main()` has a top-level `catch (const std::exception&)`.

---

## Project Structure

```text
.
├── include/
│   ├── character/   Hero.h, Stats.h
│   ├── engine/      Game.h, Dice.h
│   ├── entities/    Combatant.h
│   ├── inventory_items/  Inventory.h, Item.h
│   └── world/       Dungeon.h, Monster.h, Room.h, Pishacha.h, Vetala.h, Rakshasa.h, Vritra.h
├── src/             matching .cpp files, plus main.cpp
├── tests/           test_main.cpp (no external framework)
├── docs/            V2_DESIGN_NOTES.md
├── Makefile
└── readme.md
```

---

## Building & Running

Requires any C++17 compiler (tested with g++ 13).

```bash
make            # builds ./realmforge with -std=c++17 -Wall -Wextra -Wpedantic
./realmforge    # play
make test       # builds and runs the test suite
make clean
```

Without `make`:
```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/character/*.cpp src/engine/*.cpp src/inventory_items/*.cpp src/world/*.cpp -o realmforge
```

---
Enjoy playing!
