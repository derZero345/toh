# Conditions Framework Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let characters have Tales of Honor conditions (a value or just "there", optionally pointing at another
character) with the rulebook's stacking and cancelling rules, shown on the HUD and in the character sheet, changed
through popups and `:cd`, sent over the network and saved, without any concrete condition yet.

**Architecture:** A core module `src/conditions.c` holds the condition table (empty in the game; tests swap in their
own with `cond_use_defs`), the per-character list (`ConditionList` inside `Entity`, a fixed array so
`entity_clone`'s struct copy stays valid) and the rules (stack, cancel, candidates). One op, `OP_CONDITION` (gain or
set; GM or the character's owner), changes it; it goes over the wire as `NOP_CONDITION` (protocol 17) and is saved
in save format 13. `src/cond_request.c` asks the yes/no questions when a gain could cancel more than one condition
and then sends the op; `src/cond_ui.c` has the popups; the sheet gets a **Conditions…** button, the HUD a row of
chips, the console `:cd`.

**Tech Stack:** C11, SDL3, the HUD/panel kit (`hud.h`, `panel.h`), core tests in `tests/core_test.c` (with
`tests/core_stubs.c`), save tests in `tests/save_test.c`, wire tests in `tests/netmsg_test.c`.

---

## Rules source (Notion, "Tales of Honor" → Conditions → Explanation, and the Conditions database)

> Conditions may have an associated value (n). If they do not have a value they can only apply or not apply. They
> may also have a '→' attached. This means they are directed towards something, typically another creature. All
> conditions with values stack, meaning that if you receive them from multiple sources, their values are added
> together. Some conditions oppose each other and cancel each other out. When you gain a condition that opposes one
> you already have, compare their values:
> - If the new condition's value is lower, keep the existing condition but reduce its value by the new one's value.
> - If the new condition's value is higher, lose the existing condition and gain the new one, but reduce its value
>   by the old one's value.
> - If either condition is a boolean, it fully cancels out exactly one stack of its opposing condition.
> - If a value condition opposes multiple conditions, and you have more than one of them, you can choose which
>   condition is canceled out, as long as the total number of reduced condition values on each side is equal.
> - If two of '→' oppose and aren't directed at the same thing they don't cancel out.
>
> Examples: Stable Footed 2 + Off Balance 1 → Stable Footed 1. Confused 1 + Focused 3 → Focused 2. Hungry 2 + Fed →
> nothing. Prone + Stable Footed 2 → Prone. Frightened 1 and Confused 2 + Focused 1 → either Confused 2 or
> Frightened 1 and Confused 1. Mad (→ player1) and Frightened (→ player2) → nothing happens.

The database's columns: Name, Data Type (Value, Boolean, Pointed Value, Pointed Boolean), Effect (Harmful,
Beneficial, Neutral), Type (Stance, Physical, Mental), Group (Combat, Persisting, Unit), Opposes / Is Opposed by.

## Decisions (settled with the user, 2026-11-29)

- **Framework only, empty table.** The game's condition table has no rows. Tests use their own table (the
  rulebook's examples) through `cond_use_defs`. In the game, **Add…** is greyed out ("There are no conditions to
  add") and `:cd list` says "There are no conditions". There is no end-to-end test (nothing can be added in the
  game).
- **Who:** the GM on every character, a player on the characters they own (like HP and stamina). Everyone who can
  open a character's sheet (the GM; a player: their own and their party members' characters) sees its conditions;
  someone else's are read-only.
- **Where:** the character sheet's **Conditions (n)…** button and a row of chips on the HUD (up to 4, then `+N`),
  both opening the **Conditions** card. Typed: `:cd`.
- **Timing:** none. Conditions stay until changed or removed; they have no rule effects and nothing happens at the
  start of a round. So **test mode is untouched**: this plan adds no requirement for it to lift.
- **Booleans ("new one is spent"):** a gained boolean cancels one opposing condition completely and is used up; a
  gained condition that meets a boolean the character has is used up and the boolean stays. (Hungry 2 + Fed →
  nothing; Prone + Stable Footed 2 → Prone.)
