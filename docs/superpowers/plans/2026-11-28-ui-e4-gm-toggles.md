# E4 GM Toggles Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** ☰ → **Table** gets **Turn on GM mode (free moves)** / **Turn off GM mode (free moves)** (`:gm`) and
**Turn on test mode** / **Turn off test mode** (`:tm`). A **GM MODE** label shows at the top of the map while GM
mode is on, as **TEST MODE** already does for test mode.

**Architecture:**
- Two `MenuItem`s in D5's Table group in `menu_ui.c`. Their labels read `gh->gameMaster` / `gh->testMode`, and they
  run A2's `cmd_game_master_toggle()` and `cmd_test_mode(-1)`.
- `graphics.c`'s `draw_test_mode` draws one more top label, and the labels' order is fixed in a small pure function
  the tests can check: `top_labels()` in a new `src/top_labels.c`.

**Tech Stack:** C11, A2 `commands.h`, B1 menu, D5 Table group, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (E4). Needs A2, B1 and D5. Decided with the
user (2026-11-28): the two toggles go in ☰ → Table, the TEST MODE label stays, and a GM MODE label is added.

---

## Behaviour

- ☰ → **Table** (GM only), after E2's entries:
  - **Turn on GM mode (free moves)**, or **Turn off GM mode (free moves)** while it is on. It does what `:gm` does:
    a plain left click on a tile moves the selected character there without range limits. It is local to your
    window.
  - **Turn on test mode** / **Turn off test mode** does what `:tm` does, for the whole table, with the same log
    lines (`Test mode on: actions ignore turns, used actions and stamina` / `Test mode off`).
- **Labels at the top of the map:** **GM MODE** (grey) while GM mode is on, then **TEST MODE** (gold), then the
  phase label, each on its own row.
  - Only the GM sees GM MODE: GM mode is theirs.
  - Everyone sees TEST MODE and the phase, as today.
- `:gm` and `:tm` still work and show the same labels.

## File structure

| File | Change |
|---|---|
| `src/top_labels.h`, `src/top_labels.c` | new: which labels, in which order |
| `src/graphics.c` | `draw_test_mode` draws `top_labels()` |
| `src/menu_ui.c` | the two Table items |
| `Makefile` | `src/top_labels.c` in `CORE_SRC` |
| `tests/core_test.c` | `test_top_labels`, `test_table_toggles` |
| `tests/e2e_menu.sh` | test mode through the menu |
| `gmcontrols.md`, `README.md` | the entries, the GM MODE label |

`playercontrols.md` doesn't change: players don't see the Table group, and GM MODE is the GM's own. Its test mode
note ("the GM can turn on test mode…") stays true.

### Task 1: The labels

**Files:**
- Create: `src/top_labels.h`, `src/top_labels.c`
- Modify: `src/graphics.c`, `Makefile`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "top_labels.h"` and:

```c
/* ---- the labels at the top of the map (E4) ---- */

static void test_top_labels(void) {
    reset_table();
    TopLabel l[TOP_LABELS_MAX];
    gh->gameMaster = false;
    gh->testMode = false;
    CHECK(top_labels(l) == 0);
    gh->gameMaster = true;
    gh->testMode = true;
    int n = top_labels(l);
    CHECK(n == 2 && !strcmp(l[0].text, "GM MODE") && l[0].accent == HUD_ACCENT_GREY);
    CHECK(!strcmp(l[1].text, "TEST MODE") && l[1].accent == HUD_ACCENT_GOLD);
    gh->gameMaster = false;
    CHECK(top_labels(l) == 1 && !strcmp(l[0].text, "TEST MODE"));
    gh->testMode = false;
    reset_table();
}
```

`reset_table` resets `testMode` but not `gameMaster`, so the test sets both itself and leaves both off. Call it
from `main` after `test_test_mode();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: top_labels.h: No such file or directory`.

- [ ] **Step 3: Write `src/top_labels.h`**

```c
/* The labels at the top of the map, top to bottom: GM MODE (the local :gm), TEST MODE (:tm, the whole table), the
 * round's phase (phases.h). graphics.c draws them; the order is here so the tests can check it. */
