# D5 Deleting Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The GM deletes things without the console:
- one character (**Delete…** in its action menu, or in its character sheet);
- the wall on a tile (**Delete the wall…** in the tile menu);
- every character or every wall (☰ → **Table** → **Delete all characters…** / **Delete all walls…**).

Every delete asks first.

**Architecture:**
- `commands.c` (A2) gets the deletes: `cmd_delete_ids`, `cmd_delete_all` and `cmd_count`. `console.c`'s
  `delete_entities` moves there, and `:c delete` / `:w delete` call it, unchanged.
- The radial menu config gets two GM-only entries, the sheet a button.
- B1's ☰ menu gets a new GM-only group, **Table**. E2 and E4 add to it later.
- The confirm dialogs are A1's `dialog_confirm`.

**Tech Stack:** C11, A1 dialogs, A2 `commands.h`, B1 menu, D1 sheet, the radial menu config, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (D5). Needs A1, A2, B1 and D1. Decided with
the user (2026-11-28): per character and per tile, plus delete-all in the menu; every delete is confirmed; the
console commands stay as they are.

---

## Behaviour

- **A character** (GM only):
  - its action menu gets a sixth entry, **Delete…** (red), after Take back. Players never see it.
  - It asks "Delete Mao?" (**Delete** / **Cancel**); **Delete** removes the character, as if it were selected and
    deleted.
  - The character sheet's **Delete…** (GM) does the same; the sheet then closes.
