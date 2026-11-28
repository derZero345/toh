# G1 Tile Menu Without Placeholders Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The right-click menus of an empty tile ("tile") and of someone else's character ("character") only hold
real entries. The placeholders go: "Main action", "Action 1–3", "Menu A/B", "Option A1–B4", "Nested 1–3" and
"GM action".

**Architecture:**
- `radial_config.c`'s TILE and CHARACTER tables keep the real entries the earlier plans added:
  - Create character, and Delete the wall (D5);
  - Make a waypoint here (E3);
  - Character sheet (D1);
  - Claim (D3).
- Two entries for everyone are new: **Centre the view here** and **Roll dice…** (F2's tray).
- The placeholder trees move into `tests/core_test.c` as a test-only menu config. The radial framework tests
  (submenus, nesting, disabled and hidden entries, the centre) keep running on it.
- `radial_game.c` loses its "Menu: …" placeholder branch.
- `tests/e2e_radial.sh` opens its submenu from a character's action menu, since the tile menu has no submenu any
  more.

**Tech Stack:** C11, radial menu config and rules, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (G1). Needs D1, D3, D5, E3 and F2, the
plans whose entries it keeps.

---

## Behaviour

- **An empty tile, or a tile with a wall** ("tile"), clockwise from the top:
  1. **Centre the view here** (everyone)
  2. **Roll dice…** (everyone): opens the dice tray, or leaves it open.
  3. **Create character** (the GM; greyed out on an occupied tile)
  4. **Delete the wall…** (the GM; greyed out without a wall: "No wall here")
  5. **Make a waypoint here…** (the GM)

  A player sees entries 1 and 2. The menu has no centre button.
- **Someone else's character** ("character", what a player gets on a character they don't control; the GM controls
  every character and gets its action menu):
  1. **Character sheet** (greyed out when the player may not see it)
  2. **Claim (ask the GM)** (greyed out when the character has an owner)
  3. **Centre the view here**

  No centre button.
- Your own character's action menu ("actions") doesn't change.
- Nothing in any menu writes "Menu: … on [r|c]" to the log any more.

## File structure

| File | Change |
|---|---|
| `src/radial_config.c` | TILE and CHARACTER with real entries only; the placeholder trees go; the header comment |
| `src/radial_game.c` | `view.center`, `dice.tray`; no placeholder branch |
| `tests/core_test.c` | the placeholder trees as `T_RADIAL`; `test_radial_menu` on it; the tile and character menu checks |
| `tests/e2e_radial.sh` | the submenu from a character's action menu |
| `tests/e2e_hud.sh` | Create character is `ring.3` |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the two menus |

### Task 1: The framework tests on their own config

**Files:**
- Modify: `tests/core_test.c`

This task only moves tests. Run it before the menus change, so the next task's failures are about the menus.

- [ ] **Step 1: The test config**

`tests/core_test.c`, before `test_radial_menu`. These are the placeholder trees as `radial_config.c` has them now,
with the GM entry last:

```c
/* The radial framework's own test menu: the old placeholder trees (a submenu with a nested submenu, a second
 * submenu to switch to, an entry that needs something on the tile and one only the GM sees). */
#define T_ACT(id_, label_, ...) \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = HUD_ACCENT_BLUE, .kind = RADIAL_ACTION, __VA_ARGS__ }
#define T_SUB(id_, label_, children_)                                                                      \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = HUD_ACCENT_BLUE, .kind = RADIAL_SUBMENU, \
      RADIAL_CHILDREN(children_) }
static const RadialEntry T_NESTED[] = { T_ACT("nested.1", "Nested 1"), T_ACT("nested.2", "Nested 2"),
                                        T_ACT("nested.3", "Nested 3") };
static const RadialEntry T_SUB_A[] = {
    T_ACT("a.1", "Option A1"), T_ACT("a.2", "Option A2"), T_SUB("a.more", "More (A)", T_NESTED),
    T_ACT("a.3", "Option A3"), T_ACT("a.4", "Option A4", .enabled_if = "occupied"),
    T_ACT("a.5", "Option A5"), T_ACT("a.6", "Option A6"),
};
static const RadialEntry T_SUB_B[] = { T_ACT("b.1", "Option B1"), T_ACT("b.2", "Option B2"),
                                       T_ACT("b.3", "Option B3"), T_ACT("b.4", "Option B4") };
static const RadialEntry T_CENTER = T_ACT("center", "Main action");
static const RadialEntry T_TILE[] = {
    T_ACT("action.1", "Action 1"),
    T_ACT("action.2", "Action 2"),
    T_SUB("menu.a", "Menu A", T_SUB_A),
    T_ACT("action.3", "Action 3 (needs something on the tile)", .enabled_if = "occupied"),
    T_SUB("menu.b", "Menu B", T_SUB_B),
    T_ACT("action.gm", "GM action", .visible_if = "gm"),
};
static const RadialMenu T_RADIAL[] = { { "tile", &T_CENTER, T_TILE, (int)(sizeof(T_TILE) / sizeof(T_TILE[0])) } };
```