#ifndef TOH_TOP_LABELS_H
#define TOH_TOP_LABELS_H

#include "app.h"
#include "hud_theme.h"

#define TOP_LABELS_MAX 3

typedef struct {
    char text[CHAR_NAME_MAX + 48];
    HudAccent accent;
} TopLabel;

int top_labels(TopLabel out[TOP_LABELS_MAX]);

#endif
```

(`HudAccent` is in `hud_theme.h`.)

- [ ] **Step 4: Write `src/top_labels.c`**

```c
/* The labels at the top of the map (see top_labels.h). */
#include "top_labels.h"

#include "phases.h"

#include <stdio.h>

int top_labels(TopLabel out[TOP_LABELS_MAX]) {
    int n = 0;
    if (gh->gameMaster) out[n++] = (TopLabel){ "GM MODE", HUD_ACCENT_GREY };
    if (gh->testMode) out[n++] = (TopLabel){ "TEST MODE", HUD_ACCENT_GOLD };
    if (phases_label(out[n].text, sizeof(out[n].text))) {
        out[n].accent = gh->phase == PHASE_RESOLVE ? HUD_ACCENT_RED : HUD_ACCENT_BLUE;
        n++;
    }
    return n;
}
```

`phases_label` writes the phase text ("Declaring: Mao" and the like) and returns false outside initiative.
`phases.c` is in `CORE_SRC`.

`src/graphics.c`: add `#include "top_labels.h"`, and `draw_test_mode` becomes:

```c
static void draw_test_mode(void) {
    TopLabel l[TOP_LABELS_MAX];
    int n = top_labels(l);
    for (int i = 0; i < n; i++) draw_top_label(l[i].text, i, HUD_THEME.accent[l[i].accent]);
}
```

Rename it `draw_top_labels` (and its one call) while there: it draws more than test mode now.

Add `src/top_labels.c` to `CORE_SRC`.

C1's session chip and D1's sheet sit at the right edge, below the top row. The labels are centred, so three
rows of them don't reach either.

- [ ] **Step 5: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 2: The Table entries

**Files:**
- Modify: `src/menu_ui.c`, `tests/core_test.c`, `tests/e2e_menu.sh`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`, after `test_table_background` (E2). A2's stub `io_toggle_game_master` only counts the calls
(`stub_gm_toggles`), so the test sets `gh->gameMaster` by hand for the label:

```c
static void test_table_toggles(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    gh->testMode = false;
    stub_gm_toggles = 0;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.gm") && stub_gm_toggles == 1);
    panel_close_all();
    panel_flush();
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.tm") && gh->testMode && strstr(stub_last_log, "Test mode on"));
    panel_close_all();
    panel_flush();
    open_group("menu.table");
    t_click(MENU_SUB_PANEL, "menu.table.tm");
    CHECK(!gh->testMode && strstr(stub_last_log, "Test mode off"));
    panel_close_all();
    panel_flush();
    /* the labels follow */
    char t[64];
    gh->gameMaster = true;
    menu_ui_item_label("menu.table.gm", t, sizeof(t));
    CHECK(!strcmp(t, "Turn off GM mode (free moves)"));
    gh->gameMaster = false;
    menu_ui_item_label("menu.table.gm", t, sizeof(t));
    CHECK(!strcmp(t, "Turn on GM mode (free moves)"));
    menu_ui_item_label("menu.table.tm", t, sizeof(t));
    CHECK(!strcmp(t, "Turn on test mode"));
    reset_table();
}
```

`extern int stub_gm_toggles;` is A2's. `menu_ui_item_label` is new (Step 3): the label an item shows, for tests.
Call the test from `main` after `test_table_background();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: FAIL (no `menu.table.gm`), and `menu_ui_item_label` undeclared.