- **Several opposing conditions: ask.** The person giving the condition is asked with yes/no questions
  (`console_confirm`, the question card and the console's input line), oldest first: "Mao gains Focused 1: cancel
  Frightened 1 → Bob first? (y/n)". No goes to the next one; the last one is picked without a question. It asks
  again while value is left and more than one condition could still take it. The op carries the chosen order; the
  host applies it, and conditions not named in it follow oldest first.
- **Set and Remove** (the steppers, **Remove**, `:cd set`, `:cd remove`) change the value directly and cancel
  nothing.
- **Limits:** at most `CONDITIONS_MAX` = 10 conditions per character (the card's rows: 12 rows minus the header and
  the buttons), values 1 to `COND_VALUE_MAX` = 99, at most `COND_DEFS_MAX` = 33 conditions in the table (the Add
  popup's 11 rows of 3).
- **Pointed conditions** point at another character on the table (not at the holder). Deleting a character removes
  every condition pointing at it. The same condition pointing at two characters is two conditions.
- Conditions are part of the table: saved (by the condition's `id`, so the table can grow), in snapshots, and they
  count as unsaved changes. A save naming a condition this version doesn't know loads without it ("Left out 1
  condition this version doesn't know"). Copies (Ctrl + C / Ctrl + V) start without conditions.
- The Effect column colours the HUD chips (red harmful, green beneficial, grey neutral). Type and Group are not used
  yet and are left out.

Out of scope: concrete conditions, rule effects, durations, stage-based conditions, unit conditions.

## File structure

| File | Responsibility |
|---|---|
| `src/app.h` (modify) | `CONDITIONS_MAX`, `COND_VALUE_MAX`, `Condition`, `ConditionList`, `Entity.conds` |
| `src/conditions.h`, `src/conditions.c` (create) | The table (+ `cond_use_defs` for tests, `cond_check_defs`), the list rules (gain, cancel, set, candidates), texts, `OP_CONDITION`'s check and apply, the hooks for deleted characters and new ids, loading |
| `src/cond_request.h`, `src/cond_request.c` (create) | Who may change a character's conditions; the questions; sending `OP_CONDITION` |
| `src/cond_ui.h`, `src/cond_ui.c` (create) | The Conditions card, the Add popup, the gain popup |
| `src/ops.h`, `src/ops.c` (modify) | `OP_CONDITION`, `Op.target`, `OPR_TOO_MANY_CONDITIONS` |
| `src/netmsg.h`, `src/netmsg.c` (modify) | `NOP_CONDITION`, `NetOp.target`, protocol 17 |
| `src/session.c` (modify) | `target` in the Op ⇄ NetOp conversion |
| `src/entity.c` (modify) | `entity_delete` and `entities_set_ids` keep pointed conditions right |
| `src/savefmt.h`, `src/savefmt.c`, `src/save.c` (modify) | Version 13: the conditions after the levels |
| `src/commands.h`, `src/commands.c` (modify) | `cmd_condition_report`, `cmd_condition_list`, `cmd_condition` |
| `src/console.c` (modify) | `:cd` / `condition`, help, Tab completion |
| `src/sheet_ui.c` (modify) | **Conditions (n)…** |
| `src/hud.h`, `src/hud_config.c`, `src/hud_game.c` (modify) | The chip row and its clicks |
| `Makefile` (modify) | Core sources |
| `tests/core_test.c`, `tests/core_stubs.c`, `tests/save_test.c`, `tests/netmsg_test.c` (modify) | Tests, the `console_confirm` stub |
| `gmcontrols.md`, `playercontrols.md`, `README.md` (modify) | Guides (standing task in CLAUDE.md) |

`src/help_text.c` (F1) needs no change: none of its lines becomes wrong, and it lists no per-character details.

Build and test commands used throughout: `make` (game, compiles every `src/*.c`), `make test` (unit tests and the
guides check), `make e2e` (window tests, needs Wayland/X11 and ImageMagick). Work on a new branch off main:
`git switch -c conditions`.

---

### Task 1: The table and the rules (`conditions.c`)

**Files:**
- Modify: `src/app.h`, `Makefile`
- Create: `src/conditions.h`, `src/conditions.c`
- Test: `tests/core_test.c`

- [ ] **Step 1: Add the types to `src/app.h`**

After the line `#define CHAR_NAME_MAX 33 /* character names: 1..32 bytes (savefmt_char_name_valid) */` add:

```c
/* Conditions (Tales of Honor; conditions.h): what a character has, oldest first. def indexes the condition table,
 * value is 1..COND_VALUE_MAX (1 for a condition without a value), target the character it points at (0 = none). */
#define CONDITIONS_MAX 10
#define COND_VALUE_MAX 99
typedef struct { int def, value; uint32_t target; } Condition;
typedef struct { Condition items[CONDITIONS_MAX]; int count; } ConditionList;
```

In `struct Entity`, after `int evasion; …` add:

```c
    ConditionList conds;     /* conditions.h; OP_CONDITION changes them; copies (entity_clone) keep them */
```

- [ ] **Step 2: Write the failing tests**

In `tests/core_test.c`, add `#include "conditions.h"` after `#include "levels.h"`. Before `static void
test_level_ops(void)` (or any spot before `main`), add the test table and tests:

```c
/* ---- conditions: a test table with the rulebook's examples (the game's table is empty) ---- */

enum { TC_STABLE, TC_OFF_BALANCE, TC_PRONE, TC_CONFUSED, TC_FOCUSED, TC_FRIGHTENED, TC_MAD, TC_HUNGRY, TC_FED, TC_N };
static const ConditionDef TEST_CONDS[TC_N] = {
    [TC_STABLE] = { "t.stable", "stable", "Stable Footed", COND_VALUE, false, COND_BENEFICIAL, { "t.off_balance" } },
    [TC_OFF_BALANCE] = { "t.off_balance", "off-balance", "Off Balance", COND_VALUE, false, COND_HARMFUL,
                         { "t.stable" } },
    [TC_PRONE] = { "t.prone", "prone", "Prone", COND_BOOLEAN, false, COND_NEUTRAL, { "t.stable" } },
    [TC_CONFUSED] = { "t.confused", "confused", "Confused", COND_VALUE, false, COND_HARMFUL, { "t.focused" } },
    [TC_FOCUSED] = { "t.focused", "focused", "Focused", COND_VALUE, false, COND_BENEFICIAL,
                     { "t.confused", "t.frightened" } },
    [TC_FRIGHTENED] = { "t.frightened", "frightened", "Frightened", COND_VALUE, true, COND_HARMFUL, { "t.mad" } },
    [TC_MAD] = { "t.mad", "mad", "Mad", COND_BOOLEAN, true, COND_HARMFUL, { "t.frightened" } },
    [TC_HUNGRY] = { "t.hungry", "hungry", "Hungry", COND_VALUE, false, COND_HARMFUL, { "t.fed" } },
    [TC_FED] = { "t.fed", "fed", "Fed", COND_BOOLEAN, false, COND_BENEFICIAL, { "t.hungry" } },
};

/* the condition (def, target) in l, or def -1 */
static Condition cond_of(const ConditionList *l, int def, uint32_t target) {
    int i = cond_index(l, def, target);
    return i >= 0 ? l->items[i] : (Condition){ -1, 0, 0 };
}

static void test_condition_defs(void) {
    char err[128];
    cond_use_defs(NULL, 0);
    CHECK(cond_def_count() == 0 && cond_check_defs(err, sizeof(err))); /* the game's table */
    cond_use_defs(TEST_CONDS, TC_N);
    CHECK(cond_def_count() == TC_N && cond_check_defs(err, sizeof(err)));
    CHECK(cond_find_id("t.mad") == TC_MAD && cond_find_key("MAD") == TC_MAD && cond_find_key("nope") == -1);
    CHECK(cond_def(TC_N) == NULL && cond_def(-1) == NULL);
    CHECK(cond_opposes(TC_PRONE, TC_STABLE) && cond_opposes(TC_STABLE, TC_PRONE)); /* listed on one side is enough */
    CHECK(!cond_opposes(TC_PRONE, TC_HUNGRY) && !cond_opposes(TC_MAD, TC_MAD));
    ConditionDef bad[2] = { { "t.a", "a", "A", COND_VALUE, false, COND_NEUTRAL, { NULL } },
                            { "t.a", "a", "A", COND_VALUE, false, COND_NEUTRAL, { NULL } } };
    cond_use_defs(bad, 2);
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "id twice"));
    bad[1].id = "t.b";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "key twice"));
    bad[1].key = "B b";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "key must"));
    bad[1].key = "b";
    bad[1].opposes[0] = "t.zzz";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "unknown"));
    bad[1].opposes[0] = "t.b";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "itself"));
    bad[1].opposes[0] = "t.a";
    CHECK(cond_check_defs(err, sizeof(err)));
    cond_use_defs(NULL, 0);
}

static void test_condition_rules(void) {
    cond_use_defs(TEST_CONDS, TC_N);
    ConditionList l = { 0 };
    /* Stable Footed 2 + Off Balance 1 -> Stable Footed 1 */
    CHECK(cond_gain(&l, TC_STABLE, 2, 0, NULL, 0) && cond_gain(&l, TC_OFF_BALANCE, 1, 0, NULL, 0));
    CHECK(l.count == 1 && l.items[0].def == TC_STABLE && l.items[0].value == 1);
    /* Confused 1 + Focused 3 -> Focused 2; equal values both go */
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_CONFUSED, 1, 0, NULL, 0);
    cond_gain(&l, TC_FOCUSED, 3, 0, NULL, 0);
    CHECK(l.count == 1 && l.items[0].def == TC_FOCUSED && l.items[0].value == 2);
    cond_gain(&l, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(l.count == 0);
    /* Hungry 2 + Fed -> nothing: the gained boolean is spent */
    cond_gain(&l, TC_HUNGRY, 2, 0, NULL, 0);
    cond_gain(&l, TC_FED, 1, 0, NULL, 0);
    CHECK(l.count == 0);
    /* Prone + Stable Footed 2 -> Prone: the boolean stays, the gained one is spent */
    cond_gain(&l, TC_PRONE, 1, 0, NULL, 0);
    cond_gain(&l, TC_STABLE, 2, 0, NULL, 0);
    CHECK(l.count == 1 && l.items[0].def == TC_PRONE);
    /* a boolean stays once; values stack up to COND_VALUE_MAX */
    cond_gain(&l, TC_PRONE, 1, 0, NULL, 0);
    CHECK(l.count == 1);
    cond_gain(&l, TC_HUNGRY, 2, 0, NULL, 0);
    cond_gain(&l, TC_HUNGRY, 3, 0, NULL, 0);
    CHECK(l.count == 2 && cond_of(&l, TC_HUNGRY, 0).value == 5 && l.items[1].def == TC_HUNGRY);
    cond_gain(&l, TC_HUNGRY, COND_VALUE_MAX, 0, NULL, 0);
    CHECK(cond_of(&l, TC_HUNGRY, 0).value == COND_VALUE_MAX);
    /* Frightened 1 -> 7 and Confused 2, gain Focused 1: oldest first, or in the given order */
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_FRIGHTENED, 1, 7, NULL, 0);
    cond_gain(&l, TC_CONFUSED, 2, 0, NULL, 0);
    ConditionList l2 = l;
    cond_gain(&l, TC_FOCUSED, 1, 0, NULL, 0);
    CHECK(l.count == 1 && l.items[0].def == TC_CONFUSED && l.items[0].value == 2);
    ConditionKey confused_first = { TC_CONFUSED, 0 };
    cond_gain(&l2, TC_FOCUSED, 1, 0, &confused_first, 1);
    CHECK(l2.count == 2 && cond_of(&l2, TC_FRIGHTENED, 7).value == 1 && cond_of(&l2, TC_CONFUSED, 0).value == 1);
    /* only_order: just the named ones; what is left comes back */
    l2 = l;
    cond_gain(&l2, TC_FRIGHTENED, 1, 7, NULL, 0);
    CHECK(cond_cancel(&l2, TC_FOCUSED, 5, 0, &confused_first, 1, true) == 3 && l2.count == 1);
    /* the candidates: the opposing ones, oldest first */
    ConditionKey cand[CONDITIONS_MAX];
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_FRIGHTENED, 1, 7, NULL, 0);
    cond_gain(&l, TC_HUNGRY, 1, 0, NULL, 0);
    cond_gain(&l, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_candidates(&l, TC_FOCUSED, 0, cand) == 2 && cand[0].def == TC_FRIGHTENED && cand[0].target == 7 &&
          cand[1].def == TC_CONFUSED);
    /* pointed at different characters: no cancelling (Mad -> 7, Frightened -> 8) */
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_MAD, 1, 7, NULL, 0);
    cond_gain(&l, TC_FRIGHTENED, 2, 8, NULL, 0);
    CHECK(l.count == 2);
    /* at the same character: the gained one meets the boolean and is spent */
    cond_gain(&l, TC_FRIGHTENED, 1, 7, NULL, 0);
    CHECK(l.count == 2 && cond_index(&l, TC_MAD, 7) >= 0 && cond_index(&l, TC_FRIGHTENED, 7) < 0);
    /* the same condition at two characters is two conditions */
    cond_gain(&l, TC_FRIGHTENED, 1, 9, NULL, 0);
    CHECK(l.count == 3 && cond_of(&l, TC_FRIGHTENED, 8).value == 2 && cond_of(&l, TC_FRIGHTENED, 9).value == 1);
    /* set: no cancelling; 0 removes; a boolean is 1 */
    CHECK(cond_set(&l, TC_MAD, 0, 7) && l.count == 2);
    CHECK(cond_set(&l, TC_FRIGHTENED, 5, 8) && cond_of(&l, TC_FRIGHTENED, 8).value == 5);
    CHECK(cond_set(&l, TC_FED, 4, 0) && cond_of(&l, TC_FED, 0).value == 1);
    /* full: CONDITIONS_MAX different ones */
    l = (ConditionList){ 0 };
    for (int i = 0; i < CONDITIONS_MAX; i++) CHECK(cond_set(&l, TC_FRIGHTENED, 1, 100 + (uint32_t)i));
    CHECK(!cond_set(&l, TC_HUNGRY, 1, 0) && !cond_gain(&l, TC_HUNGRY, 1, 0, NULL, 0) && l.count == CONDITIONS_MAX);
    CHECK(cond_set(&l, TC_FRIGHTENED, 3, 100) && cond_gain(&l, TC_FRIGHTENED, 1, 101, NULL, 0)); /* ones it has */
    /* loading: by id; unknown ids are refused; a boolean gets 1; values are capped */
    l = (ConditionList){ 0 };
    CHECK(cond_add_loaded(&l, "t.fed", 7, 0) && cond_of(&l, TC_FED, 0).value == 1);
    CHECK(cond_add_loaded(&l, "t.hungry", 500, 0) && cond_of(&l, TC_HUNGRY, 0).value == COND_VALUE_MAX);
    CHECK(!cond_add_loaded(&l, "t.unknown", 1, 0) && l.count == 2);
    cond_use_defs(NULL, 0);
}

static void test_condition_text(void) {
    reset_table();
    cond_use_defs(TEST_CONDS, TC_N);
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    char t[256];
    cond_list_text(mao, t, sizeof(t));
    CHECK(!strcmp(t, "Mao: no conditions"));
    cond_gain(&mao->conds, TC_STABLE, 2, 0, NULL, 0);
    cond_gain(&mao->conds, TC_MAD, 1, bob->id, NULL, 0);
    cond_list_text(mao, t, sizeof(t));
    CHECK(!strcmp(t, "Mao: Stable Footed 2, Mad → Bob"));
    cond_short_text(&mao->conds.items[0], t, sizeof(t));
    CHECK(!strcmp(t, "Stable Foote… 2"));
    cond_short_text(&mao->conds.items[1], t, sizeof(t));
    CHECK(!strcmp(t, "Mad →"));
    /* a character that is gone: the conditions pointing at it go too */
    cond_gain(&bob->conds, TC_HUNGRY, 1, 0, NULL, 0);
    conditions_clear_of(bob->id);
    CHECK(mao->conds.count == 1 && mao->conds.items[0].def == TC_STABLE && bob->conds.count == 1);
    /* new ids: the targets follow */
    cond_gain(&mao->conds, TC_MAD, 1, bob->id, NULL, 0);
    uint32_t old[2] = { mao->id, bob->id }, now[2] = { 70, 80 };
    cond_remap_targets(old, now, 2);
    CHECK(mao->conds.items[1].target == 80);
    cond_use_defs(NULL, 0);
    reset_table();
}
```

In `main`, after `test_level_ops();` add:

```c
    test_condition_defs();
    test_condition_rules();
    test_condition_text();
```

Note: `cond_remap_targets` changes only the targets; the test calls it without changing the entities' ids, which is
fine because `reset_table` deletes them right after.

- [ ] **Step 3: Run them to see them fail**

Run: `make build/core_test`
Expected: compile error, `conditions.h` not found.

- [ ] **Step 4: Write `src/conditions.h`**

```c
/* Conditions (Tales of Honor, Notion: Conditions): the condition table, a character's list (ConditionList in
 * app.h) and the rulebook's rules for gaining them. OP_CONDITION (ops.h) changes a character's list: COND_GAIN
 * stacks and cancels, COND_SET sets a value (0 removes) and cancels nothing. The save format (version 13) stores the
 * lists by condition id. The game's table is empty; tests use their own (cond_use_defs). */
#ifndef TOH_CONDITIONS_H
#define TOH_CONDITIONS_H

#include "app.h"
#include "ops.h"

#define COND_OPPOSES_MAX 4  /* conditions one condition lists as opposing */
#define COND_DEFS_MAX 33    /* conditions in the table: the Add popup shows 11 rows of 3 (NetOp.action is a u8) */
#define COND_ID_MAX 32      /* id bytes, without the NUL (= SAVEFMT_COND_ID_MAX) */
#define COND_KEY_MAX 24     /* key bytes, without the NUL */
#define COND_NAME_MAX 24    /* name bytes, without the NUL */
#define COND_CHIP_NAME 12   /* the HUD chips show at most this many bytes of the name */

typedef enum { COND_VALUE, COND_BOOLEAN } CondKind; /* a value (Slowed 2), or just there (Prone) */
typedef enum { COND_HARMFUL, COND_BENEFICIAL, COND_NEUTRAL } CondEffect;

typedef struct {
    const char *id;   /* saved: never changed or reused, e.g. "cond.slowed" */
    const char *key;  /* typed (:cd): a-z, 0-9 and -, e.g. "slowed" */
    const char *name; /* shown: "Slowed" */
    CondKind kind;
    bool pointed;     /* points at another character (the rulebook's →) */
    CondEffect effect;
    const char *opposes[COND_OPPOSES_MAX]; /* ids of conditions it cancels against; NULL ends the list. One side
                                            * listing it is enough. */
} ConditionDef;

typedef struct { int def; uint32_t target; } ConditionKey; /* a condition in a list: one per (def, target) */

enum { COND_GAIN = 0, COND_SET = 1 }; /* OP_CONDITION's Op.healthMode */

/* ---- the table ---- */
int cond_def_count(void);
const ConditionDef *cond_def(int def); /* NULL if out of range */
int cond_find_id(const char *id);      /* -1 if none */
int cond_find_key(const char *key);    /* ignores ASCII case; -1 if none */
bool cond_opposes(int a, int b);       /* either lists the other; never a condition and itself */
/* Tests: another table (NULL: the game's). The table must outlive its use. */
void cond_use_defs(const ConditionDef *defs, int n);
/* false with the reason in err if the table in use breaks a rule (ids, keys, names, opposes, COND_DEFS_MAX). */
bool cond_check_defs(char *err, size_t cap);

/* ---- a list ---- */
int cond_index(const ConditionList *l, int def, uint32_t target); /* -1 if it doesn't have it */
void cond_remove_at(ConditionList *l, int i);
/* The conditions in l that the condition (def, target) cancels against, oldest first; returns how many. Pointed ones
 * at different characters don't cancel. */
int cond_candidates(const ConditionList *l, int def, uint32_t target, ConditionKey out[CONDITIONS_MAX]);
/* Cancels gaining (def, value, target) against l's opposing conditions: first the ones named in order (in that
 * order), then, unless only_order, the others oldest first. Returns the value left to gain; 0 = used up. */
int cond_cancel(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder,
                bool only_order);
/* Gains it: cancels (cond_cancel), then stacks what is left (a value adds up to COND_VALUE_MAX, a boolean stays once)
 * or adds it at the end. false if there is no room for a new one (l unchanged by the stacking step). */
bool cond_gain(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder);
/* Sets the value (a boolean: 1), 0 removes it; cancels nothing. false if there is no room for a new one. */
bool cond_set(ConditionList *l, int def, int value, uint32_t target);
/* Loading: the condition with that id (cond_set). false if the id is unknown or there is no room. */
bool cond_add_loaded(ConditionList *l, const char *id, int value, uint32_t target);

/* ---- texts ---- */
void cond_text(const Condition *c, char *out, size_t cap);       /* "Slowed 2", "Prone", "Mad → Bob" */
void cond_short_text(const Condition *c, char *out, size_t cap); /* the chips: "Stable Foote… 2", "Mad →" */
void cond_list_text(const Entity *e, char *out, size_t cap);     /* "Mao: Slowed 2, Mad → Bob", "Mao: no conditions" */

/* ---- the table's characters ---- */
void conditions_clear_of(uint32_t id); /* removes every condition pointing at character id (entity_delete) */
/* The entities' ids changed from old[i] to now[i] (entities_set_ids): the targets follow. */
void cond_remap_targets(const uint32_t *old, const uint32_t *now, uint32_t n);

/* ---- OP_CONDITION (ops.c calls them) ---- */
OpResult cond_op_check(const Op *op); /* the structure; ops.c checks who */
void cond_op_apply(const Op *op);

#endif
```

- [ ] **Step 5: Write `src/conditions.c`**

```c
/* Conditions (see conditions.h). */
#include "conditions.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* The game's table: the rulebook's conditions (Notion: Tales of Honor → Conditions) go here, each passing
 * cond_check_defs. It has none: the framework works with any table. */
static const ConditionDef *const GAME_DEFS = NULL;
#define GAME_NDEFS 0

static const ConditionDef *defs = GAME_DEFS;
static int ndefs = GAME_NDEFS;

void cond_use_defs(const ConditionDef *d, int n) {
    defs = d ? d : GAME_DEFS;
    ndefs = d ? n : GAME_NDEFS;
}

int cond_def_count(void) { return ndefs; }

const ConditionDef *cond_def(int def) { return def >= 0 && def < ndefs ? &defs[def] : NULL; }

int cond_find_id(const char *id) {
    for (int i = 0; i < ndefs; i++)
        if (!strcmp(defs[i].id, id)) return i;
    return -1;
}

int cond_find_key(const char *key) {
    for (int i = 0; i < ndefs; i++)
        if (!strcasecmp(defs[i].key, key)) return i;
    return -1;
}

static bool lists(int a, int b) {
    const ConditionDef *d = cond_def(a), *o = cond_def(b);
    if (!d || !o) return false;
    for (int i = 0; i < COND_OPPOSES_MAX && d->opposes[i]; i++)
        if (!strcmp(d->opposes[i], o->id)) return true;
    return false;
}

bool cond_opposes(int a, int b) { return a != b && (lists(a, b) || lists(b, a)); }

static bool key_ok(const char *k) {
    size_t n = strlen(k);
    if (n == 0 || n > COND_KEY_MAX) return false;
    for (size_t i = 0; i < n; i++)
        if (!((k[i] >= 'a' && k[i] <= 'z') || (k[i] >= '0' && k[i] <= '9') || k[i] == '-')) return false;
    return true;
}

bool cond_check_defs(char *err, size_t cap) {
    if (ndefs < 0 || ndefs > COND_DEFS_MAX) {
        snprintf(err, cap, "%d conditions (at most %d)", ndefs, COND_DEFS_MAX);
        return false;
    }
    for (int i = 0; i < ndefs; i++) {
        const ConditionDef *c = &defs[i];
        if (!c->id || !c->id[0] || strlen(c->id) > COND_ID_MAX) {
            snprintf(err, cap, "condition %d: the id is missing or longer than %d bytes", i, COND_ID_MAX);
            return false;
        }
        if (!c->key || !key_ok(c->key)) {
            snprintf(err, cap, "%s: the key must be 1 to %d of a-z, 0-9 and -", c->id, COND_KEY_MAX);
            return false;
        }
        if (!c->name || !c->name[0] || strlen(c->name) > COND_NAME_MAX) {
            snprintf(err, cap, "%s: the name is missing or longer than %d bytes", c->id, COND_NAME_MAX);
            return false;
        }
        for (int k = 0; k < i; k++) {
            if (!strcmp(defs[k].id, c->id)) {
                snprintf(err, cap, "%s: id twice", c->id);
                return false;
            }
            if (!strcasecmp(defs[k].key, c->key)) {
                snprintf(err, cap, "%s: key twice (%s)", c->id, c->key);
                return false;
            }
        }
        for (int o = 0; o < COND_OPPOSES_MAX && c->opposes[o]; o++) {
            if (!strcmp(c->opposes[o], c->id)) {
                snprintf(err, cap, "%s: opposes itself", c->id);
                return false;
            }
            if (cond_find_id(c->opposes[o]) < 0) {
                snprintf(err, cap, "%s: opposes unknown condition %s", c->id, c->opposes[o]);
                return false;
            }
        }
    }
    return true;
}

/* ---- a list ---- */

int cond_index(const ConditionList *l, int def, uint32_t target) {
    for (int i = 0; i < l->count; i++)
        if (l->items[i].def == def && l->items[i].target == target) return i;
    return -1;
}

void cond_remove_at(ConditionList *l, int i) {
    if (i < 0 || i >= l->count) return;
    memmove(&l->items[i], &l->items[i + 1], sizeof(Condition) * (size_t)(l->count - i - 1));
    l->count--;
}

/* Does the gained (def, target) cancel against c? */
static bool opposed(const Condition *c, int def, uint32_t target) {
    if (!cond_opposes(c->def, def)) return false;
    return !(c->target && target && c->target != target);
}

int cond_candidates(const ConditionList *l, int def, uint32_t target, ConditionKey out[CONDITIONS_MAX]) {
    int n = 0;
    for (int i = 0; i < l->count; i++)
        if (opposed(&l->items[i], def, target)) out[n++] = (ConditionKey){ l->items[i].def, l->items[i].target };
    return n;
}

static bool in_keys(const ConditionKey *k, int n, ConditionKey x) {
    for (int i = 0; i < n; i++)
        if (k[i].def == x.def && k[i].target == x.target) return true;
    return false;
}

int cond_cancel(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder,
                bool only_order) {
    const ConditionDef *d = cond_def(def);
    if (!d) return 0;
    bool boolean = d->kind == COND_BOOLEAN;
    int left = boolean ? 1 : value;
    ConditionKey seq[CONDITIONS_MAX];
    int n = 0;
    for (int i = 0; i < norder && n < CONDITIONS_MAX; i++) {
        int at = cond_index(l, order[i].def, order[i].target);
        if (at >= 0 && opposed(&l->items[at], def, target) && !in_keys(seq, n, order[i])) seq[n++] = order[i];
    }
    if (!only_order)
        for (int i = 0; i < l->count && n < CONDITIONS_MAX; i++) {
            ConditionKey k = { l->items[i].def, l->items[i].target };
            if (opposed(&l->items[i], def, target) && !in_keys(seq, n, k)) seq[n++] = k;
        }
    for (int s = 0; s < n && left > 0; s++) {
        int at = cond_index(l, seq[s].def, seq[s].target);
        if (at < 0) continue;
        Condition *c = &l->items[at];
        if (boolean) { /* the gained boolean cancels it completely and is spent */
            cond_remove_at(l, at);
            return 0;
        }
        const ConditionDef *cd = cond_def(c->def);
        if (cd && cd->kind == COND_BOOLEAN) return 0; /* the boolean stays, the gained one is spent */
        if (left < c->value) {
            c->value -= left;
            return 0;
        }
        left -= c->value;
        cond_remove_at(l, at);
    }
    return left;
}

bool cond_set(ConditionList *l, int def, int value, uint32_t target) {
    const ConditionDef *d = cond_def(def);
    if (!d) return false;
    int at = cond_index(l, def, target);
    if (value <= 0) {
        cond_remove_at(l, at);
        return true;
    }
    if (d->kind == COND_BOOLEAN) value = 1;
    if (value > COND_VALUE_MAX) value = COND_VALUE_MAX;
    if (at >= 0) {
        l->items[at].value = value;
        return true;
    }
    if (l->count >= CONDITIONS_MAX) return false;
    l->items[l->count++] = (Condition){ def, value, target };
    return true;
}

bool cond_gain(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder) {
    const ConditionDef *d = cond_def(def);
    if (!d) return false;
    int at = cond_index(l, def, target);
    if (d->kind == COND_BOOLEAN && at >= 0) return true; /* it is there already */
    int left = cond_cancel(l, def, value, target, order, norder, false);
    if (left <= 0) return true;
    at = cond_index(l, def, target);
    long long sum = (long long)left + (at >= 0 ? l->items[at].value : 0);
    return cond_set(l, def, sum > COND_VALUE_MAX ? COND_VALUE_MAX : (int)sum, target);
}

bool cond_add_loaded(ConditionList *l, const char *id, int value, uint32_t target) {
    int def = cond_find_id(id);
    if (def < 0 || value <= 0) return false;
    return cond_set(l, def, value, target);
}

/* ---- texts ---- */

static void appendf(char *out, size_t cap, const char *fmt, ...) {
    size_t n = strlen(out);
    if (n + 1 >= cap) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(out + n, cap - n, fmt, ap);
    va_end(ap);
}

void cond_text(const Condition *c, char *out, size_t cap) {
    if (cap == 0) return;
    const ConditionDef *d = cond_def(c->def);
    snprintf(out, cap, "%s", d ? d->name : "?");
    if (d && d->kind == COND_VALUE) appendf(out, cap, " %d", c->value);
    if (c->target) {
        const Entity *t = entity_by_id(c->target);
        char name[CHAR_NAME_MAX + 16] = "?";
        if (t) entity_display_name(t, name, sizeof(name));
        appendf(out, cap, " → %s", name);
    }
}

void cond_short_text(const Condition *c, char *out, size_t cap) {
    if (cap == 0) return;
    const ConditionDef *d = cond_def(c->def);
    const char *name = d ? d->name : "?";
    size_t n = strlen(name);
    if (n > COND_CHIP_NAME) { /* cut at a character boundary and mark it */
        n = COND_CHIP_NAME;
        while (n > 0 && ((unsigned char)name[n] & 0xC0) == 0x80) n--;
        snprintf(out, cap, "%.*s…", (int)n, name);
    } else {
        snprintf(out, cap, "%s", name);
    }
    if (d && d->kind == COND_VALUE) appendf(out, cap, " %d", c->value);
    if (c->target) appendf(out, cap, " →");
}

void cond_list_text(const Entity *e, char *out, size_t cap) {
    if (cap == 0) return;
    char name[CHAR_NAME_MAX + 16];
    entity_display_name(e, name, sizeof(name));
    snprintf(out, cap, "%s: ", name);
    if (e->conds.count == 0) appendf(out, cap, "no conditions");
    for (int i = 0; i < e->conds.count; i++) {
        char t[CHAR_NAME_MAX + COND_NAME_MAX + 32];
        cond_text(&e->conds.items[i], t, sizeof(t));
        appendf(out, cap, "%s%s", i ? ", " : "", t);
    }
}

/* ---- the table's characters ---- */

void conditions_clear_of(uint32_t id) {
    for (int i = 0; i < gh->entities.count; i++) {
        ConditionList *l = &gh->entities.items[i]->conds;
        for (int k = l->count - 1; k >= 0; k--)
            if (l->items[k].target == id) cond_remove_at(l, k);
    }
}

void cond_remap_targets(const uint32_t *old, const uint32_t *now, uint32_t n) {
    for (int i = 0; i < gh->entities.count; i++) {
        ConditionList *l = &gh->entities.items[i]->conds;
        for (int k = l->count - 1; k >= 0; k--) {
            uint32_t t = l->items[k].target;
            if (!t) continue;
            uint32_t found = 0;
            for (uint32_t j = 0; j < n && !found; j++)
                if (old[j] == t) found = now[j];
            if (found) l->items[k].target = found;
            else cond_remove_at(l, k); /* points at nothing on this table */
        }
    }
}

/* ---- OP_CONDITION ---- */

OpResult cond_op_check(const Op *op) {
    Entity *e = entity_by_id(op->id);
    if (!e || e->type != ENTITY_CHARACTER) return OPR_NO_ENTITY;
    const ConditionDef *d = cond_def(op->action);
    if (!d || (op->healthMode != COND_GAIN && op->healthMode != COND_SET)) return OPR_INVALID;
    bool gain = op->healthMode == COND_GAIN;
    int max = d->kind == COND_BOOLEAN ? 1 : COND_VALUE_MAX;
    if (op->value < (gain ? 1 : 0) || op->value > max) return OPR_INVALID;
    if (d->pointed) {
        if (op->target == 0 || op->target == e->id) return OPR_INVALID;
        Entity *t = entity_by_id(op->target);
        if (!t || t->type != ENTITY_CHARACTER) return OPR_NO_ENTITY;
    } else if (op->target != 0) {
        return OPR_INVALID;
    }
    /* the cancel order: (condition, character) pairs, only when gaining */
    if (op->values.count % 2 || op->values.count > 2 * CONDITIONS_MAX || (!gain && op->values.count))
        return OPR_INVALID;
    for (int i = 0; i < op->values.count; i++) {
        double v = op->values.items[i], hi = i % 2 == 0 ? (double)(ndefs - 1) : (double)UINT32_MAX;
        if (!isfinite(v) || v != floor(v) || v < 0 || v > hi) return OPR_INVALID;
    }
    if (op->value > 0 && e->conds.count >= CONDITIONS_MAX && cond_index(&e->conds, op->action, op->target) < 0)
        return OPR_TOO_MANY_CONDITIONS;
    return OPR_OK;
}

void cond_op_apply(const Op *op) {
    Entity *e = entity_by_id(op->id);
    if (!e || e->type != ENTITY_CHARACTER) return;
    if (op->healthMode == COND_GAIN) {
        ConditionKey order[CONDITIONS_MAX];
        int n = 0;
        for (int i = 0; i + 1 < op->values.count && n < CONDITIONS_MAX; i += 2)
            order[n++] = (ConditionKey){ (int)op->values.items[i], (uint32_t)op->values.items[i + 1] };
        cond_gain(&e->conds, op->action, op->value, op->target, order, n);
    } else {
        cond_set(&e->conds, op->action, op->value, op->target);
    }
    if (op->remote) return;
    char t[600];
    cond_list_text(e, t, sizeof(t));
    console_log("%s", t);
}
```

Note: this file uses `OP_CONDITION`'s fields (`Op.target`) and `OPR_TOO_MANY_CONDITIONS`, which Task 2 adds. To
keep Task 1 compiling on its own, do Step 6 now.

- [ ] **Step 6: Add the op's fields to `src/ops.h` already**

In `src/ops.h`, after `OP_SET_LEVELS, …` (before `OP_COUNT`) add:

```c
    OP_CONDITION,        /* id: the character, action: the condition (conditions.h), value, healthMode: COND_GAIN or
                          * COND_SET, target: whom a pointed one points at (0 = none); values: when gaining, the order
                          * to cancel in as (condition, character) pairs. The GM, or the character's owner */
```

In `struct Op`, after `uint32_t id; /* OP_MOVE */` add:

```c
    uint32_t target; /* OP_CONDITION: the character a pointed condition points at, 0 = none */
```

Change the comments of `healthMode` and `action`:

```c
    int healthMode, value;        /* OP_SET_HEALTH, OP_SET_STAMINA; value: OP_SET_TEST_MODE, OP_RECOVER_ACTION;
                                   * OP_CONDITION: COND_GAIN / COND_SET and the value */
    int action;                   /* OP_MOVE_ACTION: MoveAction, OP_RECOVER_ACTION: RecoverAction,
                                   * OP_ATTACK_ACTION: AttackAction, OP_BLOCK_ACTION: BlockAction,
                                   * OP_DODGE_ACTION: DodgeAction, OP_CONDITION: the condition */
```

In `OpResult`, after `OPR_NOTHING_DECLARED, …` add:

```c
    OPR_TOO_MANY_CONDITIONS, /* OP_CONDITION: the character has CONDITIONS_MAX conditions and this is a new one */
```

and change `#define OPR_LAST OPR_NOTHING_DECLARED` to `#define OPR_LAST OPR_TOO_MANY_CONDITIONS`.

In `src/ops.c`, `ops_result_text`, after the `OPR_NOTHING_DECLARED` line add:

```c
    case OPR_TOO_MANY_CONDITIONS: return "A character can have at most 10 conditions";
```

and add after `#include "blocks.h"`:

```c
#include "conditions.h"
```

with, below the existing `_Static_assert`:

```c
_Static_assert(CONDITIONS_MAX == 10, "OPR_TOO_MANY_CONDITIONS's text names the limit");
```

The core test's `_Static_assert` on op numbers (`NOP_SET_LEVELS == OP_SET_LEVELS`, and `NOP_ROLL == OP_COUNT`) now
fails until Task 2 adds `NOP_CONDITION`; so in this task only, add `NOP_CONDITION` to the wire enum without using
it: in `src/netmsg.h`, after `NOP_SET_LEVELS, …` (before `NOP_ROLL`) add

```c
    NOP_CONDITION,        /* id, action (the condition), health_mode (0 gain, 1 set), value, target; values: when
                           * gaining, the cancel order as (condition, character) pairs (NETMSG_MAX_CONDITIONS) */
```

Task 2 adds the encoding. (The encoder's `default:` and the decoder's `default: r->bad = true` keep an unknown op
harmless meanwhile.)

- [ ] **Step 7: Add the file to `Makefile`**

In `CORE_SRC`, append ` src/conditions.c` after `src/level_ui.c`.

- [ ] **Step 8: Run the tests**

Run: `make && make test`
Expected: builds; every test binary reports `0 failed`; `guides: OK`.

- [ ] **Step 9: Commit**

```bash
git add src/app.h src/conditions.h src/conditions.c src/ops.h src/ops.c src/netmsg.h Makefile tests/core_test.c
git commit -m "Conditions: the table, the list and the rulebook's stacking and cancelling rules

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 2: `OP_CONDITION`, `NOP_CONDITION` and the characters' ids

**Files:**
- Modify: `src/ops.c`, `src/netmsg.h`, `src/netmsg.c`, `src/session.c`, `src/entity.c`
- Test: `tests/core_test.c`, `tests/netmsg_test.c`

- [ ] **Step 1: Write the failing core test**

In `tests/core_test.c`, extend the big `_Static_assert` on op numbers: change `(int)NOP_SET_LEVELS ==
(int)OP_SET_LEVELS &&` to `(int)NOP_SET_LEVELS == (int)OP_SET_LEVELS && (int)NOP_CONDITION == (int)OP_CONDITION &&`.
After the level asserts add:

```c
_Static_assert(NETMSG_MAX_CONDITIONS == CONDITIONS_MAX && NETMSG_MAX_COND_VALUE == COND_VALUE_MAX,
               "condition limits on the wire");
_Static_assert(COND_DEFS_MAX <= 255, "NetOp.action holds the condition");
```

Add the test (after `test_condition_text`):

```c
static void test_condition_ops(void) {
    reset_table();
    stub_client = false;
    cond_use_defs(TEST_CONDS, TC_N);
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "Alice");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    OpAuthor alice = player("Alice"), carl = player("Carl");
    Op op = { .type = OP_CONDITION, .id = mao->id, .action = TC_HUNGRY, .value = 2, .healthMode = COND_GAIN };
    CHECK_R(ops_check(&op, &alice), OPR_OK); /* the owner */
    CHECK_R(ops_check(&op, &carl), OPR_NOT_YOURS);
    CHECK_R(ops_submit(&op), OPR_OK);
    CHECK(cond_of(&mao->conds, TC_HUNGRY, 0).value == 2);
    /* refused: unknown condition or mode, values out of range, a boolean with a value, wrong targets */
    Op bad = op;
    bad.action = TC_N;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.healthMode = 2;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.value = 0; /* gaining needs 1 or more */
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad.value = COND_VALUE_MAX + 1;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.action = TC_FED;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* value 2 */
    bad = op;
    bad.target = bob->id; /* Hungry points at nobody */
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.action = TC_MAD;
    bad.value = 1;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* no target */
    bad.target = mao->id;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* itself */
    bad.target = 9999;
    CHECK_R(ops_check(&bad, &GM), OPR_NO_ENTITY);
    bad = op;
    bad.id = 9999;
    CHECK_R(ops_check(&bad, &GM), OPR_NO_ENTITY);
    /* the cancel order: (condition, character) pairs, only when gaining */
    bad = op;
    da_push(&bad.values, (double)TC_FED);
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* half a pair */
    da_push(&bad.values, 0.0);
    CHECK_R(ops_check(&bad, &GM), OPR_OK);
    bad.values.items[0] = TC_N;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad.values.items[0] = TC_FED;
    bad.healthMode = COND_SET;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    op_free(&bad);
    /* set: 0 removes, no cancelling */
    Op set = { .type = OP_CONDITION, .id = mao->id, .action = TC_HUNGRY, .value = 0, .healthMode = COND_SET };
    CHECK_R(ops_submit(&set), OPR_OK);
    CHECK(mao->conds.count == 0);
    /* full */
    for (int i = 0; i < CONDITIONS_MAX; i++) cond_set(&mao->conds, TC_FRIGHTENED, 1, 1000 + (uint32_t)i);
    CHECK_R(ops_check(&op, &GM), OPR_TOO_MANY_CONDITIONS);
    CHECK(strstr(ops_result_text(OPR_TOO_MANY_CONDITIONS), "at most 10"));
    mao->conds.count = 0;
    /* the host's ids replace the client's: targets follow; deleting the target removes the condition */
    Op mad = { .type = OP_CONDITION, .id = mao->id, .action = TC_MAD, .value = 1, .target = bob->id,
               .healthMode = COND_GAIN };
    CHECK_R(ops_submit(&mad), OPR_OK);
    uint32_t ids[2] = { 50, 60 };
    CHECK(entities_set_ids(ids, 2) && mao->conds.items[0].target == 60);
    entity_delete(bob);
    CHECK(mao->conds.count == 0);
    cond_use_defs(NULL, 0);
    reset_table();
}
```

Call it in `main` after `test_condition_text();`.

- [ ] **Step 2: Write the failing wire test**

In `tests/netmsg_test.c`, next to `level_tiles` / `level_values` add:

```c
static double cond_order[2] = { 3, 12 };
```

In `sample_op`, before `default:` add:

```c
    case NOP_CONDITION:
        o.id = 7; o.action = 2; o.health_mode = 0; o.value = 2; o.target = 9; o.values = cond_order; o.nvalues = 2;
        break;
```

At the end of `test_fields_survive` add:

```c
    m = sample_msg(NM_OP, NOP_CONDITION);
    CHECK(round_trip(&m, &d) && d.op.id == 7 && d.op.action == 2 && d.op.health_mode == 0 && d.op.value == 2 &&
          d.op.target == 9 && d.op.nvalues == 2 && d.op.values[0] == 3 && d.op.values[1] == 12);
    netmsg_free(&d);
```

In `test_encoder_refuses_invalid`, after the `NOP_SET_LEVELS` lines add:

```c
    m = sample_msg(NM_OP, NOP_CONDITION); m.op.id = 0; check_invalid(m, "a condition for nobody");
    m = sample_msg(NM_OP, NOP_CONDITION); m.op.health_mode = 2; check_invalid(m, "a condition mode");
    m = sample_msg(NM_OP, NOP_CONDITION); m.op.value = NETMSG_MAX_COND_VALUE + 1; check_invalid(m, "a condition value");
    m = sample_msg(NM_OP, NOP_CONDITION); m.op.nvalues = 1; check_invalid(m, "half a cancel pair");
    m = sample_msg(NM_OP, NOP_CONDITION); m.op.health_mode = 1; check_invalid(m, "a cancel order when setting");
    {
        double bad[2] = { 2.5, 0 };
        m = sample_msg(NM_OP, NOP_CONDITION); m.op.values = bad; check_invalid(m, "a fractional condition");
    }
```

- [ ] **Step 3: Run them to see them fail**

Run: `make build/core_test build/netmsg_test`
Expected: compile errors (`NETMSG_MAX_CONDITIONS`, `NetOp.target` unknown).

- [ ] **Step 4: Check and apply the op in `src/ops.c`**

In `check_structure`'s switch, before `case OP_SET_BACKGROUND:` add:

```c
    case OP_CONDITION:
        return cond_op_check(op);
```

In `check_player`, add `case OP_CONDITION:` to the group that checks `op->id`'s owner, so it reads:

```c
    case OP_MOVE_ACTION:
    case OP_RECOVER_ACTION:
    case OP_ATTACK_ACTION:
    case OP_BLOCK_ACTION:
    case OP_DODGE_ACTION:
    case OP_TAKE_BACK:
    case OP_CONDITION:
        return is_owner(entity_by_id(op->id), a) ? OPR_OK : OPR_NOT_YOURS;
```

In `ops_check`, add `op->type == OP_CONDITION` to `player_op`:

```c
    bool player_op = op->type == OP_MOVE || op->type == OP_INIT_NEXT || op->type == OP_SET_HEALTH ||
                     op->type == OP_SET_NAME || op->type == OP_SET_STAMINA || op->type == OP_MOVE_ACTION ||
                     op->type == OP_RECOVER_ACTION || op->type == OP_ATTACK_ACTION || op->type == OP_BLOCK_ACTION ||
                     op->type == OP_DODGE_ACTION || op->type == OP_TAKE_BACK || op->type == OP_CONDITION;
```

In `ops_apply`, before `case OP_SET_OWNER:` add:

```c
    case OP_CONDITION:
        cond_op_apply(op);
        break;
```

- [ ] **Step 5: Keep pointed conditions right in `src/entity.c`**

Add `#include "conditions.h"`. In `entity_delete`, after `phases_clear_of(e->id);` add:

```c
    conditions_clear_of(e->id);
```

Replace `entities_set_ids` with:

```c
bool entities_set_ids(const uint32_t *ids, uint32_t n) {
    if (n != (uint32_t)gh->entities.count) return false;
    for (uint32_t i = 0; i < n; i++) {
        if (ids[i] == 0) return false;
        for (uint32_t k = 0; k < i; k++)
            if (ids[k] == ids[i]) return false;
    }
    uint32_t *old = malloc(sizeof(uint32_t) * (n ? n : 1));
    if (!old) abort();
    for (uint32_t i = 0; i < n; i++) old[i] = gh->entities.items[i]->id;
    for (uint32_t i = 0; i < n; i++) {
        gh->entities.items[i]->id = ids[i];
        if (ids[i] > gh->nextEntityId) gh->nextEntityId = ids[i];
    }
    cond_remap_targets(old, ids, n); /* pointed conditions name characters by id */
    free(old);
    return true;
}
```

(`entity.c` already includes `<stdlib.h>`; if not, add it.)

- [ ] **Step 6: The wire format in `src/netmsg.h`**

Change `#define NET_PROTOCOL_VERSION 16` to `17` and add next to the other limits:

```c
#define NETMSG_MAX_CONDITIONS   10     /* CONDITION: (condition, character) pairs in the cancel order (CONDITIONS_MAX) */
#define NETMSG_MAX_COND_VALUE   99     /* CONDITION: the value (COND_VALUE_MAX) */
```

In `NetOp`, after `uint32_t id;` add:

```c
    uint32_t target; /* CONDITION: whom a pointed condition points at, 0 = none */
```

and change the `action` comment to `/* MOVE_ACTION, RECOVER_ACTION, ATTACK_ACTION, BLOCK_ACTION, DODGE_ACTION,
CONDITION */`.

- [ ] **Step 7: Encode, decode and check it in `src/netmsg.c`**

In `op_ok`, before `case NOP_SET_TEST_MODE:` add:

```c
    case NOP_CONDITION: /* ops_check checks the condition, the characters and the value against the condition */
        if (o->id == 0 || o->health_mode > 1 || o->value < 0 || o->value > NETMSG_MAX_COND_VALUE) return false;
        if (o->nvalues % 2 || o->nvalues > 2 * NETMSG_MAX_CONDITIONS || (o->nvalues && !o->values)) return false;
        if (o->health_mode == 1 && o->nvalues) return false;
        for (uint32_t i = 0; i < o->nvalues; i++) {
            double v = o->values[i];
            if (!isfinite(v) || v != floor(v) || v < 0 || v > (i % 2 ? (double)UINT32_MAX : 255.0)) return false;
        }
        return true;
```

In `put_op`, before `case NOP_RECOVER_ACTION:` add:

```c
    case NOP_CONDITION:
        put_uv(b, o->id);
        put_u8(b, o->action);
        put_u8(b, o->health_mode);
        put_sv(b, o->value);
        put_uv(b, o->target);
        put_uv(b, o->nvalues / 2);
        for (uint32_t i = 0; i < o->nvalues; i++) put_uv(b, (uint32_t)o->values[i]);
        break;
```

In `get_op`, before `case NOP_RECOVER_ACTION:` add:

```c
    case NOP_CONDITION: {
        o->id = get_uv(r);
        o->action = get_u8(r);
        o->health_mode = get_u8(r);
        o->value = get_sv(r);
        o->target = get_uv(r);
        uint32_t n = get_count(r, NETMSG_MAX_CONDITIONS, 2);
        o->values = n ? get_array(r, 2 * n, sizeof(double)) : NULL;
        o->nvalues = o->values ? 2 * n : 0;
        for (uint32_t i = 0; i < o->nvalues && !r->bad; i++) o->values[i] = get_uv(r);
        break;
    }
```

- [ ] **Step 8: Convert it in `src/session.c`**

In `net_from_op`, after `o->id = op->id;` add `o->target = op->target;`.
In `op_from_net`, after `op->id = o->id;` add `op->target = o->target;`.

- [ ] **Step 9: Run the tests**

Run: `make && make test`
Expected: builds; `0 failed` everywhere; `guides: OK`.

- [ ] **Step 10: Commit**

```bash
git add src/ops.c src/netmsg.h src/netmsg.c src/session.c src/entity.c tests/core_test.c tests/netmsg_test.c
git commit -m "OP_CONDITION (GM or owner) and its wire form; protocol 17; pointed conditions follow ids and deletes

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 3: Save format version 13

**Files:**
- Modify: `src/savefmt.h`, `src/savefmt.c`, `src/save.c`, `README.md`
- Test: `tests/save_test.c`, `tests/core_test.c` (static asserts)

- [ ] **Step 1: Write the failing save test**

In `tests/save_test.c`, add before `int main`:

```c
/* version 13: the characters' conditions after the levels; older saves have none */
static void test_condition_versions(void) {
    Sample s;
    sample_init(&s); /* entities 0 and 1 are characters, 2 is a wall */
    SaveCondition c[3] = { { 0, "t.slowed", 2, 0 }, { 0, "t.mad", 1, 2 }, { 1, "t.slowed", 99, 0 } };
    s.d.conditions = c;
    s.d.nconditions = 3;
    size_t len;
    uint8_t *file = encode_sample(&s, &len);
    SaveData d;
    CHECK_ERR(savefmt_decode(file, len, &d), SAVE_OK);
    CHECK(d.nconditions == 3 && d.conditions[1].entity == 0 && !strcmp(d.conditions[1].id, "t.mad") &&
          d.conditions[1].value == 1 && d.conditions[1].target == 2 && d.conditions[2].entity == 1 &&
          d.conditions[2].value == 99);
    savefmt_free(&d);
    free(file);
    /* refused: on a wall or no entity, unsorted, twice, pointing at itself, a wall or nothing, values, no id */
    c[2].entity = 2;
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[2].entity = 3;
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[2].entity = 1;
    c[0].entity = 1; /* 1, 0, 1 */
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[0].entity = 0;
    snprintf(c[1].id, sizeof(c[1].id), "t.slowed");
    c[1].target = 0;
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID); /* t.slowed twice on entity 0 */
    snprintf(c[1].id, sizeof(c[1].id), "t.mad");
    c[1].target = 1; /* entity 0: itself */
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[1].target = 3; /* the wall */
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[1].target = 4; /* no entity */
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[1].target = 2;
    c[2].value = 0;
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[2].value = SAVEFMT_MAX_COND_VALUE + 1;
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    c[2].value = 99;
    c[0].id[0] = '\0';
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    snprintf(c[0].id, sizeof(c[0].id), "t.slowed");
    /* at most SAVEFMT_MAX_CONDITIONS on one character */
    SaveCondition many[SAVEFMT_MAX_CONDITIONS + 1];
    for (int i = 0; i <= SAVEFMT_MAX_CONDITIONS; i++) {
        many[i] = (SaveCondition){ .entity = 0, .value = 1 };
        snprintf(many[i].id, sizeof(many[i].id), "t.c%d", i);
    }
    s.d.conditions = many;
    s.d.nconditions = SAVEFMT_MAX_CONDITIONS + 1;
    CHECK(encode_sample_err(&s) == SAVE_ERR_INVALID);
    s.d.nconditions = SAVEFMT_MAX_CONDITIONS;
    file = encode_sample(&s, &len);
    CHECK_ERR(savefmt_decode(file, len, &d), SAVE_OK);
    savefmt_free(&d);
    free(file);
    s.d.conditions = c;
    s.d.nconditions = 3;
    /* a changed condition is a changed table */
    uint8_t f1[SAVEFMT_TAG_SIZE], f2[SAVEFMT_TAG_SIZE];
    CHECK(savefmt_fingerprint(&s.d, f1));
    c[0].value = 3;
    CHECK(savefmt_fingerprint(&s.d, f2) && memcmp(f1, f2, SAVEFMT_TAG_SIZE) != 0);
    sample_free(&s);

    /* a version 12 file: no conditions */
    W st = { .n = 0 }, im = { .n = 0 };
    wimage(&im, 8, 8);
    wworld(&st, 0);
    wuv(&st, 1);
    wwall(&st, 0);
    wuv(&st, 0); /* initiative */
    wuv(&st, 0); /* current turn */
    wuv(&st, 0); /* waypoints */
    wuv(&st, 0); /* levels */
    uint8_t *f = wrap_v(&st, &im, &len, 1, 12);
    CHECK_ERR(savefmt_decode(f, len, &d), SAVE_OK);
    CHECK(d.nconditions == 0 && d.conditions == NULL);
    savefmt_free(&d);
    free(f);
    wuv(&st, 0); /* a condition count: trailing bytes in version 12 */
    f = wrap_v(&st, &im, &len, 1, 12);
    CHECK_ERR(savefmt_decode(f, len, &d), SAVE_ERR_CORRUPT);
    free(f);
    f = wrap_v(&st, &im, &len, 1, 13); /* version 13 reads it */
    CHECK_ERR(savefmt_decode(f, len, &d), SAVE_OK);
    CHECK(d.nconditions == 0);
    savefmt_free(&d);
    free(f);
}
```

Call it in `main` after `test_level_versions();`:

```c
    test_condition_versions();
```

- [ ] **Step 2: Run it to see it fail**

Run: `make build/save_test`
Expected: compile error, `SaveCondition` unknown.

- [ ] **Step 3: Update `src/savefmt.h`**

In the header comment, change `version 12` to `version 13` and add after the Version 12 lines:

```c
 * Version 13 adds the characters' conditions after the levels: a count, then per condition the character's entity
 * index, the condition's id, its value and whom it points at (0 = nobody, else entity index + 1); grouped by
 * character in entity order, oldest first (conditions.h).
```

Change the version and add the limits next to the others:

```c
#define SAVEFMT_VERSION     13
```

```c
#define SAVEFMT_MAX_CONDITIONS  10    /* per character (= CONDITIONS_MAX) */
#define SAVEFMT_MAX_COND_VALUE  99    /* = COND_VALUE_MAX */
#define SAVEFMT_COND_ID_MAX     33    /* condition ids are shorter than this (= COND_ID_MAX + 1) */
```

After the `SaveLevel` typedef add:

```c
typedef struct {
    uint32_t entity;                /* a character's index into SaveData.entities */
    char id[SAVEFMT_COND_ID_MAX];   /* the condition's id (ConditionDef.id); not checked against a table */
    int32_t value;                  /* 1..SAVEFMT_MAX_COND_VALUE */
    uint32_t target;                /* 0 = nobody, else another character's index + 1 */
} SaveCondition;
```

In `SaveData`, after `uint32_t nlevels;` add:

```c
    SaveCondition *conditions; /* version 13: grouped by entity in ascending order; per entity no (id, target) twice */
    uint32_t nconditions;
```

- [ ] **Step 4: Update `src/savefmt.c`**

In `validate`, before the final `return true;` add:

```c
    if (d->nconditions > SAVEFMT_MAX_ENTITIES * SAVEFMT_MAX_CONDITIONS) return false;
    uint32_t group = 0; /* where the current character's conditions start */
    for (uint32_t i = 0; i < d->nconditions; i++) {
        const SaveCondition *c = &d->conditions[i];
        if (c->entity >= d->nentities || d->entities[c->entity].type != SAVE_ENT_CHARACTER) return false;
        if (c->id[0] == '\0' || !str_ok(c->id, sizeof(c->id))) return false;
        if (c->value < 1 || c->value > SAVEFMT_MAX_COND_VALUE) return false;
        if (c->target && (c->target - 1 >= d->nentities || c->target - 1 == c->entity ||
                          d->entities[c->target - 1].type != SAVE_ENT_CHARACTER))
            return false;
        if (i > 0 && d->conditions[i - 1].entity > c->entity) return false;
        if (i == 0 || d->conditions[i - 1].entity != c->entity) group = i;
        if (i - group >= SAVEFMT_MAX_CONDITIONS) return false;
        for (uint32_t k = group; k < i; k++)
            if (!strcmp(d->conditions[k].id, c->id) && d->conditions[k].target == c->target) return false;
    }
```

In `write_state`, after the levels loop add:

```c
    put_uv(b, d->nconditions);
    for (uint32_t i = 0; i < d->nconditions; i++) {
        const SaveCondition *c = &d->conditions[i];
        put_uv(b, c->entity);
        put_str(b, c->id);
        put_sv(b, c->value);
        put_uv(b, c->target);
    }
```

In `read_state`, after the `if (version >= 12) { … }` block add:

```c
    if (version >= 13) {
        uint32_t nc = get_uv(&r);
        if (r.bad || nc > SAVEFMT_MAX_ENTITIES * SAVEFMT_MAX_CONDITIONS || nc > n - r.pos) return SAVE_ERR_CORRUPT;
        d->conditions = calloc(nc ? nc : 1, sizeof(*d->conditions));
        if (!d->conditions) return SAVE_ERR_INTERNAL;
        d->nconditions = nc;
        for (uint32_t i = 0; i < nc && !r.bad; i++) {
            SaveCondition *c = &d->conditions[i];
            c->entity = get_uv(&r);
            get_str(&r, c->id, sizeof(c->id));
            c->value = get_sv(&r);
            c->target = get_uv(&r);
        }
    }
```

In `savefmt_free`, after `free(d->levels);` add `free(d->conditions);`.

- [ ] **Step 5: Run the save tests**

Run: `make build/save_test && ./build/save_test`
Expected: `0 failed`.

- [ ] **Step 6: Save and load conditions in `src/save.c`**

Add `#include "conditions.h"` to the includes.

In `gather`, after the levels loop add:

```c
    size_t nc = 0;
    for (int i = 0; i < n; i++) nc += (size_t)gh->entities.items[i]->conds.count;
    d->conditions = calloc(nc ? nc : 1, sizeof(*d->conditions));
    if (!d->conditions) abort();
    for (int i = 0; i < n; i++) { /* entity order, each character's oldest first: the order the format wants */
        const Entity *e = gh->entities.items[i];
        if (e->type != ENTITY_CHARACTER) continue;
        for (int k = 0; k < e->conds.count; k++) {
            const Condition *c = &e->conds.items[k];
            const ConditionDef *def = cond_def(c->def);
            int t = c->target ? entity_index(entity_by_id(c->target)) : -1;
            if (!def || (c->target && t < 0)) continue; /* not expected: deletes remove such conditions */
            SaveCondition *s = &d->conditions[d->nconditions++];
            s->entity = (uint32_t)i;
            snprintf(s->id, sizeof(s->id), "%s", def->id);
            s->value = c->value;
            s->target = c->target ? (uint32_t)t + 1 : 0;
        }
    }
```

In `gathered_free`, after `free(g->d.levels);` add `free(g->d.conditions);`.

In `apply`, after the levels loop add:

```c
    uint32_t unknown = 0;
    for (uint32_t i = 0; i < d->nconditions; i++) {
        const SaveCondition *c = &d->conditions[i];
        Entity *e = gh->entities.items[c->entity];
        uint32_t target = c->target ? gh->entities.items[c->target - 1]->id : 0;
        if (!cond_add_loaded(&e->conds, c->id, c->value, target)) unknown++;
    }
    if (unknown) console_log("Left out %u condition%s this version doesn't know", unknown, unknown == 1 ? "" : "s");
```

(The entities were registered in file order, so `gh->entities.items[i]` is entity `i`, as the initiative code above
already relies on.)

- [ ] **Step 7: Add the size asserts to `tests/core_test.c`**

After the condition asserts from Task 2 add:

```c
_Static_assert(SAVEFMT_MAX_CONDITIONS == CONDITIONS_MAX && SAVEFMT_MAX_COND_VALUE == COND_VALUE_MAX &&
               SAVEFMT_COND_ID_MAX == COND_ID_MAX + 1, "condition limits in saves");
```

- [ ] **Step 8: README's format version**

In `README.md`, change `The format (`src/savefmt.h`, version 12;` to `The format (`src/savefmt.h`, version 13;`.

- [ ] **Step 9: Build and run everything**

Run: `make && make test`
Expected: builds; every test binary reports `0 failed`; `guides: OK`.

- [ ] **Step 10: Commit**

```bash
git add src/savefmt.h src/savefmt.c src/save.c tests/save_test.c tests/core_test.c README.md
git commit -m "Save format 13: the characters' conditions after the levels

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 4: Asking and sending (`cond_request.c`)

**Files:**
- Create: `src/cond_request.h`, `src/cond_request.c`
- Modify: `Makefile`, `tests/core_stubs.c`
- Test: `tests/core_test.c`

- [ ] **Step 1: Add the `console_confirm` stub to `tests/core_stubs.c`**

After the `console_answer` stub add:

```c
/* console_confirm (console.c) for cond_request.c: the question waits for stub_confirm_reply */
char stub_confirm_q[512];
ConfirmFn stub_confirm_fn; /* NULL = no question open */
void *stub_confirm_ctx;
bool stub_confirm_busy;    /* another question is open: console_confirm refuses */
bool console_confirm(const char *question, ConfirmFn fn, void *ctx) {
    if (stub_confirm_busy || stub_confirm_fn) return false;
    snprintf(stub_confirm_q, sizeof(stub_confirm_q), "%s", question);
    stub_confirm_fn = fn;
    stub_confirm_ctx = ctx;
    return true;
}
void stub_confirm_reply(bool yes) {
    ConfirmFn fn = stub_confirm_fn;
    stub_confirm_fn = NULL;
    if (fn) fn(yes, stub_confirm_ctx);
}
```

- [ ] **Step 2: Write the failing test**

In `tests/core_test.c`, add `#include "cond_request.h"` after `#include "conditions.h"`, and next to `extern char
stub_last_log[1024];`:

```c
extern char stub_confirm_q[512];
extern ConfirmFn stub_confirm_fn;
extern bool stub_confirm_busy;
void stub_confirm_reply(bool yes);
```

Add the test after `test_condition_ops`:

```c
static void test_condition_questions(void) {
    reset_table();
    stub_client = false;
    cond_use_defs(TEST_CONDS, TC_N);
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    Entity *cid = add_character((Hex){ 0, 4 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    snprintf(cid->name, sizeof(cid->name), "Cid");
    /* Focused 1 opposes Frightened 1 -> Bob and Confused 2: it asks about the oldest */
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0));
    CHECK(stub_confirm_fn && !strcmp(stub_confirm_q, "Mao gains Focused 1: cancel Frightened 1 → Bob first? (y/n)"));
    CHECK(mao->conds.count == 2); /* nothing sent yet */
    stub_confirm_reply(false);    /* no: the other one, without asking */
    CHECK(!stub_confirm_fn && cond_of(&mao->conds, TC_CONFUSED, 0).value == 1 &&
          cond_of(&mao->conds, TC_FRIGHTENED, bob->id).value == 1);
    /* yes: Frightened goes */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0));
    stub_confirm_reply(true);
    CHECK(!stub_confirm_fn && mao->conds.count == 1 && cond_of(&mao->conds, TC_CONFUSED, 0).value == 2);
    /* Focused 4: after the first one only one is left, so one question is enough */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 4, 0));
    stub_confirm_reply(true);
    CHECK(!stub_confirm_fn && mao->conds.count == 1 && cond_of(&mao->conds, TC_FOCUSED, 0).value == 1);
    /* three: no, then yes on the second */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 1, 0, NULL, 0);
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, cid->id, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0));
    stub_confirm_reply(false);
    CHECK(stub_confirm_fn && strstr(stub_confirm_q, "cancel Confused 1 first?"));
    stub_confirm_reply(true);
    CHECK(!stub_confirm_fn && mao->conds.count == 2 && cond_index(&mao->conds, TC_CONFUSED, 0) < 0);
    /* one opposing condition, or none: no question */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0) && !stub_confirm_fn &&
          cond_of(&mao->conds, TC_CONFUSED, 0).value == 1);
    CHECK(cond_gain_request(mao->id, TC_HUNGRY, 2, 0) && !stub_confirm_fn &&
          cond_of(&mao->conds, TC_HUNGRY, 0).value == 2);
    /* a boolean the character has: nothing to ask */
    cond_gain(&mao->conds, TC_PRONE, 1, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_PRONE, 1, 0) && !stub_confirm_fn);
    /* another question is open: nothing happens */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    stub_confirm_busy = true;
    CHECK(!cond_gain_request(mao->id, TC_FOCUSED, 1, 0) && !strcmp(stub_last_log, "Answer the open question first"));
    CHECK(mao->conds.count == 2);
    stub_confirm_busy = false;
    /* the character was deleted while the question was open */
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0) && stub_confirm_fn);
    entity_delete(mao);
    stub_confirm_reply(true);
    CHECK(!strcmp(stub_last_log, "That character no longer exists"));
    /* a player and someone else's character: refused before any question */
    stub_client = true;
    CHECK(!cond_gain_request(bob->id, TC_FOCUSED, 1, 0) && !strcmp(stub_last_log, "Not your character"));
    CHECK(!cond_set_request(bob->id, TC_HUNGRY, 1, 0) && !strcmp(stub_last_log, "Not your character"));
    stub_client = false;
    /* set: straight away */
    CHECK(cond_set_request(bob->id, TC_HUNGRY, 3, 0) && cond_of(&bob->conds, TC_HUNGRY, 0).value == 3);
    cond_use_defs(NULL, 0);
    reset_table();
}
```

Call it in `main` after `test_condition_ops();`.

- [ ] **Step 3: Run it to see it fail**

Run: `make build/core_test`
Expected: compile error, `cond_request.h` not found.

- [ ] **Step 4: Write `src/cond_request.h`**

```c
/* Giving and changing conditions from the conditions popups (cond_ui.h) and :cd. A gain that would cancel against
 * more than one condition the character has first asks, with yes/no questions (console_confirm: the question card
 * and the console's input line), which one it cancels first, oldest first ("No" goes to the next; the last one is
 * picked without asking); then it sends one OP_CONDITION with that order. */