`RADIAL_CHILDREN` is `radial.h`'s, as `radial_config.c` uses it. The rules `occupied` and `gm` come from
`radial_game_init`, which the test calls first.

- [ ] **Step 2: `test_radial_menu` on it**

In `test_radial_menu`:
- `radial_use_config(NULL, 0);` at the top becomes `radial_use_config(T_RADIAL, 1);`.
- The count line `CHECK(radial_part_point("ring.7", …) && !radial_part_point("ring.8", …) && …)`, or
  `ring.9` / `ring.10` after D5 and E3, becomes:

  ```c
    CHECK(radial_part_point("ring.6", &x, &y) && !radial_part_point("ring.7", &x, &y) && !radial_part_point("parent.1", &x, &y));
  ```

  The test menu has six entries: Create character, Delete the wall and Make a waypoint are not in it.
- After the "an invalid config opens nothing" part, `radial_use_config(NULL, 0);` becomes
  `radial_use_config(T_RADIAL, 1);`, so the window-edge check still opens a menu called "tile" with a centre. At
  the end of the function, add `radial_use_config(NULL, 0);` so later tests get the game's menus.

Everything else in the test reads entries by position: `ring.1` is action.1, `ring.4` the disabled action.3,
`ring.3` / `parent.5` the submenus, the player's `ring.5` / `!ring.6`, the wall-enabled `ring.4`, and `center`.
Those positions are the same in `T_TILE`.

- [ ] **Step 3: Run the tests**

Run: `make test`
Expected: PASS, with nothing changed in the game yet.

- [ ] **Step 4: Commit**

```bash
git add tests/core_test.c
git commit -m "Radial tests: the framework checks on their own test menu"
```

### Task 2: The real menus

**Files:**
- Modify: `src/radial_config.c`, `src/radial_game.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: `test_create_character_menu` (the GM's Create character on an empty tile). Its
`rad_click("ring.7"); /* the GM's 7th entry */` becomes `rad_click("ring.3"); /* the GM's 3rd entry */`. The
player check `CHECK(!radial_part_point("ring.7", &px, &py) && !radial_part_point("ring.6", &px, &py));` becomes:

```c
    CHECK(radial_part_point("ring.2", &px, &py) && !radial_part_point("ring.3", &px, &py)); /* Centre, Roll dice */
```

Add a new test after it:

```c
/* G1: the tile and character menus hold real entries only */
static bool has_placeholder(const RadialEntry *e, int n) {
    for (int i = 0; i < n; i++) {
        if (!strncmp(e[i].id, "action.", 7) || !strncmp(e[i].id, "menu.", 5) || !strcmp(e[i].id, "center"))
            return true;
        if (e[i].children && has_placeholder(e[i].children, e[i].nchildren)) return true;
    }
    return false;
}