- [ ] **Step 3: Implement**

`src/menu_ui.c`, in the Table section:

```c
static void gm_label(char *o, size_t c) {
    snprintf(o, c, "%s", gh->gameMaster ? "Turn off GM mode (free moves)" : "Turn on GM mode (free moves)");
}
static void tm_label(char *o, size_t c) { snprintf(o, c, "%s", gh->testMode ? "Turn off test mode" : "Turn on test mode"); }
static void run_tm(void) { cmd_test_mode(-1); }
```

and at the end of `TABLE_ITEMS` (after E2's grid item):

```c
    { "menu.table.gm", NULL, gm_label, cmd_game_master_toggle, NULL },
    { "menu.table.tm", NULL, tm_label, run_tm, NULL },
```

The Table group now has 7 items, within `HUD_MAX_ROWS` (12).

A test helper, at the end of `menu_ui.c`:

```c
void menu_ui_item_label(const char *key, char *out, size_t cap) {
    out[0] = '\0';
    for (int g = 0; g < N(GROUPS); g++)
        for (int i = 0; i < GROUPS[g].n; i++) {
            const MenuItem *it = &GROUPS[g].items[i];
            if (strcmp(it->key, key)) continue;
            if (it->label_fn) it->label_fn(out, cap);
            else snprintf(out, cap, "%s", it->label ? it->label : "");
            return;
        }
}
```

and in `src/menu_ui.h`: `void menu_ui_item_label(const char *key, char *out, size_t cap); /* tests: an item's label */`
(add `#include <stddef.h>`).

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS, `test_test_mode` too.

- [ ] **Step 5: e2e**

`tests/e2e_menu.sh`, before its final `echo`:

```bash
# ☰ → Table → Turn on test mode: the log says so
run --exec "@click 16 16" --exec "@wait 2" --exec "@clickpanel menu menu.table" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.table.tm" --exec "@wait 2" --exec "@logfile $out/tm.txt"
grep -q "Test mode on" "$out/tm.txt" || fail "Turn on test mode did not turn it on: $(tail -3 "$out/tm.txt")"
```

Run: `make && ./tests/e2e_menu.sh && make e2e`
Expected: all OK.

### Task 3: Guides, commit

**Files:**
- Modify: `gmcontrols.md`, `README.md`

- [ ] **Step 1: Guides**

`gmcontrols.md`:
- section 6, after the `:gm` row's table: "Or ☰ → **Table** → **Turn on GM mode (free moves)** (**Turn off …**
  while it is on). While it is on, a grey **GM MODE** label shows at the top of the map (only for you)."
- the Test mode section (`### Test mode`), the "Only the GM can switch it" bullet: "Only the GM can switch it
  (`:tm`, or ☰ → **Table** → **Turn on test mode** / **Turn off test mode**). … a gold **TEST MODE** label shows at
  the top of the map while it is on, below **GM MODE** if that is on too."
- section 16's list of the ☰ groups, the Table line (D5, E2): add "**Turn on/off GM mode (free moves)**, **Turn
  on/off test mode**".

`README.md`: the ☰ → Table row becomes
`| ☰ → Table (GM) | delete all characters / walls (asks first), background picture or none, flat / pointy hexes, GM mode and test mode on / off |`.

- [ ] **Step 2: Commit**

```bash
git add src/top_labels.h src/top_labels.c src/graphics.c src/menu_ui.h src/menu_ui.c Makefile tests/core_test.c \
        tests/e2e_menu.sh gmcontrols.md README.md
git commit -m "Table menu: GM mode and test mode toggles; a GM MODE label at the top"
```

Test mode: no new requirement. This plan only gives the existing toggle a menu entry, so the test-mode code and
`test_test_mode` don't change; the Test mode section of `gmcontrols.md` gets the new way to switch it (Step 1).