#ifndef TOH_COND_REQUEST_H
#define TOH_COND_REQUEST_H

#include "app.h"

bool cond_may_change(const Entity *e); /* offline and on the host: yes; a player: their own characters */
/* Gives character id the condition (def, value, target). false (logged why) if it couldn't start: the character is
 * gone or not yours, or a question is open already. The op's refusals are logged by ops_submit. */
bool cond_gain_request(uint32_t id, int def, int value, uint32_t target);
/* Sets its value (0 removes it), cancelling nothing. false (logged why) as above. */
bool cond_set_request(uint32_t id, int def, int value, uint32_t target);

#endif
```

- [ ] **Step 5: Write `src/cond_request.c`**

```c
/* Asking which condition to cancel first, and sending OP_CONDITION (see cond_request.h). */
#include "cond_request.h"

#include "conditions.h"
#include "ops.h"
#include "session.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

#define TEXT_MAX (CHAR_NAME_MAX + COND_NAME_MAX + 40)

static struct {
    bool active; /* a gain is waiting for answers */
    uint32_t id, target;
    int def, value;
    ConditionKey order[CONDITIONS_MAX]; /* chosen so far */
    int norder;
    ConditionKey cand[CONDITIONS_MAX]; /* the ones it could cancel next, oldest first */
    char candText[CONDITIONS_MAX][TEXT_MAX];
    int ncand, asking; /* the question is about cand[asking] */
} R;