static void test_tile_menus(void) {
    reset_table();
    stub_client = false;
    for (int i = 0; i < RADIAL_NMENUS; i++) {
        const RadialMenu *m = &RADIAL_MENUS[i];
        CHECK(!has_placeholder(m->entries, m->count));
        if (!strcmp(m->id, "tile") || !strcmp(m->id, "character")) CHECK(m->center == NULL);
    }
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    /* the GM's tile menu: five entries; Centre moves the view, Roll dice opens the tray */
    Hex empty = { 6, 6 };
    CHECK(radial_game_open(hex_center(empty)) && !strcmp(radial_menu_id(), "tile"));
    rad_settle();
    float px, py;
    CHECK(radial_part_point("ring.5", &px, &py) && !radial_part_point("ring.6", &px, &py));
    stub_centered = 0;
    CHECK(rad_click("ring.1") && stub_centered == 1);
    rad_settle();
    CHECK(radial_game_open(hex_center(empty)));
    rad_settle();
    CHECK(rad_click("ring.2") && dice_ui_open());
    rad_settle();
    CHECK(radial_game_open(hex_center(empty)));
    rad_settle();
    CHECK(rad_click("ring.2") && dice_ui_open()); /* again: it stays open */
    rad_settle();
    dice_ui_toggle();
    panel_flush();
    /* a player on someone else's character: sheet, claim, centre */
    add_character((Hex){ 5, 5 }, 3, "");
    stub_client = true;
    CHECK(radial_game_open(hex_center((Hex){ 5, 5 })) && !strcmp(radial_menu_id(), "character"));
    rad_settle();
    CHECK(radial_part_point("ring.3", &px, &py) && !radial_part_point("ring.4", &px, &py));
    stub_centered = 0;
    CHECK(rad_click("ring.3") && stub_centered == 1);
    rad_settle();
    stub_client = false;
    reset_table();
}
```

`stub_centered` is the counter of the `gfx_center_on` stub that E3 adds to `tests/core_stubs.c` (declare it
`extern int stub_centered;` if the file doesn't yet). `dice_ui.h` is included since F2. Call the new test from `main` after
`test_create_character_menu();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make test`
Expected: FAIL: `has_placeholder` finds `action.1` in TILE, and `ring.3` is not Create character yet.

- [ ] **Step 3: The menus**

`src/radial_config.c`:
- Delete `NESTED`, `SUB_A`, `SUB_B` and `CENTER`.
- TILE and CHARACTER become:

```c
/* a hex without a character: an empty tile or a wall */
static const RadialEntry TILE[] = {
    ACTION("view.center", "Centre the view here", HUD_ACCENT_BLUE),
    ACTION("dice.tray", "Roll dice…", HUD_ACCENT_GOLD),
    ACTION("char.create", "Create character", HUD_ACCENT_GREEN, .visible_if = "gm", .enabled_if = "!occupied"),
    ACTION("delete.wall", "Delete the wall…", HUD_ACCENT_RED, .visible_if = "gm", .enabled_if = "wall"),
    ACTION("waypoint.create", "Make a waypoint here…", HUD_ACCENT_BLUE, .visible_if = "gm"),
};

/* a character you don't control (a player on someone else's; the GM controls every character) */
static const RadialEntry CHARACTER[] = {
    ACTION("char.sheet", "Character sheet", HUD_ACCENT_INFO, .enabled_if = "can_see"),
    ACTION("char.claim", "Claim (ask the GM)", HUD_ACCENT_GOLD, .visible_if = "!gm", .enabled_if = "unowned"),
    ACTION("view.center", "Centre the view here", HUD_ACCENT_BLUE),
};
```

  These are the entries D1, D3, D5 and E3 added, with the same ids, labels and rules, plus the two new ones.
- In `RADIAL_MENUS`, `MENU("tile", &CENTER, TILE)` and `MENU("character", &CENTER, CHARACTER)` become
  `MENU("tile", NULL, TILE)` and `MENU("character", NULL, CHARACTER)`.
- The header comment's sentence about placeholders ("\"tile\" and \"character\" (other hexes) are still
  placeholders, …") becomes:

  ```c
   * attacked tile and "block" the toggle ring of a block's directions on the blocked tile (target_ui.h). "tile" is the
   * menu of a hex without a character (an empty tile or a wall), "character" the one of a character you don't control.
  ```

`src/radial_game.c`, `on_event`: add `#include "dice_ui.h"`. Before `} else if (strcmp(ev->id, "info") == 0) {`,
add:

```c
        } else if (strcmp(ev->id, "view.center") == 0) {
            gfx_center_on((Hex){ ev->target.row, ev->target.col });
        } else if (strcmp(ev->id, "dice.tray") == 0) {
            if (!dice_ui_open()) dice_ui_toggle();
```

and delete the last branch:

```c
        } else { /* placeholder entries: they only say what was chosen */
            console_log("Menu: %s on [%d|%d]", ev->id, ev->target.row, ev->target.col);
        }
```

so the chain ends with the last real entry's `}`. Every id in the menus has its branch, so nothing reaches the end
of the chain.

`gfx_center_on(Hex)` is `app.h`'s (E3 uses it for Go). Its core-test stub counts calls in `stub_centered`.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS. `test_radial_menu` runs on `T_RADIAL` (Task 1), so the new menus don't touch it.

- [ ] **Step 5: Commit**

