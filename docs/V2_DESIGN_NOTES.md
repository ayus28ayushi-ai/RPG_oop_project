# RealmForge V2 — Design Notes

## 1. Monster abilities (PROPOSAL — pending owner approval)

The brief requires an overridable monster-specific behaviour without changing the report's base stats, damage formula, critical chance (20%), flee chance (50%) or rewards. None of those changed. The abilities are **additional, deterministic (no extra randomness)** effects that fire on every 3rd attack a monster makes (`Monster::ABILITY_INTERVAL`). Each tuning value is a named `static constexpr` in the monster's header, so approval/rebalancing is a one-line change.

| Monster | Ability | Effect | Constant |
|---|---|---|---|
| Pishacha | Flesh-Feast | 3 damage ignoring defence; Pishacha heals the same amount (≤ max HP) | `DRAIN_DAMAGE = 3` |
| Vetala | Whispered Name | 2 damage ignoring defence | `CURSE_DAMAGE = 2` |
| Rakshasa | Maya Regrowth | Rakshasa restores 5 HP (≤ max HP) | `REGROW_HEAL = 5` |
| Vritra | Molten Breath | 4 damage ignoring defence | `BREATH_DAMAGE = 4` |

Balance check (hero with Iron Khanda, no crits, level progression from the report's XP): the Pishacha attacks only twice in a straight 3-hit fight, so its ability fires only if the player stalls (healing/fleeing); Vritra fires it at most twice in a fight that lasts ~7 hero hits. To switch abilities off, give the monster no override (the `Monster` base implementation does nothing) or set the constants to 0.

## 2. Conflicts / open questions found while verifying the brief

1. **README vs source:** README showed old names (Entrance Hall, Goblin Den, Orc Barracks…), said `main.cpp` is at the repo root (it is `src/main.cpp`) and ran `./a` — all corrected.
2. **Stale strings:** `Game.cpp` said "entrance hall" and "defeated the Dragon" — now Mahadwar / Vritra.
3. **Critical-hit edge case (NOT changed, needs a decision):** the brief says a crit "doubles the calculated damage" i.e. `2 × max(1, atk − def)`. The existing `calcCritDamage` computes `max(1, (atk − def) × 2)`. They differ only when `atk ≤ def` (crit = 1 vs 2). It can't occur with the report's monsters (hero attack ≥ 9 vs defence ≤ 5), so I preserved the submitted behaviour.
4. **Report pages were not available to me**, only the brief. Values were checked against the brief's tables and the existing `Dungeon.cpp`, which agree.
5. **Dungeon.cpp comment** said monsters hand loot to `Game` on the kill; replaced, as loot now lives in the room/monster until collected.
6. Existing display bug fixed in passing: `Hero`'s status output ran "Defence: 2Attack Power" together (missing newline).

## 3. Counter semantics (documented in the headers)

* `Item::getTotalCreated()` — named items built by the main constructor since program start; copies and empty slots excluded.
* `Hero::heroCount()` — Hero objects **alive now**; copy-constructor +1, destructor −1, assignment unchanged. `Game::run()` renames the existing Hero instead of assigning a temporary.
* `Monster::defeated()` — total monsters defeated since program start; each counted once, never decremented.

## 4. Compatibility notes (interface changes)

| Class | Change | Call sites updated |
|---|---|---|
| `Item` | invalid args throw `invalid_argument` (no silent fallback); destructor removed | `Dungeon`, `Hero` |
| `Stats` | invalid args throw; `takeDamage/heal` throw on negative, 0 is a no-op | — |
| `Inventory` | `explicit` ctor, throws on bad capacity; `operator[]` throws `out_of_range`; assignment allocates before releasing; added `tryAdd`, `getCapacity`; `+=` no longer prints (use `tryAdd` for the result); `>>` reports bad input via failbit | `Hero` |
| `Hero` | derives `Combatant`; added `name()`, `defencePower()`, `rename`, `equipped()`, `canCarry`, `tryPickUp`, copy ctor, real destructor; `pickUp(const Item&)`; `gainXP(0)` no-op, negative throws; no console printing | `Game` |
| `Monster` | derives `Combatant`; non-copyable; added `attackPower/defencePower`, `hasLoot/takeLoot`, `afterAttack`, virtual `specialAbility/isFinalBoss`; constructor throws instead of clamping | `Room`, `Dungeon`, `Game` |
| `Room` | monster stored as `unique_ptr<Monster>` (move-only Room); `setMonster(unique_ptr)`; `monster()` now returns `Monster*` (nullptr = none); `takeLoot()` also yields a dead monster's loot; `setExit` throws on a bad direction | `Dungeon`, `Game` |
| `Dungeon` | added `connectRooms(from, dir, to)` with destination validation; `buildDefault` uses it | — |
| `Game` | constructor takes streams and a `Dice`; `run()` split into focused methods; `<random>` replaces `rand/srand`; EOF handled | `main` |

## 5. Deferred backlog (Phase 4 — not started)

| Feature | Design implication |
|---|---|
| Polymorphic items (`Weapon`/`Potion`) | `Inventory` stores `Item` by value; derived items need `unique_ptr<Item>` plus a `clone()` for deep copy (or a value-semantic variant). Would remove the `getType() == "WEAPON"` string checks in `Hero`. |
| Status effects | abstract `StatusEffect` with `onTurn()`; needs defined duration/stacking and a per-`Combatant` effect list. |
| NPCs and quests | abstract `Quest` (kill/collect/explore) observing game events; needs a tenth menu option. |
| Save/load | versioned text format; needs `Monster` alive/loot-taken state, inventory, room, turn count; validate before applying; never serialise pointers. |
| Inventory move operations | would turn Rule of Three into Rule of Five; deliberately not added yet. |