bool cond_may_change(const Entity *e) {
    if (!e) return false;
    return !session_is_client() || (e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0);
}

static void submit(void) {
    Op op = { .type = OP_CONDITION, .id = R.id, .action = R.def, .value = R.value, .target = R.target,
              .healthMode = COND_GAIN };
    for (int i = 0; i < R.norder; i++) {
        da_push(&op.values, (double)R.order[i].def);
        da_push(&op.values, (double)R.order[i].target);
    }
    R.active = false;
    ops_submit(&op); /* refused: it logged why (a toast shows it) */
    op_free(&op);
}

static bool step(void);

static void answered(bool yes, void *ctx) {
    (void)ctx;
    if (!R.active) return;
    if (yes || R.asking + 2 == R.ncand) { /* yes, or no and only the last one is left: it goes first */
        R.order[R.norder++] = R.cand[yes ? R.asking : R.ncand - 1];
        R.asking = 0;
    } else {
        R.asking++; /* no: ask about the next one */
    }
    step();
}

static bool ask(void) {
    const Entity *e = entity_by_id(R.id);
    char name[CHAR_NAME_MAX + 16], gained[TEXT_MAX], q[3 * TEXT_MAX];
    entity_display_name(e, name, sizeof(name));
    Condition g = { R.def, R.value, R.target };
    cond_text(&g, gained, sizeof(gained));
    snprintf(q, sizeof(q), "%s gains %s: cancel %s first? (y/n)", name, gained, R.candText[R.asking]);
    if (console_confirm(q, answered, NULL)) return true;
    R.active = false;
    console_log("Answer the open question first");
    return false;
}