```bash
git add src/radial_config.c src/radial_game.c tests/core_test.c
git commit -m "Tile and character menus: real entries only; Centre the view here, Roll dice"
```

### Task 3: e2e, guides, commit

**Files:**
- Modify: `tests/e2e_radial.sh`, `tests/e2e_hud.sh`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_hud.sh`, line 61: `--exec "@clickradial ring.7"` (Create character on the empty tile `$R`) becomes
`--exec "@clickradial ring.3"`.

`tests/e2e_radial.sh`: the submenu now comes from a character's action menu. Its ring.1 is **Minor action**, a
submenu. Change the script's run:

```bash
pic=resources/images/toolIcons/area.png
timeout 60 ./toh --size 600x500 --auto-file "$pic" \
    --exec "@click 300 220" --exec ":c" --exec "@wait 5" --exec "@click 500 60" --exec "@wait 5" \
    --exec "@rclick 300 220" --exec "@wait 20" \
    --exec "@radialpoint ring.1 $out/r1" --exec "@radialpoint ring.2 $out/r2" --exec "@radialpoint center $out/c" \
    --exec "@shot $out/open.png" \
    --exec "@clickradial ring.1" --exec "@wait 20" \
    --exec "@radialpoint ring.1 $out/s1" --exec "@radialpoint parent.1 $out/p1" --exec "@move 590 490" \
    --exec "@wait 2" --exec "@shot $out/sub.png" \
```

and keep the rest of the run (Esc, the right drag, the right click on 450 330 and on the menu) as it is. In the
checks:
- `p3=$(beside $(cat "$out/p3") $cx $cy 12)` becomes `p1=$(beside $(cat "$out/p1") $cx $cy 12)`;
- `blue "$out/sub.png" $p3` becomes `blue "$out/sub.png" $p1`;
- `[ -s "$out/s1" ] && [ -s "$out/p3" ]` becomes `[ -s "$out/s1" ] && [ -s "$out/p1" ]`.

The action menu has no centre button, but `@radialpoint center` still gives the menu's middle, which the script
uses to find points along the ring. The character's picture under the menu is covered by the inner ring, so the
`dark` checks on ring points are not affected. The comment at the top ("a right click on a tile opens it, a submenu
ring grows …") becomes "a right click on a character opens its action menu, a submenu ring grows …".

`@click 500 60` clears the selection before the right click, as `tests/e2e_moves.sh` does. Without it the HUD's
character tab would show, and that doesn't matter to the ring checks.

Run: `make && ./tests/e2e_radial.sh && ./tests/e2e_hud.sh && make e2e`
Expected: all OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, the radial menu section: in the paragraph after the key table ("On a character you control …"),
replace the sentences from "A tile with another character gets a slightly different menu" to "\"GM action\" is
only shown to you." with:

```markdown
The menu of a tile without a character (an empty tile or a wall) has **Centre the view here**, **Roll dice…** (the
dice tray), **Create character** (greyed out on a wall: "Needs an empty tile"; it starts the creation steps with
that tile, section 4), **Delete the wall…** (greyed out without a wall) and **Make a waypoint here…**. Players see
only the first two. On a character they don't control, players get **Character sheet**, **Claim (ask the GM)** and
**Centre the view here**.
```

Keep the paragraph's last sentences (left clicks while the menu is open; the keyboard sentence, which G2 changes).
If D5's or E3's change already lists their entries in this paragraph, the new text above replaces those mentions
too. The Test attack and Test block tables stay: those are placeholders of the rules, not of the menu.

`playercontrols.md`, section 9 (the menu): replace the line "On other tiles the entries are placeholders: choosing
one writes `Menu: <entry> on [row|col]` to the log." with:

```markdown
**Right-click** your character for its actions. On someone else's character: **Character sheet**, **Claim (ask the
GM)** and **Centre the view here**. On an empty tile: **Centre the view here** and **Roll dice…**.
```

`README.md`, Controls table: the right-click row becomes
`| Right click | your character: its actions; another character: sheet, claim, centre; a tile: centre, dice (GM: create character, delete the wall, waypoint) |`.

- [ ] **Step 3: Commit**

```bash
git add tests/e2e_radial.sh tests/e2e_hud.sh gmcontrols.md playercontrols.md README.md
git commit -m "Tile menu cleanup: e2e and guides"
```

Test mode: no new requirement. The new entries (Centre the view, Roll dice) need nothing, and the kept ones keep
their own rules.