- **A wall** (GM only):
  - the tile menu of a tile without a character has **Delete the wall…**, greyed out without a wall ("No wall
    here").
  - It asks "Delete the wall on [3|4]?".
- **Everything** (GM only): ☰ → **Table**, a group players never see:
  - **Delete all characters…**: "Delete all 12 characters?" (greyed out without characters: "No characters");
  - **Delete all walls…**: "Delete all 40 walls?" (greyed out without walls: "No walls").
- Deleting changes the selection, initiative and declarations the way `:c delete` already does: the op is the same
  `OP_DELETE`.
- `:c delete` and `:w delete` still delete everything of their kind, without asking.

## File structure

| File | Change |
|---|---|
| `src/commands.h`, `src/commands.c` | `cmd_delete_ids`, `cmd_delete_all`, `cmd_count`, `cmd_confirm_delete_*` |
| `src/console.c` | `delete_entities` → `cmd_delete_all` |
| `src/radial_config.c`, `src/radial_game.c` | `delete.actor`, `delete.wall`; rule `wall` |
| `src/menu_ui.c` | the Table group |
| `src/sheet_ui.c` | Delete… |
| `tests/core_test.c` | `test_delete_commands`, `test_delete_entries`, `test_table_menu` |
| `tests/e2e_menu.sh` | delete all walls through the menu |
| `tests/e2e_moves.sh` | the GM's action menu has six entries |
| `gmcontrols.md`, `README.md` | the deletes |

`playercontrols.md` doesn't change: players can't delete.

### Task 1: The delete commands

**Files:**
- Modify: `src/commands.h`, `src/commands.c`, `src/console.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`:

```c
/* ---- deleting without the console (D5) ---- */

static void test_delete_commands(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *a = add_character((Hex){ 0, 0 }, 3, "");
    add_character((Hex){ 0, 1 }, 3, "");
    add_wall((Hex){ 2, 2 });
    add_wall((Hex){ 2, 3 });
    CHECK(cmd_count(true) == 2 && cmd_count(false) == 2);
    uint32_t id = a->id;
    cmd_delete_ids(&id, 1);
    CHECK(cmd_count(true) == 1 && !entity_by_id(id));
    cmd_delete_all(false);
    CHECK(cmd_count(false) == 0 && cmd_count(true) == 1);
    /* the confirmed forms ask first */
    cmd_confirm_delete_all(true);
    panel_flush();
    CHECK(dialog_is_open() && cmd_count(true) == 1);
    panel_update(false);
    CHECK(t_click("dialog", "dialog.cancel") && cmd_count(true) == 1);
    panel_flush();
    cmd_confirm_delete_all(true);
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(true) == 0);
    panel_flush();
    /* players: refused, as :c delete is */
    add_wall((Hex){ 2, 2 });
    stub_client = true;
    cmd_delete_all(false);
    CHECK(cmd_count(false) == 1 && strstr(stub_last_log, "Only the GM"));
    stub_client = false;
    reset_table();
}
```

Call it from `main` after A2's command tests. A player's `OP_DELETE` fails `ops_check` before anything is sent, and
`ops_submit` logs `ops_result_text(OPR_GM_ONLY)`, "Only the GM can do that".

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'cmd_count'`.

- [ ] **Step 3: Implement**

`src/commands.h`:

```c
/* ---- deleting (the GM; ops refuse it for players) ---- */
int cmd_count(bool characters);               /* characters, or walls (every other entity) */
void cmd_delete_ids(const uint32_t *ids, int n); /* one OP_DELETE */
void cmd_delete_all(bool characters);         /* :c delete / :w delete */
/* The same after "Delete all 12 characters?" / "Delete all 40 walls?" (A1 dialog_confirm). */
void cmd_confirm_delete_all(bool characters);
/* The same after "Delete Mao?" / "Delete the wall on [3|4]?" (A1 dialog_confirm). */
void cmd_confirm_delete_character(uint32_t id);
void cmd_confirm_delete_wall(Hex h);
```

`src/commands.c` (add `#include "dialog.h"` and `<stdint.h>`):

```c
/* ---- deleting ---- */

static bool counts_as(const Entity *e, bool characters) { return (e->type == ENTITY_CHARACTER) == characters; }

int cmd_count(bool characters) {
    int n = 0;
    for (int i = 0; i < gh->entities.count; i++) n += counts_as(gh->entities.items[i], characters);
    return n;
}

void cmd_delete_ids(const uint32_t *ids, int n) {
    if (n <= 0) return;
    Op op = { .type = OP_DELETE };
    for (int i = 0; i < n; i++) da_push(&op.ids, ids[i]);
    ops_submit(&op); /* players: refused with the reason in the log */
    op_free(&op);
}

void cmd_delete_all(bool characters) {
    Op op = { .type = OP_DELETE };
    for (int i = 0; i < gh->entities.count; i++)
        if (counts_as(gh->entities.items[i], characters)) da_push(&op.ids, gh->entities.items[i]->id);
    if (op.ids.count > 0) ops_submit(&op);
    op_free(&op);
}

static void delete_all_answer(bool ok, void *ctx) {
    if (ok) cmd_delete_all(ctx != NULL);
}

void cmd_confirm_delete_all(bool characters) {
    int n = cmd_count(characters);
    if (n == 0) return;
    char text[96];
    if (n == 1) snprintf(text, sizeof(text), "Delete the only %s?", characters ? "character" : "wall");
    else snprintf(text, sizeof(text), "Delete all %d %s?", n, characters ? "characters" : "walls");
    dialog_confirm(characters ? "Delete all characters" : "Delete all walls", text, "Delete", "Cancel",
                   delete_all_answer, characters ? (void *)1 : NULL);
}

static void delete_one_answer(bool ok, void *ctx) {
    if (!ok) return;
    uint32_t id = (uint32_t)(uintptr_t)ctx;
    if (entity_by_id(id)) cmd_delete_ids(&id, 1);
}

void cmd_confirm_delete_character(uint32_t id) {
    Entity *e = entity_by_id(id);
    if (!e) return;
    char name[CHAR_NAME_MAX + 16], text[CHAR_NAME_MAX + 32];
    entity_display_name(e, name, sizeof(name));
    snprintf(text, sizeof(text), "Delete %s?", name);
    dialog_confirm("Delete a character", text, "Delete", "Cancel", delete_one_answer, (void *)(uintptr_t)id);
}

void cmd_confirm_delete_wall(Hex h) {
    for (int i = 0; i < gh->entities.count; i++) {
        Entity *e = gh->entities.items[i];
        if (e->type == ENTITY_CHARACTER || !entity_occupies(e, h)) continue;
        char text[64];
        snprintf(text, sizeof(text), "Delete the wall on [%d|%d]?", h.row, h.col);
        dialog_confirm("Delete a wall", text, "Delete", "Cancel", delete_one_answer, (void *)(uintptr_t)e->id);
        return;
    }
}
```

The dialog's answer checks the entity still exists: another delete (or a new table) may come first. The sheet
closes by itself when its character is gone (D1's `publish`).

`src/console.c`: delete `delete_entities`. `cmd_character`'s `delete_entities(0);` becomes
`cmd_delete_all(true);`, and `cmd_wall` / `cmd_entity`'s `delete_entities(1);` becomes `cmd_delete_all(false);`.
`console.c` includes `commands.h` since A2.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS (the `:c delete` / `:w delete` tests too).

- [ ] **Step 5: Commit**

```bash
git add src/commands.h src/commands.c src/console.c tests/core_test.c
git commit -m "Delete commands: count, delete by id or kind, confirmed forms"
```

### Task 2: The menu entries and the sheet

**Files:**
- Modify: `src/radial_config.c`, `src/radial_game.c`, `src/sheet_ui.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`, after `test_action_menu` (it uses `rad_settle`):

```c
/* a top-level entry of a menu in RADIAL_MENUS */
static const RadialEntry *menu_entry(const char *menu, const char *id) {
    for (int m = 0; m < RADIAL_NMENUS; m++) {
        if (strcmp(RADIAL_MENUS[m].id, menu)) continue;
        for (int i = 0; i < RADIAL_MENUS[m].count; i++)
            if (!strcmp(RADIAL_MENUS[m].entries[i].id, id)) return &RADIAL_MENUS[m].entries[i];
    }
    return NULL;
}

static void test_delete_entries(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    Entity *hero = add_character((Hex){ 4, 4 }, 3, "");
    add_wall((Hex){ 6, 6 });
    const RadialEntry *del = menu_entry("actions", "delete.actor"), *wall = menu_entry("tile", "delete.wall");
    CHECK(del && !strcmp(del->visible_if, "gm") && wall && !strcmp(wall->enabled_if, "wall"));
    /* the character */
    CHECK(radial_game_open(hex_center(hero->tile)) && !strcmp(radial_menu_id(), "actions"));
    rad_settle();
    radial_emit_action(del);
    panel_flush();
    CHECK(dialog_is_open());
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(true) == 0);
    panel_flush();
    rad_settle();
    /* the wall */
    CHECK(radial_game_open(hex_center((Hex){ 6, 6 })) && !strcmp(radial_menu_id(), "tile"));
    rad_settle();
    radial_emit_action(wall);
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(false) == 0);
    panel_flush();
    rad_settle();
    /* the sheet's Delete… */
    hero = add_character((Hex){ 4, 4 }, 3, "");
    sheet_ui_open(hero->id);
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.delete"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(true) == 0);
    panel_update(false);
    panel_flush();
    CHECK(!panel_find(SHEET_PANEL)); /* its character is gone */
    radial_game_shutdown();
    reset_table();
}
```

Call it from `main` after `test_action_menu();`. `radial_emit_action` sends only while the menu is open; the
`rad_settle()` after `radial_game_open` lets the opening animation finish first, as the action menu's tests do.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: FAIL at `CHECK(del && …)`.

- [ ] **Step 3: Implement**

`src/radial_config.c`:
- in `ACTIONS[]`, after `take_back`:
  `ACTION("delete.actor", "Delete…", HUD_ACCENT_RED, .visible_if = "gm"),`;
- in `TILE[]`, after `char.create`:
  `ACTION("delete.wall", "Delete the wall…", HUD_ACCENT_RED, .visible_if = "gm", .enabled_if = "wall"),`;
- the comment above `ACTIONS` ("clockwise from the top") stays; the GM's ring has six entries now.

`src/radial_game.c`: add `#include "commands.h"`, a rule:

```c
static bool rule_wall(const RadialTarget *t) {
    Hex h = { t->row, t->col };
    for (int i = 0; i < gh->entities.count; i++) {
        const Entity *e = gh->entities.items[i];
        if (e->type != ENTITY_CHARACTER && entity_occupies(e, h)) return true;
    }
    return false;
}
```

with the table line `{ "wall", rule_wall, "No wall here", "", NULL, 0 },`, and in `on_event`:

```c
        } else if (strcmp(ev->id, "delete.actor") == 0) {
            cmd_confirm_delete_character(actor);
        } else if (strcmp(ev->id, "delete.wall") == 0) {
            cmd_confirm_delete_wall((Hex){ ev->target.row, ev->target.col });
```

The ring counts in the tests change for the GM:
- `test_action_menu` (core_test.c): `radial_part_point("ring.5", …) && !radial_part_point("ring.6", …)` becomes
  `radial_part_point("ring.6", …) && !radial_part_point("ring.7", …)` with the comment
  `/* six entries: the GM also has Delete */`.
- `test_radial_menu`: the GM's tile menu has 8 entries now, so `ring.7 && !ring.8` becomes `ring.8 && !ring.9`.
  `rad_click("ring.7")` for Create character (the creation test) stays: Delete the wall comes after it.
- `tests/e2e_moves.sh` checks the GM's action menu has no 6th entry (`a6`, `b6`). Lines 29 and 37 read `ring.6` /
  `ring.7` instead of `ring.5` / `ring.6`, and lines 43 and 51 test `a6`/`a7` and `b6`/`b7`. Rename the files to
  match.

`src/sheet_ui.c`: add `#include "commands.h"`. In D2's `QUICK[]` row add a third element
`{ .type = HUD_BUTTON, .key = "sh.delete", .accent = HUD_ACCENT_RED, .label = "Delete…", .width = 120 },`. The
owner's rows use the same row: give the owner a copy without it:

```c
static const HudElement OWNER_QUICK[] = {
    { .type = HUD_BUTTON, .key = "sh.hp", .accent = HUD_ACCENT_RED, .label = "Change HP…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.st", .accent = HUD_ACCENT_GREEN, .label = "Change stamina…", .width = 150 },
};
```

and use `ROW(OWNER_QUICK)` in `OWNER_ROWS`. In `publish`: `hud_set_button("sh.delete", "Delete…", true, NULL);`. In
the button branch: `else if (!strcmp(k, "sh.delete")) cmd_confirm_delete_character(D.id);`.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 3: ☰ → Table

**Files:**
- Modify: `src/menu_ui.c`, `tests/core_test.c`, `tests/e2e_menu.sh`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c` (after B2's menu tests; `open_group` and `t_click` are theirs):

```c
static void test_table_menu(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    add_wall((Hex){ 1, 1 });
    add_wall((Hex){ 1, 2 });
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.walls"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(false) == 0);
    panel_flush();
    /* greyed out without characters */
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.chars"));
    panel_flush();
    CHECK(!dialog_is_open());
    panel_close_all();
    panel_flush();
    /* players don't get the group */
    stub_client = true;
    menu_ui_toggle(0, 40);
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(MENU_PANEL, "menu.table", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    reset_table();
}
```

`menu_ui_toggle`, `MENU_PANEL` and `MENU_SUB_PANEL` are B1's. Call it from `main` after B2's menu tests.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: FAIL (no `menu.table` group).

- [ ] **Step 3: Implement**

`src/menu_ui.c`: add `#include "commands.h"` (A2's toggles already use it) and above `GROUPS`:

```c
/* ---- Table (the GM): the table itself ---- */

static bool table_shown(void) { return !session_is_client(); }
static void run_delete_chars(void) { cmd_confirm_delete_all(true); }
static void run_delete_walls(void) { cmd_confirm_delete_all(false); }
static const char *chars_why_not(void) { return cmd_count(true) ? NULL : "No characters"; }
static const char *walls_why_not(void) { return cmd_count(false) ? NULL : "No walls"; }

static const MenuItem TABLE_ITEMS[] = {
    { "menu.table.chars", "Delete all characters…", NULL, run_delete_chars, chars_why_not },
    { "menu.table.walls", "Delete all walls…", NULL, run_delete_walls, walls_why_not },
};
```

In `GROUPS`, after the Session line: `{ "menu.table", "Table >", TABLE_ITEMS, N(TABLE_ITEMS), table_shown },`.
Add `#include "session.h"` if `menu_ui.c` doesn't have it yet (B3's Session group uses it).

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS.

- [ ] **Step 5: e2e**

`tests/e2e_menu.sh`, before its final `echo`:

```bash
# ☰ → Table → Delete all walls… asks, Delete deletes: two walls (select two tiles with Ctrl, :w), then the menu
occupied() {
    local v
    v=$(magick "$1" -crop 16x16+$(($2 - 8))+$(($3 - 8)) +repage -colorspace gray -format '%[fx:mean]' info:)
    awk -v v="$v" 'BEGIN { exit !(v < 0.8) }'
}
run --auto-file resources/images/toolIcons/area.png --exec "@down lctrl" --exec "@click 300 200" \
    --exec "@click 340 200" --exec "@up lctrl" --exec ":w" --exec "@wait 5" --exec "@click 500 380" \
    --exec "@wait 2" --exec "@shot $out/walls.png" --exec "@click 16 16" --exec "@wait 2" \
    --exec "@clickpanel menu menu.table" --exec "@wait 2" --exec "@clickpanel menu.sub menu.table.walls" \
    --exec "@wait 2" --exec "@panelrect dialog dialog.ok $out/del.txt" --exec "@clickpanel dialog dialog.ok" \
    --exec "@wait 5" --exec "@shot $out/nowalls.png"
[ -s "$out/del.txt" ] || fail "Delete all walls… did not ask"
occupied "$out/walls.png" 300 200 || fail "no wall to delete (see $out/toh.log)"
! occupied "$out/nowalls.png" 300 200 || fail "Delete all walls… left the wall"
```

`occupied` is `tests/e2e_hud.sh`'s check (empty tiles are light grey, the test picture mostly black). The click at
500 380 clears the tile selection before the first screenshot, so its outline doesn't count. `run` adds `@quit`.

Run: `make && ./tests/e2e_menu.sh && make e2e`
Expected: all OK.

### Task 4: Guides, commit

**Files:**
- Modify: `gmcontrols.md`, `README.md`

- [ ] **Step 1: Guides**

`gmcontrols.md`:
- section 4, **Delete**: after the `:c delete` line add:

```markdown
**One character:** **Delete…** in its action menu (or its character sheet) asks "Delete Mao?" (**Delete** /
**Cancel**). **All of them:** ☰ → **Table** → **Delete all characters…** ("Delete all 12 characters?"; greyed
out without characters).
```

- section 5, after the `:w delete` line:

```markdown
**One wall:** right click it (Drag tool): **Delete the wall…** asks "Delete the wall on [3|4]?" (greyed out
without a wall: "No wall here"). **All of them:** ☰ → **Table** → **Delete all walls…** ("Delete all 40 walls?").
```

- section 10, the action menu: "Its five entries" → "Its five entries (six for you: **Delete…** comes last)", and a
  table row `| Delete… | red | only for you: deletes the character after asking (section 4) |`.
- section 10, the tile menu paragraph: add "**Delete the wall…** (only for you) deletes the wall on that tile after
  asking."
- section 16, B1's list of the ☰ groups: add "**Table** (only for you): **Delete all characters…**, **Delete all
  walls…**." between Session and View.
- section 19 already lists "deleting characters, and walls" among the GM's things: no change.

`README.md`, Controls table: add
`| ☰ → Table (GM) | delete all characters / walls (asks first); Delete… in the action and tile menus for one |`.

- [ ] **Step 2: Commit**

```bash
git add src/radial_config.c src/radial_game.c src/sheet_ui.c src/menu_ui.c tests/core_test.c tests/e2e_menu.sh \
        tests/e2e_moves.sh gmcontrols.md README.md
git commit -m "Deleting: Delete… in the action menu, tile menu and sheet; ☰ → Table → Delete all"
```

Test mode: no new requirement (deleting has no turn, cost or cooldown).