/* Works out what is left after the chosen order; sends the op, or asks about cand[R.asking]. */
static bool step(void) {
    Entity *e = entity_by_id(R.id);
    if (!e) {
        R.active = false;
        console_log("That character no longer exists");
        return false;
    }
    ConditionList copy = e->conds;
    const ConditionDef *d = cond_def(R.def);
    bool has_boolean = d && d->kind == COND_BOOLEAN && cond_index(&copy, R.def, R.target) >= 0;
    if (has_boolean || R.norder >= CONDITIONS_MAX ||
        cond_cancel(&copy, R.def, R.value, R.target, R.order, R.norder, true) == 0) {
        submit();
        return true;
    }
    R.ncand = cond_candidates(&copy, R.def, R.target, R.cand);
    if (R.ncand < 2) {
        submit();
        return true;
    }
    if (R.asking >= R.ncand) R.asking = 0; /* the list changed while the question was open */
    for (int i = 0; i < R.ncand; i++)
        cond_text(&copy.items[cond_index(&copy, R.cand[i].def, R.cand[i].target)], R.candText[i],
                  sizeof(R.candText[i]));
    return ask();
}

bool cond_gain_request(uint32_t id, int def, int value, uint32_t target) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER) {
        console_log("That character no longer exists");
        return false;
    }
    if (!cond_may_change(e)) {
        console_log("Not your character");
        return false;
    }
    if (R.active) {
        console_log("Answer the open question first");
        return false;
    }
    memset(&R, 0, sizeof(R));
    R.active = true;
    R.id = id;
    R.def = def;
    R.value = value;
    R.target = target;
    return step();
}

bool cond_set_request(uint32_t id, int def, int value, uint32_t target) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER) {
        console_log("That character no longer exists");
        return false;
    }
    if (!cond_may_change(e)) {
        console_log("Not your character");
        return false;
    }
    Op op = { .type = OP_CONDITION, .id = id, .action = def, .value = value, .target = target,
              .healthMode = COND_SET };
    bool ok = ops_submit(&op) == OPR_OK; /* refused: it logged why */
    op_free(&op);
    return ok;
}
```

- [ ] **Step 6: Add the file to `Makefile`**

In `CORE_SRC`, append ` src/cond_request.c` after `src/conditions.c`.

- [ ] **Step 7: Run the tests**

Run: `make && make test`
Expected: `0 failed` everywhere; `guides: OK`. (The game links `console_confirm` from `console.c`.)

- [ ] **Step 8: Commit**

```bash
git add src/cond_request.h src/cond_request.c Makefile tests/core_stubs.c tests/core_test.c
git commit -m "Conditions: ask which opposing condition to cancel first, then send OP_CONDITION

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 5: `:cd` (commands and console)

**Files:**
- Modify: `src/commands.h`, `src/commands.c`, `src/console.c`
- Test: `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

Add after `test_condition_questions`:

```c
static void test_condition_commands(void) {
    reset_table();
    stub_client = false;
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, mao->id);
    /* the game's empty table */
    cond_use_defs(NULL, 0);
    cmd_condition_list();
    CHECK(!strcmp(stub_last_log, "There are no conditions"));
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, NULL) && !strcmp(stub_last_log, "There are no conditions"));
    cmd_condition_report();
    CHECK(!strcmp(stub_last_log, "Mao: no conditions"));
    /* the test table */
    cond_use_defs(TEST_CONDS, TC_N);
    cmd_condition_list();
    CHECK(!strcmp(stub_last_log, "fed: Fed (just there)")); /* the last line */
    CHECK(cmd_condition(COND_GAIN, "hungry", 2, NULL) && cond_of(&mao->conds, TC_HUNGRY, 0).value == 2);
    CHECK(!strcmp(stub_last_log, "Mao: Hungry 2"));
    CHECK(!cmd_condition(COND_GAIN, "nope", 1, NULL) &&
          !strcmp(stub_last_log, "No condition \"nope\" (:cd list shows them)"));
    CHECK(!cmd_condition(COND_GAIN, "mad", 1, NULL) && !strcmp(stub_last_log, "Mad points at a character: add to <character>"));
    CHECK(!cmd_condition(COND_GAIN, "mad", 1, "Nobody") && !strcmp(stub_last_log, "No character named \"Nobody\""));
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, "Bob") && !strcmp(stub_last_log, "Hungry doesn't point at a character"));
    CHECK(!cmd_condition(COND_GAIN, "fed", 2, NULL) && !strcmp(stub_last_log, "Fed has no value: leave the number out"));
    CHECK(!cmd_condition(COND_SET, "fed", 2, NULL) && !strcmp(stub_last_log, "Fed is there (1) or not (0)"));
    CHECK(!cmd_condition(COND_GAIN, "hungry", 0, NULL) &&
          !strcmp(stub_last_log, "The value is a whole number from 1 to 99"));
    CHECK(!cmd_condition(COND_SET, "hungry", 100, NULL) &&
          !strcmp(stub_last_log, "The value is a whole number from 0 to 99"));
    CHECK(cmd_condition(COND_GAIN, "mad", 1, "bob") && cond_index(&mao->conds, TC_MAD, bob->id) >= 0);
    CHECK(cmd_condition(COND_SET, "hungry", 5, NULL) && cond_of(&mao->conds, TC_HUNGRY, 0).value == 5);
    CHECK(cmd_condition(COND_SET, "mad", 0, "Bob") && cond_index(&mao->conds, TC_MAD, bob->id) < 0);
    cmd_condition_report();
    CHECK(!strcmp(stub_last_log, "Mao: Hungry 5"));
    /* two characters with that name */
    snprintf(bob->name, sizeof(bob->name), "Mao");
    Entity *cid = add_character((Hex){ 0, 4 }, 3, "");
    snprintf(cid->name, sizeof(cid->name), "Cid");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, cid->id);
    CHECK(!cmd_condition(COND_GAIN, "mad", 1, "Mao") && !strcmp(stub_last_log, "More than one character is named \"Mao\""));
    /* one character only */
    da_push(&app.selectedEntities, bob->id);
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, NULL) && !strcmp(stub_last_log, "Select only one character"));
    da_clear(&app.selectedEntities);
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, NULL) && !strcmp(stub_last_log, "Select one character first"));
    cond_use_defs(NULL, 0);
    reset_table();
}
```

Call it in `main` after `test_condition_questions();`.

- [ ] **Step 2: Run it to see it fail**

Run: `make build/core_test`
Expected: compile error, `cmd_condition` unknown.

- [ ] **Step 3: Declare the commands in `src/commands.h`**

Before `#endif` add:

```c
/* ---- conditions (conditions.h; on the one selected character: the GM, or a player on their own) ---- */
void cmd_condition_report(void); /* :cd: logs the selected character's conditions */
void cmd_condition_list(void);   /* :cd list: the table, one line each ("hungry: Hungry (a value)") */
/* :cd add (COND_GAIN) / set and remove (COND_SET, remove: value 0). key: the condition's key; target: the name of the
 * character a pointed condition points at, NULL = none. Logs why not and returns false when it can't start. */
bool cmd_condition(int mode, const char *key, int value, const char *target);
```

- [ ] **Step 4: Write them at the end of `src/commands.c`**

Add `#include "conditions.h"` and `#include "cond_request.h"` to the includes, then append:

```c
/* ---- conditions ---- */

/* The one selected character, or NULL after logging why. */
static Entity *one_selected_character(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    Entity *found = NULL;
    int n = 0;
    for (int i = 0; i < sel.count; i++)
        if (sel.items[i]->type == ENTITY_CHARACTER) {
            found = sel.items[i];
            n++;
        }
    da_free(&sel);
    if (n == 0) console_log("Select one character first");
    else if (n > 1) console_log("Select only one character");
    return n == 1 ? found : NULL;
}

void cmd_condition_report(void) {
    Entity *e = one_selected_character();
    if (!e) return;
    char t[600];
    cond_list_text(e, t, sizeof(t));
    console_log("%s", t);
}

void cmd_condition_list(void) {
    if (cond_def_count() == 0) {
        console_log("There are no conditions");
        return;
    }
    for (int i = 0; i < cond_def_count(); i++) {
        const ConditionDef *d = cond_def(i);
        console_log("%s: %s (%s%s)", d->key, d->name, d->kind == COND_VALUE ? "a value" : "just there",
                    d->pointed ? ", points at a character" : "");
    }
}

/* The character with that name (ASCII case ignored); NULL after logging why. */
static Entity *character_named(const char *name) {
    Entity *found = NULL;
    int n = 0;
    for (int i = 0; i < gh->entities.count; i++) {
        Entity *e = gh->entities.items[i];
        if (e->type != ENTITY_CHARACTER) continue;
        char shown[CHAR_NAME_MAX + 16];
        entity_display_name(e, shown, sizeof(shown));
        if (strcasecmp(shown, name) == 0) {
            found = e;
            n++;
        }
    }
    if (n == 0) console_log("No character named \"%s\"", name);
    else if (n > 1) console_log("More than one character is named \"%s\"", name);
    return n == 1 ? found : NULL;
}

bool cmd_condition(int mode, const char *key, int value, const char *target) {
    if (cond_def_count() == 0) {
        console_log("There are no conditions");
        return false;
    }
    Entity *e = one_selected_character();
    if (!e) return false;
    int def = cond_find_key(key);
    if (def < 0) {
        console_log("No condition \"%s\" (:cd list shows them)", key);
        return false;
    }
    const ConditionDef *d = cond_def(def);
    uint32_t to = 0;
    if (d->pointed) {
        if (!target) {
            console_log("%s points at a character: add to <character>", d->name);
            return false;
        }
        Entity *t = character_named(target);
        if (!t) return false;
        to = t->id;
    } else if (target) {
        console_log("%s doesn't point at a character", d->name);
        return false;
    }
    bool gain = mode == COND_GAIN;
    if (d->kind == COND_BOOLEAN && gain && value != 1) {
        console_log("%s has no value: leave the number out", d->name);
        return false;
    }
    if (d->kind == COND_BOOLEAN && !gain && value != 0 && value != 1) {
        console_log("%s is there (1) or not (0)", d->name);
        return false;
    }
    if (value < (gain ? 1 : 0) || value > COND_VALUE_MAX) {
        console_log("The value is a whole number from %d to %d", gain ? 1 : 0, COND_VALUE_MAX);
        return false;
    }
    return gain ? cond_gain_request(e->id, def, value, to) : cond_set_request(e->id, def, value, to);
}
```

Note: `cmd_condition` returns true when the gain started; with a question open the op is sent after the answers.
(`EntityList`, `da_free` and `collect_selected_entities` already exist in `commands.c`; the new code comes after
`collect_selected_entities`, so no forward declaration is needed.)

- [ ] **Step 5: The console in `src/console.c`**

Add `#include "conditions.h"` to the includes.

Add `{ "condition", ":cd" },` to `ARGS_HELP` after `{ "level", ":lv" },`, and after `ARGS_LEVEL` add:

```c
static const ArgDef ARGS_CONDITION[] = { { "list", "l" }, { "add", "a" }, { "set", "s" }, { "remove", "r" },
                                         { NULL, NULL } };
```

In `COMMANDS`, change the last line to:

```c
    { "party", ":party", NULL },          { "testmode", ":tm", ARGS_ON_OFF }, { "level", ":lv", ARGS_LEVEL },
    { "condition", ":cd", ARGS_CONDITION },
```

After `teleport_suggestions` add:

```c
/* :cd add|set|remove: the conditions' keys, then "to" */
static void condition_suggestions(char **words, int pos, const char *prefix) {
    const char *s = words[1];
    bool named = !strcasecmp(s, "add") || !strcasecmp(s, "a") || !strcasecmp(s, "set") || !strcasecmp(s, "s") ||
                 !strcasecmp(s, "remove") || !strcasecmp(s, "r");
    if (!named) return;
    if (pos == 2)
        for (int i = 0; i < cond_def_count(); i++) suggest_if_prefix(cond_def(i)->key, prefix);
    else
        suggest_if_prefix("to", prefix);
}
```

In `get_suggestions`, after the `tp` block add:

```c
    if (pos > 1 && (!strcasecmp(words[0], ":cd") || !strcasecmp(words[0], "condition"))) {
        condition_suggestions(words, pos, trailing_space ? "" : words[nwords - 1]);
        return;
    }
```

After `cmd_level` add:

```c
/* :cd [list | add <condition> [n] [to <character>] | set <condition> <n> [to <character>] |
 *      remove <condition> [to <character>]] */
static void cmd_condition_line(Args *a) {
    if (a->argc == 1) {
        cmd_condition_report();
        return;
    }
    const char *sub = a->argv[1];
    if (a->argc == 2 && (!strcmp(sub, "list") || !strcmp(sub, "l"))) {
        cmd_condition_list();
        return;
    }
    bool add = !strcmp(sub, "add") || !strcmp(sub, "a"), set = !strcmp(sub, "set") || !strcmp(sub, "s"),
         rem = !strcmp(sub, "remove") || !strcmp(sub, "r");
    if ((add || set || rem) && a->argc >= 3) {
        int to = -1;
        for (int i = 3; i < a->argc && to < 0; i++)
            if (!strcmp(a->argv[i], "to")) to = i;
        int end = to < 0 ? a->argc : to; /* the words before "to" */
        char target[CONSOLE_TEXT_MAX] = "";
        for (int i = to + 1; to >= 0 && i < a->argc; i++) /* the rest is the name: "to Mao Clausewitz" */
            snprintf(target + strlen(target), sizeof(target) - strlen(target), "%s%s", target[0] ? " " : "",
                     a->argv[i]);
        int value = rem ? 0 : 1;
        bool ok = end == 3 ? !set : end == 4 && !rem && parse_int_arg(a->argv[3], &value);
        if (ok && (to < 0 || target[0])) {
            cmd_condition(add ? COND_GAIN : COND_SET, a->argv[2], value, to >= 0 ? target : NULL);
            return;
        }
    }
    console_log("Usage: :cd [list | add <condition> [n] [to <character>] | set <condition> <n> [to <character>] | "
                "remove <condition> [to <character>]]");
}
```

In the help function, before `} else {` (the one that prints "Available commands:") add:

```c
    } else if (!strcmp(arg, "condition") || !strcmp(arg, ":cd")) {
        console_log(":cd or condition # The selected character's conditions");
        console_log(":cd list # The conditions there are, with the word to type for each");
        console_log(":cd add <condition> [n] [to <character>] # Give it, with value n (1 if left out);");
        console_log("  opposing conditions cancel, and a question asks which goes first when several could");
        console_log(":cd set <condition> <n> [to <character>] # Set its value without cancelling anything; 0 removes it");
        console_log(":cd remove <condition> [to <character>] # Take it away");
```

and after `console_log(":lv or level      # …");` in the list add:

```c
        console_log(":cd or condition  # Conditions of the selected character");
```

In the dispatch, after the `level` line add:

```c
    else if (!strcmp(cmd, "condition") || !strcmp(cmd, ":cd"))  cmd_condition_line(&a);
```

- [ ] **Step 6: Run the tests**

Run: `make && make test`
Expected: `0 failed`; the guides check now fails with `gmcontrols.md does not name :cd` and `README.md does not name
:cd`. That is expected until Task 8; to keep this commit green, do Task 8's Step 4 (the console index row in
`gmcontrols.md`) and Step 6 (the README line) now, then run `make test` again: `guides: OK`.

- [ ] **Step 7: Commit**

```bash
git add src/commands.h src/commands.c src/console.c tests/core_test.c gmcontrols.md README.md
git commit -m ":cd: list, add, set and remove a selected character's conditions

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 6: The Conditions card, the Add popup and the sheet's button (`cond_ui.c`)

**Files:**
- Create: `src/cond_ui.h`, `src/cond_ui.c`
- Modify: `src/sheet_ui.c`, `Makefile`
- Test: `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

Add `#include "cond_ui.h"` after `#include "cond_request.h"` in `tests/core_test.c`, and the test after
`test_condition_commands`:

```c
static void test_condition_ui(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "alice");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    /* the game's empty table: Add is greyed out */
    cond_use_defs(NULL, 0);
    cond_ui_open(mao->id, 100, 100);
    panel_update(false);
    CHECK(panel_find(COND_PANEL));
    CHECK(t_click(COND_PANEL, "cd.add") && !panel_find(COND_ADD_PANEL));
    panel_close_all();
    panel_flush();
    /* Hungry 2: Add…, Hungry, + once, Add */
    cond_use_defs(TEST_CONDS, TC_N);
    cond_ui_open(mao->id, 100, 100);
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.add") && panel_find(COND_ADD_PANEL));
    panel_update(false);
    CHECK(t_click(COND_ADD_PANEL, "ca.7") && !panel_find(COND_ADD_PANEL) && panel_find(COND_GAIN_PANEL));
    panel_update(false);
    CHECK(t_click(COND_GAIN_PANEL, "cg.n.plus"));
    panel_update(false);
    CHECK(t_click(COND_GAIN_PANEL, "cg.ok") && !panel_find(COND_GAIN_PANEL));
    CHECK(mao->conds.count == 1 && mao->conds.items[0].def == TC_HUNGRY && mao->conds.items[0].value == 2);
    /* a pointed one: Mad, then Bob (the only other character) */
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.add"));
    panel_update(false);
    CHECK(t_click(COND_ADD_PANEL, "ca.6"));
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(COND_GAIN_PANEL, "cg.n", &r) && !panel_part_rect(COND_GAIN_PANEL, "cg.ok", &r));
    CHECK(t_click(COND_GAIN_PANEL, "cg.t.0") && !panel_find(COND_GAIN_PANEL));
    CHECK(mao->conds.count == 2 && mao->conds.items[1].def == TC_MAD && mao->conds.items[1].target == bob->id);
    /* the rows follow: + on Hungry, then Remove Mad */
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.s.0.plus") && mao->conds.items[0].value == 3);
    panel_update(false);
    CHECK(!panel_part_rect(COND_PANEL, "cd.s.1", &r)); /* Mad has no value */
    CHECK(t_click(COND_PANEL, "cd.x.1") && mao->conds.count == 1);
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.close") && !panel_find(COND_PANEL));
    panel_flush();
    /* a player and someone else's character: the list only */
    stub_client = true;
    cond_ui_open(bob->id, 100, 100);
    panel_update(false);
    CHECK(panel_find(COND_PANEL) && !panel_part_rect(COND_PANEL, "cd.add", &r));
    panel_close_all();
    panel_flush();
    /* their own: Remove works (sent to the host: the stub doesn't apply it) */
    cond_ui_open(mao->id, 100, 100);
    panel_update(false);
    CHECK(panel_part_rect(COND_PANEL, "cd.x.0", &r) && panel_part_rect(COND_PANEL, "cd.add", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    /* the sheet's button opens it */
    sheet_ui_open(mao->id);
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.conds") && panel_find(COND_PANEL));
    panel_close_all();
    panel_flush();
    cond_use_defs(NULL, 0);
    reset_table();
}
```

Call it in `main` after `test_condition_commands();`.

- [ ] **Step 2: Run it to see it fail**

Run: `make build/core_test`
Expected: compile error, `cond_ui.h` not found.

- [ ] **Step 3: Write `src/cond_ui.h`**

```c
/* The conditions popups (panel.h): the Conditions card of one character (its conditions with − / + and Remove, and
 * Add…), the Add popup (one button per condition) and the gain popup (the value, or the character it points at).
 * The sheet's Conditions… button and the HUD's condition chips open the card. Changes go through cond_request.h. */
#ifndef TOH_COND_UI_H
#define TOH_COND_UI_H

#include "hud.h"

#define COND_PANEL "conditions"
#define COND_ADD_PANEL "cond.add"
#define COND_GAIN_PANEL "cond.gain"

/* The card of character id with its top left corner near x, y (kept inside the window). */
void cond_ui_open(uint32_t id, float x, float y);

#endif
```

- [ ] **Step 4: Write `src/cond_ui.c`**

