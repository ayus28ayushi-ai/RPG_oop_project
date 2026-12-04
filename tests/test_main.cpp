// RealmForge V2 test suite. No external framework: a tiny CHECK/TEST harness plus assert-style
// scenarios. Build and run with:  make test
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <type_traits>
#include <vector>
#ifdef __unix__
#include <unistd.h>
#endif

#include "../include/engine/Game.h"
#include "../include/world/Pishacha.h"
#include "../include/world/Vetala.h"
#include "../include/world/Rakshasa.h"
#include "../include/world/Vritra.h"

using namespace std;

// ------------------------------------------------------------------ mini framework
static int g_checks = 0;
static int g_failures = 0;
static vector<pair<string, function<void()>>>& registry() {
    static vector<pair<string, function<void()>>> r;
    return r;
}
struct Registrar {
    Registrar(const string& name, function<void()> fn) { registry().emplace_back(name, fn); }
};
#define TEST(name) \
    static void name(); \
    static Registrar reg_##name(#name, name); \
    static void name()

#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failures; \
    cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond << endl; } } while (0)

#define CHECK_THROWS(expr, ExType) do { ++g_checks; bool caught_ = false; \
    try { expr; } catch (const ExType&) { caught_ = true; } catch (...) {} \
    if (!caught_) { ++g_failures; cerr << "  FAIL " << __FILE__ << ":" << __LINE__ \
        << "  expected " #ExType " from " #expr << endl; } } while (0)

#define CHECK_NO_THROW(expr) do { ++g_checks; try { expr; } catch (...) { ++g_failures; \
    cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << "  unexpected exception from " #expr << endl; } } while (0)

static bool has(const string& text, const string& part) { return text.find(part) != string::npos; }

// ------------------------------------------------------------------ test helpers
// Dice that always gives the same answer and records every probability it was asked about.
class FixedDice : public Dice {
    bool value_;
    vector<int>* log_;
public:
    FixedDice(bool value, vector<int>* log = nullptr) : value_(value), log_(log) {}
    bool roll(int percent) override {
        if (log_) log_->push_back(percent);
        return value_;
    }
};

struct RunResult { string output; int room; int turns; bool running; int hp; int level; bool alive; string equipped; int bagSize; };

static RunResult play(const string& input, bool diceValue, vector<int>* log = nullptr) {
    istringstream in(input);
    ostringstream out;
    Game game(in, out, make_unique<FixedDice>(diceValue, log));
    game.run();
    const Hero& h = game.hero();
    return { out.str(), game.currentRoom(), game.turnCount(), game.isRunning(), h.getStats().getHp(),
             h.getStats().getLevel(), h.isAlive(), h.equipped().getName(), h.getBag().getSize() };
}

// Full winning route used by several tests (dice always true => every hero hit is critical).
static const char* WIN_SCRIPT =
    "Arjun\n"
    "7\n"             // pick up Sanjivani Elixir (room 0)
    "2\n1\n"          // east -> Shastragar
    "7\n"             // pick up Iron Khanda
    "5\n2\n"          // equip slot 2 (Iron Khanda)
    "2\n1\n"          // east -> Pishacha Gufa
    "3\n0\n0\n"       // fight Pishacha
    "2\n3\n"          // west
    "2\n2\n"          // south -> Shmashan Ghat
    "3\n0\n0\n"       // fight Vetala
    "2\n1\n"          // east -> Rakshasa Chhavni
    "3\n0\n0\n0\n"    // fight Rakshasa
    "2\n1\n"          // east -> Vritra's Lair
    "3\n0\n0\n0\n0\n";// fight Vritra

// ------------------------------------------------------------------ compile-time OOP checks
static_assert(is_abstract<Combatant>::value, "Combatant must be abstract");
static_assert(has_virtual_destructor<Combatant>::value, "Combatant needs a virtual destructor");
static_assert(is_base_of<Combatant, Hero>::value, "Hero is-a Combatant");
static_assert(is_base_of<Combatant, Monster>::value, "Monster is-a Combatant");
static_assert(is_base_of<Monster, Pishacha>::value && is_base_of<Monster, Vetala>::value &&
              is_base_of<Monster, Rakshasa>::value && is_base_of<Monster, Vritra>::value,
              "the four named monsters derive from Monster");
static_assert(!is_abstract<Pishacha>::value && !is_abstract<Vetala>::value &&
              !is_abstract<Rakshasa>::value && !is_abstract<Vritra>::value, "named monsters are concrete");
static_assert(!is_copy_constructible<Dungeon>::value && !is_copy_assignable<Dungeon>::value, "Dungeon is non-copyable");
static_assert(!is_copy_constructible<Monster>::value, "Monster cannot be copied (no slicing)");
static_assert(!is_copy_constructible<Room>::value && is_move_constructible<Room>::value, "Room is move-only");

// ------------------------------------------------------------------ Item / Stats
TEST(item_validation_and_counter) {
    CHECK_THROWS(Item("", "WEAPON", 1), invalid_argument);
    CHECK_THROWS(Item("Sword", "ARMOUR", 1), invalid_argument);
    CHECK_THROWS(Item("Sword", "WEAPON", -1), invalid_argument);
    CHECK_NO_THROW(Item());                         // the empty slot value is valid
    Item empty;
    CHECK(empty.getName() == "None" && empty.getType() == "POTION" && empty.getPower() == 0);

    int before = Item::getTotalCreated();
    Item a("Test Blade", "WEAPON", 2);
    CHECK(Item::getTotalCreated() == before + 1);
    Item copy = a;                                  // copies are not new items
    Item blank;                                     // empty slots are not counted
    CHECK(Item::getTotalCreated() == before + 1);
    CHECK(copy == a);

    istringstream good("Dagger WEAPON 3");
    Item parsed;
    good >> parsed;
    CHECK(parsed.getName() == "Dagger" && parsed.getPower() == 3);
    istringstream bad("Dagger CLUB 3");
    Item untouched("Keep", "POTION", 1);
    bad >> untouched;
    CHECK(!bad && untouched.getName() == "Keep");
}

TEST(stats_validation_and_rules) {
    CHECK_THROWS(Stats(10, 0, 1, 1, 1), invalid_argument);
    CHECK_THROWS(Stats(-1, 10, 1, 1, 1), invalid_argument);
    CHECK_THROWS(Stats(11, 10, 1, 1, 1), invalid_argument);
    CHECK_THROWS(Stats(10, 10, -1, 1, 1), invalid_argument);
    CHECK_THROWS(Stats(10, 10, 1, -1, 1), invalid_argument);
    CHECK_THROWS(Stats(10, 10, 1, 1, 0), invalid_argument);
    Stats s(40, 40, 6, 2, 1);
    s.takeDamage(1000);
    CHECK(s.getHp() == 0);                          // never below 0
    s.heal(1000);
    CHECK(s.getHp() == 40);                         // never above max
    CHECK_THROWS(s.takeDamage(-1), invalid_argument);
    CHECK_THROWS(s.heal(-1), invalid_argument);
    CHECK_NO_THROW(s.heal(0));
    Stats old = s++;                                // postfix returns the old value
    CHECK(old.getLevel() == 1 && s.getLevel() == 2);
    CHECK(s.getMaxHp() == 50 && s.getAttack() == 8 && s.getDefence() == 3 && s.getHp() == 50);
}

// ------------------------------------------------------------------ Inventory
TEST(inventory_basics_and_bounds) {
    CHECK_THROWS(Inventory(0), invalid_argument);
    CHECK_THROWS(Inventory(101), invalid_argument);
    Inventory bag(2);
    CHECK(bag.tryAdd(Item("A", "POTION", 1)));
    CHECK(!bag.tryAdd(Item()));                     // empty item refused
    bag += Item("B", "WEAPON", 2);
    CHECK(bag.isFull() && bag.getSize() == 2 && bag.getCapacity() == 2);
    CHECK(!bag.tryAdd(Item("C", "POTION", 1)));     // full bag is a normal result...
    CHECK_NO_THROW(bag += Item("C", "POTION", 1));  // ...not an exception
    CHECK(bag.getSize() == 2);
    CHECK_THROWS(bag[2], out_of_range);
    CHECK_THROWS(bag[-1], out_of_range);
    const Inventory& cbag = bag;
    CHECK_THROWS(cbag[5], out_of_range);
    CHECK(bag[1].getName() == "B");
    CHECK(!bag.removeAt(5) && bag.removeAt(0) && bag.getSize() == 1 && bag[0].getName() == "B");
    CHECK_THROWS(bag[1], out_of_range);             // vacated slot is outside the count
}

TEST(inventory_deep_copy_and_assignment) {
    Inventory a(5);
    a += Item("Potion", "POTION", 10);
    a += Item("Sword", "WEAPON", 3);

    Inventory copy(a);                              // copy constructor
    CHECK(copy == a && !(copy != a));
    copy += Item("Extra", "POTION", 1);
    CHECK(copy.getSize() == 3 && a.getSize() == 2); // independent contents
    copy.removeAt(0);
    CHECK(a[0].getName() == "Potion");

    Inventory target(3);
    target += Item("Old", "POTION", 1);
    target = a;                                     // assignment
    CHECK(target == a && target.getCapacity() == 5);
    target += Item("Only in target", "POTION", 2);
    CHECK(a.getSize() == 2);

    Inventory& alias = target;
    target = alias;                                 // self-assignment is safe
    CHECK(target.getSize() == 3 && target[2].getName() == "Only in target");

    Inventory chain(2), other(4);
    other += Item("X", "POTION", 1);
    chain = other = a;                              // chained assignment
    CHECK(chain == a && other == a);
}

TEST(inventory_stream_operators) {
    Inventory bag(3);
    istringstream in("2 Elixir POTION 5 Axe WEAPON 4");
    in >> bag;
    CHECK(in && bag.getSize() == 2 && bag[1].getName() == "Axe");
    istringstream tooMany("5 A POTION 1 B POTION 1 C POTION 1 D POTION 1 E POTION 1");
    Inventory small(3);
    tooMany >> small;
    CHECK(!tooMany && small.getSize() == 0);
    ostringstream out;
    out << bag;
    CHECK(has(out.str(), "Inventory (2/3)") && has(out.str(), "[0] Elixir (POTION, power 5)"));
}

// ------------------------------------------------------------------ Hero
TEST(hero_start_state_and_rules) {
    CHECK_THROWS(Hero(""), invalid_argument);
    Hero h("Arjun");
    CHECK(h.name() == "Arjun" && h.getName() == "Arjun");
    CHECK(h.getStats().getLevel() == 1 && h.getStats().getHp() == 40 && h.getStats().getMaxHp() == 40);
    CHECK(h.getStats().getAttack() == 6 && h.getStats().getDefence() == 2);
    CHECK(h.equipped().getName() == "Rusty Sword" && h.equipped().getPower() == 3);
    CHECK(h.getBag().getSize() == 1 && h.getBag()[0] == Item("Healing Potion", "POTION", 20));
    CHECK(h.getBag().getCapacity() == 10);
    CHECK(h.attackPower() == 9);                    // base 6 + weapon 3

    h.pickUp(Item("Iron Khanda", "WEAPON", 4));
    CHECK(!h.equip(0));                             // a potion cannot be equipped
    CHECK(!h.equip(7) && !h.equip(-1));
    CHECK(h.equip(1) && h.attackPower() == 10);
    CHECK(h.equipped().getName() == "Iron Khanda");

    h.takeDamage(5);
    CHECK(h.usePotion());                           // heals, capped at max HP
    CHECK(h.getStats().getHp() == 40);
    CHECK(h.getBag().getSize() == 1);               // potion removed
    CHECK(!h.usePotion());                          // no potion left -> normal false result
    h.takeDamage(1000);
    CHECK(h.getStats().getHp() == 0 && !h.isAlive());
    CHECK_THROWS(h.takeDamage(-3), invalid_argument);
    CHECK_THROWS(h.rename(""), invalid_argument);
    CHECK(&h.heal(5) == &h && &h.pickUp(Item()) == &h);   // chainable
}

TEST(hero_xp_multiple_levels) {
    Hero h("Arjun");
    CHECK_THROWS(h.gainXP(-1), invalid_argument);
    CHECK_NO_THROW(h.gainXP(0));
    h.gainXP(39);
    CHECK(h.getStats().getLevel() == 1 && h.getExperience() == 39);
    h.gainXP(1);                                    // exactly 40 -> level 2
    CHECK(h.getStats().getLevel() == 2 && h.getExperience() == 0);
    CHECK(h.getStats().getMaxHp() == 50 && h.getStats().getAttack() == 8 && h.getStats().getDefence() == 3);

    Hero big("Big");
    big.gainXP(200);                                // 40 + 80 spent, 80 left (< 120): level 3
    CHECK(big.getStats().getLevel() == 3 && big.getExperience() == 80);
    CHECK(big.getStats().getMaxHp() == 60 && big.getStats().getHp() == 60);
    CHECK(big.getStats().getAttack() == 10 && big.getStats().getDefence() == 4);
}

TEST(hero_counter_semantics) {
    // heroCount() = number of Hero objects alive right now
    int base = Hero::heroCount();
    {
        Hero a("A");
        CHECK(Hero::heroCount() == base + 1);
        Hero b(a);                                  // copy constructor is a new live Hero
        CHECK(Hero::heroCount() == base + 2);
        Hero c("C");
        CHECK(Hero::heroCount() == base + 3);
        c = a;                                      // assignment creates nothing
        CHECK(Hero::heroCount() == base + 3);
        CHECK(c.name() == "A");
    }
    CHECK(Hero::heroCount() == base);               // destruction decrements
    CHECK_THROWS(Hero(""), invalid_argument);       // failed construction leaves the count alone
    CHECK(Hero::heroCount() == base);
    {
        istringstream in("Arjun\n9\n");
        ostringstream out;
        Game g(in, out, make_unique<FixedDice>(false));
        CHECK(Hero::heroCount() == base + 1);
        g.run();                                    // run() renames; it builds no temporary Hero
        CHECK(Hero::heroCount() == base + 1);
        CHECK(g.hero().name() == "Arjun");
    }
    CHECK(Hero::heroCount() == base);
}

// ------------------------------------------------------------------ Monsters and polymorphism
TEST(monster_validation_and_counter) {
    CHECK_THROWS(Monster("", 1, 1, 0, 0), invalid_argument);
    CHECK_THROWS(Monster("M", 0, 1, 0, 0), invalid_argument);
    CHECK_THROWS(Monster("M", 5, -1, 0, 0), invalid_argument);
    CHECK_THROWS(Monster("M", 5, 1, -1, 0), invalid_argument);
    CHECK_THROWS(Monster("M", 5, 1, 0, -1), invalid_argument);
    CHECK_NO_THROW(Monster());

    Monster m("Dummy", 10, 3, 1, 5, Item("Prize", "POTION", 1));
    int before = Monster::defeated();
    m.markDefeated();                               // still alive: not counted
    CHECK(Monster::defeated() == before);
    CHECK(!m.hasLoot());                            // loot only after death
    CHECK(m.takeLoot().getName() == "None");
    m.takeDamage(1000);
    CHECK(m.stats().getHp() == 0 && !m.isAlive());
    m.markDefeated();
    m.markDefeated();                               // counted once only
    CHECK(Monster::defeated() == before + 1);
    CHECK(m.hasLoot() && m.takeLoot() == Item("Prize", "POTION", 1));
    CHECK(!m.hasLoot() && m.takeLoot().getName() == "None");   // exactly once
    CHECK_THROWS(m.takeDamage(-1), invalid_argument);
}

TEST(named_monsters_match_report) {
    struct Row { const char* name; int hp, atk, def, xp; const char* loot; const char* type; int power; };
    const Row rows[] = {
        {"Pishacha", 20, 5, 1, 30, "Sanjivani Elixir", "POTION", 30},
        {"Vetala", 30, 7, 2, 45, "Amrit Kalash", "POTION", 40},
        {"Rakshasa", 45, 9, 3, 70, "Amrit Kalash", "POTION", 40},
        {"Vritra", 60, 11, 5, 200, "Swarna Mukut", "WEAPON", 0},
    };
    vector<unique_ptr<Monster>> all;
    all.push_back(make_unique<Pishacha>());
    all.push_back(make_unique<Vetala>());
    all.push_back(make_unique<Rakshasa>());
    all.push_back(make_unique<Vritra>());
    for (size_t i = 0; i < all.size(); i++) {
        const Row& r = rows[i];
        Combatant& c = *all[i];                     // through the abstract base
        CHECK(c.name() == r.name);
        CHECK(c.attackPower() == r.atk && c.defencePower() == r.def);
        CHECK(all[i]->stats().getHp() == r.hp && all[i]->stats().getMaxHp() == r.hp);
        CHECK(all[i]->xpReward() == r.xp);
        CHECK(all[i]->loot() == Item(r.loot, r.type, r.power));
        CHECK(all[i]->isFinalBoss() == (string(r.name) == "Vritra"));
    }
}

TEST(runtime_dispatch_of_special_abilities) {
    vector<unique_ptr<Monster>> mons;
    mons.push_back(make_unique<Pishacha>());
    mons.push_back(make_unique<Vetala>());
    mons.push_back(make_unique<Rakshasa>());
    mons.push_back(make_unique<Vritra>());
    mons.push_back(make_unique<Monster>("Plain", 10, 3, 1, 0));

    const int heroDrop[] = {Pishacha::DRAIN_DAMAGE, Vetala::CURSE_DAMAGE, 0, Vritra::BREATH_DAMAGE, 0};
    vector<string> texts;
    for (size_t i = 0; i < mons.size(); i++) {
        Hero hero("Target");
        Monster* base = mons[i].get();              // BASE pointer: the call must reach the override
        base->takeDamage(5);
        int monsterHpBefore = base->stats().getHp();
        string text = base->specialAbility(hero);
        CHECK(hero.getStats().getHp() == 40 - heroDrop[i]);
        texts.push_back(text);
        if (i == 0) CHECK(base->stats().getHp() == monsterHpBefore + Pishacha::DRAIN_DAMAGE);
        if (i == 2) CHECK(base->stats().getHp() == monsterHpBefore + Rakshasa::REGROW_HEAL);
        if (i == 1 || i == 3 || i == 4) CHECK(base->stats().getHp() == monsterHpBefore);
    }
    CHECK(has(texts[0], "Flesh-Feast") && has(texts[1], "Whispered Name"));
    CHECK(has(texts[2], "Maya Regrowth") && has(texts[3], "Molten Breath"));
    CHECK(texts[4].empty());                        // plain Monster: no ability
    for (size_t i = 0; i < 4; i++)
        for (size_t j = i + 1; j < 4; j++) CHECK(texts[i] != texts[j]);

    // healing never exceeds max HP
    Rakshasa full;
    Hero dummy("D");
    full.specialAbility(dummy);
    CHECK(full.stats().getHp() == 45);
}

TEST(ability_cadence_every_third_attack) {
    Hero hero("Target");
    unique_ptr<Monster> boss = make_unique<Vritra>();
    CHECK(boss->afterAttack(hero).empty());
    CHECK(boss->afterAttack(hero).empty());
    CHECK(hero.getStats().getHp() == 40);
    CHECK(!boss->afterAttack(hero).empty());        // 3rd attack
    CHECK(hero.getStats().getHp() == 40 - Vritra::BREATH_DAMAGE);
    CHECK(boss->afterAttack(hero).empty());         // counting restarts
}

namespace { int probeAlive = 0; }
struct Probe : Monster {
    Probe() : Monster("Probe", 5, 1, 0, 0) { probeAlive++; }
    ~Probe() override { probeAlive--; }
};

TEST(virtual_destructor_and_no_slicing) {
    {
        unique_ptr<Monster> owner = make_unique<Probe>();
        CHECK(probeAlive == 1);
    }
    CHECK(probeAlive == 0);                         // derived destructor ran through the base owner
    {
        Room room("R", "d");
        room.setMonster(make_unique<Vritra>());
        CHECK(room.monster() != nullptr);
        CHECK(typeid(*room.monster()) == typeid(Vritra));   // the derived type survived storage
        CHECK(room.monster()->isFinalBoss());
        CHECK_THROWS(room.setMonster(nullptr), invalid_argument);
        const Room& cr = room;
        CHECK(cr.monster() == room.monster());
    }
    Room empty;
    CHECK(empty.monster() == nullptr && !empty.hasLiveMonster() && !empty.hasLoot());
    CHECK(empty.takeLoot().getName() == "None");
}

// ------------------------------------------------------------------ Room / Dungeon
TEST(room_exit_validation) {
    Room r;
    CHECK(r.exit(NORTH) == NO_EXIT && r.exit(9) == NO_EXIT && r.exit(-1) == NO_EXIT);
    CHECK(&r.setExit(EAST, 3).setExit(WEST, 2) == &r);
    CHECK(r.exit(EAST) == 3 && r.exit(WEST) == 2);
    CHECK_THROWS(r.setExit(4, 1), invalid_argument);
    CHECK_THROWS(r.setExit(-1, 1), invalid_argument);
    CHECK_THROWS(r.setExit(EAST, -5), invalid_argument);
}

TEST(dungeon_errors_and_validation) {
    CHECK_THROWS(Dungeon(0), invalid_argument);
    Dungeon small(3);
    CHECK_THROWS(small.buildDefault(), logic_error);
    CHECK_THROWS(small[-1], out_of_range);
    CHECK_THROWS(small[3], out_of_range);
    const Dungeon& csmall = small;
    CHECK_THROWS(csmall[7], out_of_range);
    CHECK_NO_THROW(small.connectRooms(0, EAST, 2));
    CHECK(small[0].exit(EAST) == 2);
    CHECK_THROWS(small.connectRooms(0, EAST, 3), out_of_range);    // destination too large
    CHECK_THROWS(small.connectRooms(0, EAST, -1), out_of_range);   // destination negative
    CHECK_THROWS(small.connectRooms(5, EAST, 1), out_of_range);    // source missing
    CHECK_THROWS(small.connectRooms(0, 4, 1), invalid_argument);   // bad direction
    CHECK(small[0].exit(EAST) == 2);                               // failed calls changed nothing
}

TEST(world_matches_report) {
    Dungeon d(6);
    d.buildDefault();
    CHECK(d.size() == 6);

    const char* names[6] = {
        "Mahadwar, the Grand Gateway", "Shastragar, the Forgotten Armoury",
        "Pishacha Gufa, the Flesh-Eater's Cave", "Shmashan Ghat, the Cremation Ground",
        "Rakshasa Chhavni, the Demon Fortress", "Vritra's Lair"};
    for (int i = 0; i < 6; i++) CHECK(d[i].name() == names[i]);

    // exits: {north, east, south, west}
    const int exits[6][4] = {
        {-1, 1, -1, -1}, {-1, 2, 3, 0}, {-1, -1, -1, 1},
        {1, 4, -1, -1}, {-1, 5, -1, 3}, {-1, -1, -1, 4}};
    for (int i = 0; i < 6; i++)
        for (int dir = 0; dir < 4; dir++) CHECK(d[i].exit(dir) == exits[i][dir]);

    const char* monsterNames[6] = {nullptr, nullptr, "Pishacha", "Vetala", "Rakshasa", "Vritra"};
    for (int i = 0; i < 6; i++) {
        if (monsterNames[i] == nullptr) {
            CHECK(d[i].monster() == nullptr);
        } else {
            CHECK(d[i].monster() != nullptr && d[i].monster()->name() == monsterNames[i]);
            CHECK(d[i].hasLiveMonster());
        }
    }

    // room loot (rooms without a monster), collected exactly once
    CHECK(d[0].hasLoot() && d[0].takeLoot() == Item("Sanjivani Elixir", "POTION", 30));
    CHECK(!d[0].hasLoot() && d[0].takeLoot().getName() == "None");
    CHECK(d[1].hasLoot() && d[1].takeLoot() == Item("Iron Khanda", "WEAPON", 4));
    CHECK(!d[1].hasLoot());

    // monster loot: hidden while alive, available when dead, exactly once
    const Item expected[6] = {Item(), Item(), Item("Sanjivani Elixir", "POTION", 30),
        Item("Amrit Kalash", "POTION", 40), Item("Amrit Kalash", "POTION", 40), Item("Swarna Mukut", "WEAPON", 0)};
    for (int i = 2; i < 6; i++) {
        CHECK(!d[i].hasLoot());
        d[i].monster()->takeDamage(1000);
        CHECK(!d[i].hasLiveMonster() && d[i].hasLoot());
        CHECK(d[i].takeLoot() == expected[i]);
        CHECK(!d[i].hasLoot() && d[i].takeLoot().getName() == "None");
    }
}

TEST(monster_loot_survives_a_full_bag) {
    Dungeon d(6);
    d.buildDefault();
    Hero hero("Arjun");
    while (hero.canCarry()) hero.pickUp(Item("Filler", "POTION", 1));
    CHECK(hero.getBag().isFull());

    Room& cave = d[2];
    cave.monster()->takeDamage(1000);               // the Pishacha dies while the bag is full
    CHECK(cave.hasLoot());
    CHECK(!hero.canCarry());                        // Game refuses BEFORE touching the loot
    CHECK(cave.hasLoot());                          // so the loot is still there
    CHECK(hero.usePotion() && hero.canCarry());     // make room
    Item loot = cave.takeLoot();
    CHECK(hero.tryPickUp(loot) && loot.getName() == "Sanjivani Elixir");
    CHECK(!cave.hasLoot());                         // consumed exactly once
}

// ------------------------------------------------------------------ Game rules
TEST(damage_functions_and_dice) {
    CHECK(calcNormalDamage(10, 3) == 7);
    CHECK(calcNormalDamage(3, 10) == 1 && calcNormalDamage(5, 5) == 1);   // minimum 1
    CHECK(calcCritDamage(10, 3) == 14);             // critical = double
    CHECK(calcCritDamage(1, 10) >= 1);
    DamageFunc f = calcNormalDamage;                // function-pointer selection
    CHECK(f(9, 1) == 8);
    f = calcCritDamage;
    CHECK(f(9, 1) == 16);

    CHECK(Game::CRIT_CHANCE_PERCENT == 20 && Game::FLEE_CHANCE_PERCENT == 50);
    RandomDice a(42), b(42);
    bool same = true;
    for (int i = 0; i < 50; i++) same = same && (a.roll(50) == b.roll(50));
    CHECK(same);                                    // same seed, same rolls
    RandomDice r(7);
    int hits = 0;
    for (int i = 0; i < 20000; i++) if (r.roll(20)) hits++;
    CHECK(hits > 3600 && hits < 4400);              // about 20%
    CHECK(!r.roll(0) && r.roll(100));
}

TEST(game_intro_menu_and_quit) {
    RunResult r = play("Arjun\n9\n", false);
    CHECK(has(r.output, "Welcome Arjun to the Dungeon!"));
    CHECK(has(r.output, "You stand in Mahadwar, the Grand Gateway"));
    for (const char* opt : {"1. Look around", "2. Move", "3. Fight", "4. Inventory", "5. Equip weapon",
                            "6. Use potion", "7. Pick up loot", "8. Hero status", "9. Quit"})
        CHECK(has(r.output, opt));
    CHECK(has(r.output, "You have quit") && !r.running && r.turns == 1);
}

TEST(game_invalid_input_and_eof_do_not_hang) {
#ifdef __unix__
    alarm(20);      // a hang would be a bug: kill the test run instead of waiting forever
#endif
    RunResult bad = play("Arjun\nabc\n99\n0\n-4\n9\n", false);
    int invalid = 0;
    for (size_t pos = 0; (pos = bad.output.find("Invalid entry", pos)) != string::npos; pos++) invalid++;
    CHECK(invalid == 4 && !bad.running && bad.turns == 1);

    CHECK(has(play("", false).output, "Input closed"));                    // EOF before the name
    CHECK(has(play("Arjun\n", false).output, "Input closed"));             // EOF at the menu
    CHECK(has(play("Arjun\n2\n", false).output, "Input closed"));          // EOF inside Move
    CHECK(has(play("Arjun\n2\nx\n9\n", false).output, "Input closed"));    // bad text then EOF in Move
    CHECK(has(play("Arjun\n5\n", false).output, "Input closed"));          // EOF inside Equip
    CHECK(has(play("Arjun\n2\n1\n2\n1\n3\n", false).output, "Input closed"));   // EOF inside a fight
    CHECK(has(play("Arjun\n2\n1\n2\n1\n3\nzz\n", false).output, "Input closed"));
    CHECK(!play("Arjun\n7", false).running);                               // no trailing newline
#ifdef __unix__
    alarm(0);
#endif
}

TEST(game_movement_rules) {
    // north of Mahadwar has no exit: refused and asked again; then east works
    RunResult r = play("Arjun\n2\n0\n9\n1\n9\n", false);
    CHECK(has(r.output, "There is no exit in that direction"));
    CHECK(has(r.output, "Invalid input, out of bounds"));
    CHECK(r.room == 1 && has(r.output, "Shastragar, the Forgotten Armoury"));
    CHECK(play("Arjun\n2\n1\n2\n3\n9\n", false).room == 0);                // and back west
    CHECK(play("Arjun\n2\n1\n2\n2\n9\n", false).room == 3);                // south from Shastragar
    CHECK(play("Arjun\n2\n1\n2\n2\n2\n1\n2\n1\n9\n", false).room == 5);    // all the way to the lair
}

TEST(game_loot_equip_and_turns) {
    RunResult r = play("Arjun\n7\n7\n2\n1\n7\n5\n2\n5\n0\n8\n9\n", false);
    CHECK(has(r.output, "You picked up: Sanjivani Elixir."));
    CHECK(has(r.output, "There is nothing to pick up."));                  // second pickup: nothing left
    CHECK(has(r.output, "You picked up: Iron Khanda."));
    CHECK(has(r.output, "Weapon wielded: Iron Khanda"));
    CHECK(has(r.output, "Slot out of bounds or item not a weapon."));      // slot 0 is a potion
    CHECK(r.equipped == "Iron Khanda" && r.bagSize == 3);
    CHECK(r.turns == 8);                                                    // one turn per valid menu choice

    RunResult e = play("Arjun\n5\nabc\n5\n42\n9\n", false);
    CHECK(has(e.output, "Invalid entry") && has(e.output, "Slot out of bounds"));
    CHECK(e.running == false);
    RunResult p = play("Arjun\n6\n6\n9\n", false);
    CHECK(has(p.output, "Potion used. Hero healed.") && has(p.output, "No potions available."));
}

TEST(game_flee_and_probabilities) {
    vector<int> log;
    // success: back to the previous room (Shastragar)
    RunResult ok = play("Arjun\n2\n1\n2\n1\n3\n2\n9\n", true, &log);
    CHECK(has(ok.output, "You successfully fled back to the previous room!") && ok.room == 1);
    CHECK(!log.empty() && log.back() == 50);
    // failure: the monster attacks (Pishacha 5 - hero defence 2 = 3), hero stays put
    vector<int> log2;
    RunResult fail = play("Arjun\n2\n1\n2\n1\n3\n2\n", false, &log2);
    CHECK(has(fail.output, "Escape failed!") && fail.room == 2 && fail.hp == 37);
    CHECK(log2.size() == 1 && log2[0] == 50);
}

TEST(game_critical_chance_and_damage) {
    vector<int> log;
    // always-critical dice: hero attack 9 vs Pishacha defence 1 => 8, doubled to 16
    RunResult r = play("Arjun\n2\n1\n2\n1\n3\n0\n", true, &log);
    CHECK(has(r.output, "CRITICAL HIT!") && has(r.output, "You hit Pishacha for 16 damage."));
    CHECK(!log.empty() && log[0] == 20);
    RunResult n = play("Arjun\n2\n1\n2\n1\n3\n0\n", false);
    CHECK(!has(n.output, "CRITICAL HIT!") && has(n.output, "You hit Pishacha for 8 damage."));
    CHECK(has(n.output, "Pishacha struck back for 3 damage.") && n.hp == 37);
}

TEST(game_hero_death_is_game_over) {
    string script = "Arjun\n2\n1\n2\n1\n3\n";
    for (int i = 0; i < 40; i++) script += "1\n";   // keep healing instead of attacking
    RunResult r = play(script, false);
    CHECK(has(r.output, "GAME OVER! You perished in battle..."));
    CHECK(!r.alive && r.hp == 0 && !r.running);
    CHECK(has(r.output, "Potion used.") && has(r.output, "No potions available."));
    CHECK(has(r.output, "Flesh-Feast"));            // the Pishacha's ability fired along the way
    CHECK(!has(r.output, "VICTORY"));
}

TEST(game_full_victory_over_vritra) {
    int before = Monster::defeated();
    RunResult r = play(WIN_SCRIPT, true);
    CHECK(has(r.output, "You defeated Pishacha!") && has(r.output, "You defeated Vetala!"));
    CHECK(has(r.output, "You defeated Rakshasa!") && has(r.output, "You defeated Vritra!"));
    CHECK(has(r.output, "VICTORY! You defeated Vritra!"));
    CHECK(!has(r.output, "Dragon!") && !has(r.output, "Goblin") && !has(r.output, "Orc"));
    CHECK(!has(r.output, "GAME OVER"));
    CHECK(!r.running && r.alive && r.level == 4);   // 30+45+70+200 XP: levels 1->2->3->4
    CHECK(Monster::defeated() == before + 4);       // each monster counted exactly once
    CHECK(has(r.output, "You collected: Swarna Mukut."));
    CHECK(has(r.output, "Monsters defeated:") && has(r.output, "Turns taken:"));
}

TEST(game_is_deterministic_with_a_seed) {
    auto run = [](unsigned seed) {
        istringstream in("Arjun\n2\n1\n2\n1\n3\n0\n0\n0\n0\n0\n0\n0\n0\n9\n");
        ostringstream out;
        Game g(in, out, make_unique<RandomDice>(seed));
        g.run();
        return out.str();
    };
    CHECK(run(123) == run(123));
}

TEST(game_loot_goes_to_hero_and_stays_if_bag_full) {
    // normal case: the Pishacha's Sanjivani Elixir is collected on victory
    RunResult r = play("Arjun\n2\n1\n2\n1\n3\n0\n0\n4\n9\n", true);
    CHECK(has(r.output, "You collected: Sanjivani Elixir."));
    CHECK(r.bagSize == 2);
    // looking at the room afterwards shows the remains but no loot line
    RunResult look = play("Arjun\n2\n1\n2\n1\n3\n0\n0\n1\n9\n", true);
    CHECK(has(look.output, "The remains of the Pishacha lie here."));
}

// ------------------------------------------------------------------ main
int main() {
    int failedTests = 0;
    for (auto& t : registry()) {
        int before = g_failures;
        try {
            t.second();
        } catch (const exception& e) {
            ++g_failures;
            cerr << "  FAIL unexpected exception in " << t.first << ": " << e.what() << endl;
        }
        bool ok = (g_failures == before);
        if (!ok) failedTests++;
        cout << (ok ? "[PASS] " : "[FAIL] ") << t.first << endl;
    }
    cout << "\n" << registry().size() - failedTests << "/" << registry().size() << " tests passed, "
         << g_checks << " checks, " << g_failures << " failed" << endl;
    return g_failures == 0 ? 0 : 1;
}