```c
/* The conditions popups (see cond_ui.h). */
#include "cond_ui.h"

#include "app.h"
#include "cond_request.h"
#include "conditions.h"
#include "ops.h"
#include "panel.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* ---- the Conditions card ---- */

static const char *const L_KEYS[CONDITIONS_MAX] = { "cd.l.0", "cd.l.1", "cd.l.2", "cd.l.3", "cd.l.4",
                                                    "cd.l.5", "cd.l.6", "cd.l.7", "cd.l.8", "cd.l.9" };
static const char *const S_KEYS[CONDITIONS_MAX] = { "cd.s.0", "cd.s.1", "cd.s.2", "cd.s.3", "cd.s.4",
                                                    "cd.s.5", "cd.s.6", "cd.s.7", "cd.s.8", "cd.s.9" };
static const char *const X_KEYS[CONDITIONS_MAX] = { "cd.x.0", "cd.x.1", "cd.x.2", "cd.x.3", "cd.x.4",
                                                    "cd.x.5", "cd.x.6", "cd.x.7", "cd.x.8", "cd.x.9" };
_Static_assert(CONDITIONS_MAX == 10, "one key per row");

static const HudElement HEAD[] = { { .type = HUD_LABEL, .key = "cd.head", .width = 400, .lines = 2 } };
static HudElement cond_el[CONDITIONS_MAX][3];
static HudElement foot_el[3];
static HudRow rows[CONDITIONS_MAX + 2]; /* the header, a row per condition, the buttons: HUD_MAX_ROWS */

static struct {
    uint32_t id;
    int n, defs[CONDITIONS_MAX]; /* what the rows were built for */
    bool can;
} U;

static void add_open(float x, float y);

static int build(const Entity *e, bool can) {
    int r = 0;
    rows[r++] = (HudRow){ HEAD, 1 };
    U.n = e->conds.count;
    U.can = can;
    for (int i = 0; i < U.n; i++) {
        const ConditionDef *d = cond_def(e->conds.items[i].def);
        bool value = d && d->kind == COND_VALUE;
        U.defs[i] = e->conds.items[i].def;
        int k = 0;
        cond_el[i][k++] = (HudElement){ .type = HUD_LABEL, .key = L_KEYS[i], .width = 190 };
        if (can && value)
            cond_el[i][k++] = (HudElement){ .type = HUD_STEPPER, .key = S_KEYS[i], .accent = HUD_ACCENT_VIOLET,
                                            .width = 112 };
        if (can)
            cond_el[i][k++] = (HudElement){ .type = HUD_BUTTON, .key = X_KEYS[i], .accent = HUD_ACCENT_RED,
                                            .label = "Remove", .width = 82 };
        rows[r++] = (HudRow){ cond_el[i], k };
    }
    int k = 0;
    if (can)
        foot_el[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cd.add", .accent = HUD_ACCENT_VIOLET,
                                     .label = "Add…", .width = 120 };
    foot_el[k++] = (HudElement){ .type = HUD_LABEL, .key = "cd.gap", .width = 10 };
    foot_el[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cd.close", .accent = HUD_ACCENT_GREEN,
                                 .label = "Close", .width = 90 };
    rows[r++] = (HudRow){ foot_el, k };
    return r;
}

static bool changed(const Entity *e, bool can) {
    if (U.n != e->conds.count || U.can != can) return true;
    for (int i = 0; i < U.n; i++)
        if (U.defs[i] != e->conds.items[i].def) return true;
    return false;
}

static void publish(Panel *p) {
    Entity *e = entity_by_id(U.id);
    if (!e || e->type != ENTITY_CHARACTER) {
        panel_close(p);
        return;
    }
    bool can = cond_may_change(e);
    if (changed(e, can)) panel_set_rows(p, rows, build(e, can));
    char t[HUD_LABEL_MAX];
    cond_list_text(e, t, sizeof(t));
    hud_set_label("cd.head", t);
    for (int i = 0; i < e->conds.count; i++) {
        const Condition *c = &e->conds.items[i];
        cond_text(c, t, sizeof(t));
        hud_set_label(L_KEYS[i], t);
        hud_set_stepper(S_KEYS[i], "", c->value, 1, COND_VALUE_MAX);
        hud_set_button(X_KEYS[i], "Remove", true, NULL);
    }
    const char *why = cond_def_count() == 0                 ? "There are no conditions to add"
                      : e->conds.count >= CONDITIONS_MAX ? ops_result_text(OPR_TOO_MANY_CONDITIONS)
                                                         : NULL;
    hud_set_button("cd.add", "Add…", why == NULL, why);
    hud_set_button("cd.close", "Close", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    (void)p;
    const char *k = ev->key ? ev->key : "";
    Entity *e = entity_by_id(U.id);
    if (!e) return;
    for (int i = 0; i < e->conds.count; i++) {
        Condition c = e->conds.items[i];
        if (ev->type == HUD_EV_STEP && !strcmp(k, S_KEYS[i])) {
            int v = c.value + ev->value;
            if (v >= 1 && v <= COND_VALUE_MAX) cond_set_request(U.id, c.def, v, c.target);
            return;
        }
        if (ev->type == HUD_EV_BUTTON && !strcmp(k, X_KEYS[i])) {
            cond_set_request(U.id, c.def, 0, c.target);
            return;
        }
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "cd.add")) {
        HudRect r;
        if (panel_part_rect(COND_PANEL, "cd.add", &r)) add_open(r.x, r.y + r.h + 4);
    } else if (!strcmp(k, "cd.close")) {
        panel_close_id(COND_PANEL);
    }
}

void cond_ui_open(uint32_t id, float x, float y) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER) return;
    U.id = id;
    PanelDef def = { .id = COND_PANEL, .rows = rows, .nrows = build(e, cond_may_change(e)), .place = HUD_PLACE_AT,
                     .x = x, .y = y, .title = "Conditions", .closable = true, .cancelKey = "cd.close",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}

/* ---- the gain popup: the value, or the character it points at ---- */

#define TARGETS_MAX 24 /* 8 rows of 3 */
static const char *const T_KEYS[TARGETS_MAX] = {
    "cg.t.0",  "cg.t.1",  "cg.t.2",  "cg.t.3",  "cg.t.4",  "cg.t.5",  "cg.t.6",  "cg.t.7",
    "cg.t.8",  "cg.t.9",  "cg.t.10", "cg.t.11", "cg.t.12", "cg.t.13", "cg.t.14", "cg.t.15",
    "cg.t.16", "cg.t.17", "cg.t.18", "cg.t.19", "cg.t.20", "cg.t.21", "cg.t.22", "cg.t.23",
};
static const HudElement G_HEAD[] = { { .type = HUD_LABEL, .key = "cg.head", .width = 430 } };
static const HudElement G_VALUE[] = { { .type = HUD_STEPPER, .key = "cg.n", .accent = HUD_ACCENT_VIOLET,
                                        .width = 160 } };
static const HudElement G_AT[] = { { .type = HUD_LABEL, .key = "cg.at", .width = 430 } };
static HudElement g_targets[TARGETS_MAX];
static HudElement g_foot[3];
static HudRow g_rows[HUD_MAX_ROWS];

static struct {
    uint32_t id;
    int def, value, ntargets;
    uint32_t targets[TARGETS_MAX];
} G;

static int by_name(const void *a, const void *b) {
    char na[CHAR_NAME_MAX + 16], nb[CHAR_NAME_MAX + 16];
    entity_display_name(entity_by_id(*(const uint32_t *)a), na, sizeof(na));
    entity_display_name(entity_by_id(*(const uint32_t *)b), nb, sizeof(nb));
    return strcasecmp(na, nb);
}

static void gain_publish(Panel *p) {
    Entity *e = entity_by_id(G.id);
    const ConditionDef *d = cond_def(G.def);
    if (!e || !d) {
        panel_close(p);
        return;
    }
    char name[CHAR_NAME_MAX + 16], t[HUD_LABEL_MAX];
    entity_display_name(e, name, sizeof(name));
    snprintf(t, sizeof(t), "%s gains %s", name, d->name);
    hud_set_label("cg.head", t);
    hud_set_stepper("cg.n", "Value", G.value, 1, COND_VALUE_MAX);
    hud_set_label("cg.at", G.ntargets ? "Pointed at:" : "No other character on the table");
    for (int i = 0; i < G.ntargets; i++) {
        const Entity *te = entity_by_id(G.targets[i]);
        char tn[CHAR_NAME_MAX + 16] = "(deleted)";
        if (te) entity_display_name(te, tn, sizeof(tn));
        hud_set_button(T_KEYS[i], tn, te != NULL, "That character no longer exists");
    }
    hud_set_button("cg.ok", "Add", true, NULL);
    hud_set_button("cg.cancel", "Cancel", true, NULL);
}

static void gain_event(Panel *p, const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_STEP && !strcmp(k, "cg.n")) {
        int v = G.value + ev->value;
        if (v >= 1 && v <= COND_VALUE_MAX) G.value = v;
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "cg.cancel")) {
        panel_close(p);
        return;
    }
    uint32_t target = 0;
    bool go = !strcmp(k, "cg.ok");
    for (int i = 0; i < G.ntargets && !go; i++)
        if (!strcmp(k, T_KEYS[i])) {
            target = G.targets[i];
            go = true;
        }
    if (!go) return;
    uint32_t id = G.id;
    int def = G.def, value = G.value;
    panel_close(p);
    cond_gain_request(id, def, value, target); /* may ask questions first */
}

static void gain_open(int def, float x, float y) {
    const ConditionDef *d = cond_def(def);
    if (!d) return;
    G.id = U.id;
    G.def = def;
    G.value = 1;
    G.ntargets = 0;
    if (d->pointed) { /* every other character, by name; the first TARGETS_MAX */
        DA(uint32_t) all = { 0 };
        for (int i = 0; i < gh->entities.count; i++) {
            const Entity *t = gh->entities.items[i];
            if (t->type == ENTITY_CHARACTER && t->id != G.id) da_push(&all, t->id);
        }
        if (all.count > 1) qsort(all.items, (size_t)all.count, sizeof(uint32_t), by_name);
        for (int i = 0; i < all.count && G.ntargets < TARGETS_MAX; i++) G.targets[G.ntargets++] = all.items[i];
        da_free(&all);
    }
    int r = 0, k = 0;
    g_rows[r++] = (HudRow){ G_HEAD, 1 };
    if (d->kind == COND_VALUE) g_rows[r++] = (HudRow){ G_VALUE, 1 };
    if (d->pointed) {
        g_rows[r++] = (HudRow){ G_AT, 1 };
        for (int i = 0; i < G.ntargets; i++)
            g_targets[i] = (HudElement){ .type = HUD_BUTTON, .key = T_KEYS[i], .accent = HUD_ACCENT_BLUE,
                                         .label = "", .width = 140 };
        for (int i = 0; i < G.ntargets; i += 3)
            g_rows[r++] = (HudRow){ &g_targets[i], G.ntargets - i < 3 ? G.ntargets - i : 3 };
    } else {
        g_foot[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cg.ok", .accent = HUD_ACCENT_GREEN, .label = "Add",
                                    .width = 90 };
    }
    g_foot[k++] = (HudElement){ .type = HUD_LABEL, .key = "cg.gap", .width = 10 };
    g_foot[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cg.cancel", .accent = HUD_ACCENT_GREY,
                                .label = "Cancel", .width = 90 };
    g_rows[r++] = (HudRow){ g_foot, k };
    PanelDef pd = { .id = COND_GAIN_PANEL, .rows = g_rows, .nrows = r, .place = HUD_PLACE_AT, .x = x, .y = y,
                    .title = "Add a condition", .closeOnOutside = true,
                    .defaultKey = d->pointed ? NULL : "cg.ok", .cancelKey = "cg.cancel",
                    .publish = gain_publish, .on_event = gain_event };
    panel_open(&pd);
}

/* ---- the Add popup: one button per condition, 3 per row ---- */

#define ADD_COLS 3
static const char *const A_KEYS[COND_DEFS_MAX] = {
    "ca.0",  "ca.1",  "ca.2",  "ca.3",  "ca.4",  "ca.5",  "ca.6",  "ca.7",  "ca.8",  "ca.9",  "ca.10",
    "ca.11", "ca.12", "ca.13", "ca.14", "ca.15", "ca.16", "ca.17", "ca.18", "ca.19", "ca.20", "ca.21",
    "ca.22", "ca.23", "ca.24", "ca.25", "ca.26", "ca.27", "ca.28", "ca.29", "ca.30", "ca.31", "ca.32",
};
_Static_assert(COND_DEFS_MAX == 33, "one key per condition");
static HudElement add_el[COND_DEFS_MAX];
static HudRow add_rows[(COND_DEFS_MAX + ADD_COLS - 1) / ADD_COLS];

static void add_publish(Panel *p) {
    (void)p;
    for (int i = 0; i < cond_def_count() && i < COND_DEFS_MAX; i++)
        hud_set_button(A_KEYS[i], cond_def(i)->name, true, NULL);
}

static void add_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    for (int i = 0; i < cond_def_count() && i < COND_DEFS_MAX; i++)
        if (!strcmp(ev->key, A_KEYS[i])) {
            HudRect r = { 0 };
            panel_part_rect(COND_ADD_PANEL, "panel", &r);
            panel_close(p);
            gain_open(i, r.x, r.y);
            return;
        }
}

static void add_open(float x, float y) {
    int n = cond_def_count() < COND_DEFS_MAX ? cond_def_count() : COND_DEFS_MAX;
    if (n == 0) return;
    for (int i = 0; i < n; i++)
        add_el[i] = (HudElement){ .type = HUD_BUTTON, .key = A_KEYS[i], .accent = HUD_ACCENT_VIOLET,
                                  .label = cond_def(i)->name, .width = 140 };
    int nr = 0;
    for (int i = 0; i < n; i += ADD_COLS) add_rows[nr++] = (HudRow){ &add_el[i], n - i < ADD_COLS ? n - i : ADD_COLS };
    PanelDef def = { .id = COND_ADD_PANEL, .rows = add_rows, .nrows = nr, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .title = "Add a condition", .closeOnOutside = true, .publish = add_publish,
                     .on_event = add_event };
    panel_open(&def);
}
```

Notes for the implementer:
- `DA(uint32_t)` is the dynamic-array macro from `util.h` (via `app.h`); `da_push` / `da_free` work on it.
- The card isn't `closeOnOutside`: the Add and gain popups open on top of it and a press on them must not close it.
- If `panel_part_rect(…, "panel", …)` fails the gain popup opens at 0, 0 and the placement keeps it inside the
  window; that is acceptable.

- [ ] **Step 5: The sheet's button in `src/sheet_ui.c`**

Add `#include "cond_ui.h"`. Add the row and change the owner's quick row:

```c
static const HudElement CONDROW[] = {
    { .type = HUD_BUTTON, .key = "sh.conds", .accent = HUD_ACCENT_VIOLET, .label = "Conditions…", .width = 150 },
};
static const HudElement OWNER_QUICK[] = { /* the owner's: no Delete… */
    { .type = HUD_BUTTON, .key = "sh.hp", .accent = HUD_ACCENT_RED, .label = "Change HP…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.st", .accent = HUD_ACCENT_GREEN, .label = "Change stamina…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.conds", .accent = HUD_ACCENT_VIOLET, .label = "Conditions…", .width = 150 },
};
```

(`CONDROW` goes before `OWNER_QUICK`, replacing the old `OWNER_QUICK`.) Change the row lists:

```c
static const HudRow GM_ROWS[] = { ROW(HEAD),    ROW(NAMEROW), ROW(OWNERROW), ROW(PARTYROW),
                                  ROW(SIZEROW), ROW(ATTRS),   ROW(NUMS1),    ROW(NUMS2),
                                  ROW(QUICK),   ROW(CONDROW), ROW(STATUS),   ROW(GM_BUTTONS) };
static const HudRow OWNER_ROWS[] = { ROW(HEAD), ROW(NAMEROW), ROW(STATS), ROW(OWNER_QUICK), ROW(STATUS),
                                     ROW(OWNER_BUTTONS) };
static const HudRow VIEW_ROWS[] = { ROW(HEAD), ROW(STATS), ROW(CONDROW), ROW(VIEW_BUTTONS) };
```

(GM_ROWS now has 12 rows: `HUD_MAX_ROWS`.)

In `publish`, after `hud_set_button("sh.delete", "Delete…", true, NULL);` add:

```c
    char ct[HUD_TEXT_MAX];
    snprintf(ct, sizeof(ct), "Conditions (%d)…", e->conds.count);
    hud_set_button("sh.conds", ct, true, NULL);
```

In `sheet_ui_event`'s button branch, before `else if (!strcmp(k, "sh.close"))` add:

```c
        else if (!strcmp(k, "sh.conds")) {
            HudRect r;
            if (panel_part_rect(SHEET_PANEL, k, &r)) cond_ui_open(D.id, r.x, r.y + r.h + 4);
        }
```

- [ ] **Step 6: Add the file to `Makefile`**

In `CORE_SRC`, append ` src/cond_ui.c` after `src/cond_request.c`.

- [ ] **Step 7: Run the tests**

Run: `make && make test`
Expected: `0 failed`; `guides: OK`. If an existing sheet test counts rows or clicks by position, update it for the
new row (it should only use keys).

- [ ] **Step 8: Commit**

```bash
git add src/cond_ui.h src/cond_ui.c src/sheet_ui.c Makefile tests/core_test.c
git commit -m "Conditions card, Add and gain popups; Conditions… in the character sheet

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 7: The HUD's condition chips

**Files:**
- Modify: `src/hud.h`, `src/hud_config.c`, `src/hud_game.c`
- Test: `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

Add after `test_condition_ui`:

```c
static void test_condition_chips(void) {
    reset_table();
    app.winW = 1000;
    app.winH = 700;
    app.console.fontSize = 16;
    app.console.active = false;
    app.toolbox.size = 32;
    stub_client = false;
    hud_use_config(NULL, 0);
    hud_set_visible(true);
    hud_game_init("resources");
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    cond_use_defs(TEST_CONDS, TC_N);
    char err[128];
    for (int n = 0; n <= CONDITIONS_MAX; n++) { /* every variant is a valid config */
        const HudRow *rows;
        int count;
        hud_config_conditions(n, &rows, &count);
        CHECK(hud_config_check(rows, count, err, sizeof(err)) == 0);
        CHECK(n > 0 || rows == HUD_ROWS);
    }
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, mao->id);
    hud_game_update(0);
    CHECK(hud_value("cond.0") == NULL); /* no conditions: no chips */
    cond_gain(&mao->conds, TC_HUNGRY, 2, 0, NULL, 0);
    hud_game_update(0);
    const HudValue *v = hud_value("cond.0");
    CHECK(v && !strcmp(v->button.label, "Hungry 2") && !strcmp(v->button.tip, "Hungry 2 · Click: conditions"));
    CHECK(hud_value("cond.more") == NULL);
    cond_set(&mao->conds, TC_HUNGRY, 0, 0);
    for (int i = 0; i < 5; i++) cond_set(&mao->conds, TC_FRIGHTENED, 1, 100 + (uint32_t)i);
    cond_set(&mao->conds, TC_PRONE, 1, 0);
    hud_game_update(0); /* Frightened × 5, Prone: 4 chips and +2 */
    CHECK(hud_value("cond.3") && hud_value("cond.more") && !strcmp(hud_value("cond.more")->button.label, "+2"));
    /* a click on a chip opens the conditions card */
    HudRect r;
    CHECK(hud_part_rect("cond.0", &r));
    hud_game_mouse_down((Vec2){ r.x + r.w / 2, r.y + r.h / 2 });
    hud_game_mouse_up((Vec2){ r.x + r.w / 2, r.y + r.h / 2 });
    panel_flush();
    CHECK(panel_find(COND_PANEL));
    panel_close_all();
    panel_flush();
    da_clear(&app.selectedEntities);
    cond_use_defs(NULL, 0);
    reset_table();
}
```

Call it in `main` after `test_condition_ui();`.

- [ ] **Step 2: Run it to see it fail**

Run: `make build/core_test`
Expected: compile error, `hud_config_conditions` unknown.

- [ ] **Step 3: Declare the chip rows in `src/hud.h`**

After `extern const int HUD_NROWS;` add:

```c
/* The HUD with a row of condition chips (buttons "cond.0".."cond.3", then "cond.more" for the rest) between the
 * stamina bar and the hotbar, for a character with n conditions; n = 0: HUD_ROWS. Each n gives its own rows, so a
 * changed count changes the config (hud_use_config). */
#define HUD_COND_CHIPS 4
extern const char *const HUD_COND_KEYS[HUD_COND_CHIPS];
void hud_config_conditions(int n, const HudRow **rows, int *count);
```

- [ ] **Step 4: Build them in `src/hud_config.c`**

After `const int HUD_NROWS = …;` add:

```c
const char *const HUD_COND_KEYS[HUD_COND_CHIPS] = { "cond.0", "cond.1", "cond.2", "cond.3" };

static const HudElement CONDS[HUD_COND_CHIPS + 1] = {
    { .type = HUD_BUTTON, .key = "cond.0", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.1", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.2", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.3", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.more", .accent = HUD_ACCENT_GREY, .width = 56 },
};

/* one row set per chip count: 1..4 chips, or 4 chips and "+N" */
static const HudRow WITH_CONDS[HUD_COND_CHIPS + 1][4] = {
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 1 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 2 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 3 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 4 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 5 }, ROW(HOTBAR) },
};

void hud_config_conditions(int n, const HudRow **rows, int *count) {
    if (n <= 0) {
        *rows = HUD_ROWS;
        *count = HUD_NROWS;
        return;
    }
    int k = n > HUD_COND_CHIPS ? HUD_COND_CHIPS + 1 : n;
    *rows = WITH_CONDS[k - 1];
    *count = 4;
}
```

- [ ] **Step 5: Publish them and open the card in `src/hud_game.c`**

Add `#include "conditions.h"` and `#include "cond_ui.h"`. After `publish_hotbar` add:

```c
/* The condition chips (hud_config_conditions): the oldest HUD_COND_CHIPS, then "+N". */
static void publish_conditions(const Entity *e) {
    int n = e->conds.count;
    for (int i = 0; i < n && i < HUD_COND_CHIPS; i++) {
        const Condition *c = &e->conds.items[i];
        const ConditionDef *d = cond_def(c->def);
        char t[HUD_TEXT_MAX], full[HUD_TEXT_MAX * 2], tip[HUD_TEXT_MAX * 2];
        cond_short_text(c, t, sizeof(t));
        cond_text(c, full, sizeof(full));
        snprintf(tip, sizeof(tip), "%s · Click: conditions", full);
        hud_set_button(HUD_COND_KEYS[i], t, true, NULL);
        hud_set_button_accent(HUD_COND_KEYS[i], !d                           ? HUD_ACCENT_GREY
                                                : d->effect == COND_HARMFUL    ? HUD_ACCENT_RED
                                                : d->effect == COND_BENEFICIAL ? HUD_ACCENT_GREEN
                                                                               : HUD_ACCENT_GREY);
        hud_set_tip(HUD_COND_KEYS[i], tip);
    }
    if (n > HUD_COND_CHIPS) {
        char t[16];
        snprintf(t, sizeof(t), "+%d", n - HUD_COND_CHIPS);
        hud_set_button("cond.more", t, true, NULL);
        hud_set_tip("cond.more", "More conditions · Click: conditions");
    }
}
```

In `hud_game_update`, replace

```c
    use_rows(NULL, 0);
    bool moving = false;
    int others;
    bool from_selection;
    Entity *e = hud_pick_character(&others, &from_selection);
    shown_id = e ? e->id : 0;
    if (e) publish_character(e, others, from_selection, dt, &moving);
```

with

```c
    bool moving = false;
    int others;
    bool from_selection;
    Entity *e = hud_pick_character(&others, &from_selection);
    if (e && e->conds.count > 0) { /* the rows with the condition chips */
        const HudRow *cr;
        int cn;
        hud_config_conditions(e->conds.count, &cr, &cn);
        use_rows(cr, cn);
    } else {
        use_rows(NULL, 0);
    }
    shown_id = e ? e->id : 0;
    if (e) {
        publish_character(e, others, from_selection, dt, &moving);
        publish_conditions(e);
    }
```

In `on_event`'s `HUD_EV_BUTTON` case, replace the body with:

```c
    case HUD_EV_BUTTON: /* the HP and stamina bars (hud_config.c gives them a label: clickable), the condition chips */
        if (shown_id && ev->key && (!strcmp(ev->key, "hp") || !strcmp(ev->key, "stamina"))) {
            HudRect bar, panel;
            if (hud_part_rect(ev->key, &bar) && hud_part_rect("panel", &panel)) {
                float above = 110 * hud_layout_scale(); /* about the popup's height */
                quick_ui_open(shown_id, ev->key[0] == 'h' ? QUICK_HP : QUICK_STAMINA, bar.x, panel.y - above);
            }
        } else if (shown_id && ev->key && !strncmp(ev->key, "cond.", 5)) {
            HudRect chip, panel;
            if (hud_part_rect(ev->key, &chip) && hud_part_rect("panel", &panel))
                cond_ui_open(shown_id, chip.x, panel.y - 200 * hud_layout_scale()); /* above the HUD */
        }
        break;
```

- [ ] **Step 6: Run the tests**

Run: `make && make test`
Expected: `0 failed`; `guides: OK`. If `test_hud_game` or another HUD test checks `hud_layout_count` across updates of a
character without conditions, it is unaffected (the rows stay `HUD_ROWS`).

- [ ] **Step 7: Commit**

```bash
git add src/hud.h src/hud_config.c src/hud_game.c tests/core_test.c
git commit -m "HUD: condition chips under the bars; a click opens the conditions card

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 8: Guides and README

**Files:**
- Modify: `gmcontrols.md`, `playercontrols.md`, `README.md`

(Steps 4 and 6 were already done in Task 5; check them and skip them if so.)

- [ ] **Step 1: The character sheet in `gmcontrols.md` (section 11, The character sheet)**

In the sheet's table, after the row `| **Change HP…**, **Change stamina…** (at once) | … |` add:

```markdown
| **Conditions (n)…** (at once) | the Conditions card (see **Conditions**) |
```

Change the paragraph starting "Players get the sheet of their own characters" to:

```markdown
Players get the sheet of their own characters (no Owner row) with only the **Name** field, **Change HP…** / **Change stamina…**
/ **Conditions…** (and **Revert** / **Apply**) and the stats as text, and the sheet of their party members' characters read-only
(**Conditions…**, which only lists them, and **Close**). In the tile menu of a
character they can't see, **Character sheet** is greyed out: "Not in a party with your characters".
```

- [ ] **Step 2: The HUD in `gmcontrols.md` (section 11, the HUD bullet list)**

After the bullet that starts "  - Under it a green stamina bar" add:

```markdown
  - Under the bars, up to four of the character's conditions (see **Conditions**), oldest first: red for harmful
    ones, green for beneficial ones, grey for the others, e.g. `Hungry 2` or `Mad →` (long names are cut: `Stable
    Foote… 2`); `+2` stands for the rest. Hovering one shows all of it (`Mad → Bob · Click: conditions`); clicking
    any of them opens the Conditions card.
```

- [ ] **Step 3: The Conditions section in `gmcontrols.md`**

Before `### Parties` add:

```markdown
### Conditions

Conditions are Tales of Honor's states such as Hungry 2 or Prone. A condition has a value (Hungry 2) or is just
there (Prone), and some point at another character (Mad → Bob). They are a record for the table: the game doesn't
apply their effects. The game's list of conditions is empty, so **Add…** is greyed out ("There are no conditions to
add"), `:cd list` says "There are no conditions", and no character has any.

**Conditions (n)…** in the character sheet, or a click on a condition on the HUD, opens the **Conditions** card of
that character: `Mao: Hungry 2, Mad → Bob` (or `Mao: no conditions`) and a row per condition, oldest first, with
− / + for its value (1 to 99) and **Remove**. You can change every character's conditions there, a player their own
characters'; a party member's character shows the list only. **Close**, Esc or the ✕ closes the card.

- **Add…** (greyed out at 10 conditions: "A character can have at most 10 conditions") lists the conditions; choose
  one. A popup `Mao gains Hungry` shows − / + for the value (not for a condition that is just there) and **Add**
  (Enter). For a condition that points at a character it lists up to 24 other characters by name instead of
  **Add**: click the one it points at (for the others type `:cd add <condition> to <name>`). **Cancel**, Esc or a
  click outside closes it.
- Gaining a condition follows the rulebook:
  - the same condition again adds its value (up to 99); one that is just there stays once;
  - an opposing condition cancels: the lower value is taken off the higher one, and equal values both go;
  - a condition that is just there cancels one opposing condition completely and is used up; when the character
    already has one that is just there, a gained opposing condition is used up and the other one stays;
  - conditions that point at different characters never cancel each other.
- When a gained condition opposes more than one condition the character has, a question (the card at the top right,
  or `y` / `n` in the console) asks which to cancel first, oldest first: `Mao gains Focused 1: cancel Frightened 1 →
  Bob first? (y/n)`. **No** asks about the next one; the last one needs no question. It asks again while some of the
  gained value is left and more than one condition could take it. While another question is open, nothing happens
  and the log says "Answer the open question first".
- − / + and **Remove** set the value directly and cancel nothing.
- Deleting a character removes every condition that points at it. Conditions are saved with the table; copies
  (Ctrl + C / Ctrl + V) start without any. A save with a condition this version doesn't know loads without it:
  "Left out 1 condition this version doesn't know".

**Or type** (on the one selected character, else "Select one character first" / "Select only one character"):

| Command | Short | Action |
|---|---|---|
| `:cd` | | The selected character's conditions: `Mao: Hungry 2, Mad → Bob` |
| `:cd list` | `l` | Every condition, one line each: the word to type, the name, and what kind it is (`hungry: Hungry (a value)`, `mad: Mad (just there, points at a character)`); with none "There are no conditions" |
| `:cd add <condition> [n] [to <character>]` | `a` | Give it, with value n (1 if left out), cancelling and asking as above; `to` and the character's name (spaces allowed) for one that points at a character |
| `:cd set <condition> <n> [to <character>]` | `s` | Set its value without cancelling anything; 0 removes it |
| `:cd remove <condition> [to <character>]` | `r` | Take it away |

Tab completes `list`, `add`, `set`, `remove`, the conditions' words and `to`. The log says:
- `No condition "x" (:cd list shows them)`;
- `Mad points at a character: add to <character>`, `No character named "x"`, `More than one character is named "x"`,
  `Hungry doesn't point at a character`;
- `Fed has no value: leave the number out` (add), `Fed is there (1) or not (0)` (set);
- `The value is a whole number from 1 to 99` (add), `… from 0 to 99` (set);
- after a change, the character's conditions as with `:cd`.
```

- [ ] **Step 4: The console index in `gmcontrols.md` (section 19, Every command)**

After the row `| `:c` | `character` | [11](#11-characters) |` add:

```markdown
| `:cd` | `condition` | [11](#11-characters) (Conditions) |
```

- [ ] **Step 5: What players can do in `gmcontrols.md` (section 21)**

After the bullet "- open the character sheet of their own characters (rename them there) and, read-only, of their
party members' characters;" add:

```markdown
- give their own characters conditions and change or remove them (**Conditions…**, the HUD's conditions, `:cd`), and
  see the conditions of their party members' characters;
```

- [ ] **Step 6: `README.md`**

In the line listing the commands (the one with `:lv [n | view | tint] levels (…)`), after that `:lv` entry add:

```markdown
`:cd [list | add | set | remove]` conditions (the selected character's; players: their own),
```

- [ ] **Step 7: `playercontrols.md`**

In section 3 (Your HP and stamina), after the paragraph about **Click the HP bar** add:

```markdown
**Conditions** (such as Hungry 2 or Prone) show under the bars, up to four (`+2` for the rest); click one, or
**Conditions…** in the character sheet, to see them all and to add, change or remove your character's. When a new
one could cancel several of its conditions, a question asks which goes first. The game's list of conditions is
empty, so there are none to add.
```

In section 12 (The console), in the "Typed / Same as" table, after the `:c name <name>` row add:

```markdown
| `:cd`, `:cd add <condition> [n] [to <character>]`, `:cd set <condition> <n>`, `:cd remove <condition>`, `:cd list` | Conditions… (section 3), on the selected character |
```

- [ ] **Step 8: Check the guides against the code**

Run: `make test`
Expected: `guides: OK`. Then read the changed parts once against `src/console.c`'s `:cd` messages and
`src/cond_ui.c`'s labels ("Conditions", "Add…", "Remove", "Close", "Add a condition", "Pointed at:", "No other
character on the table", "Cancel") and fix any wording that differs.

- [ ] **Step 9: Commit**

```bash
git add gmcontrols.md playercontrols.md README.md
git commit -m "Guides: conditions (the card, the HUD chips, the questions, :cd)

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

### Task 9: Final verification

- [ ] **Step 1: Everything builds and passes**

Run: `make clean && make && make test && make e2e`
Expected: no warnings from the new files; every unit test binary `0 failed`; `guides: OK`; every e2e script passes
(none uses conditions; they check that nothing else changed, e.g. the sheet's and the HUD's layout).

- [ ] **Step 2: Fuzz the new decoders briefly**

Run: `make fuzz` (if the Makefile has the target; it runs `tests/fuzz_savefmt.c` and `tests/fuzz_netmsg.c`)
Expected: no crash in the default run.

- [ ] **Step 3: Look at it once**

Run the game (`./toh`), create a character, open its sheet: **Conditions (0)…** opens the Conditions card with
`Character #1: no conditions`, **Add…** greyed out with "There are no conditions to add". Type `:cd list`: "There
are no conditions". The HUD shows no chip row.

- [ ] **Step 4: Test mode and the guides' standing tasks**

Confirm: no new requirement for test mode (conditions have no effect on actions), so `test_test_mode` and the Test
mode section are unchanged. `src/help_text.c` (F1) has no line that became wrong.

- [ ] **Step 5: Finish the branch**

Use superpowers:finishing-a-development-branch (merge into main or open a PR, as the user prefers).
