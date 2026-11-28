# E2 Background and Grid Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** ☰ → **Table** gets three GM entries:
- **Background picture…** (`:b`'s dialog);
- **Remove the background** (new: the table goes back to no background);
- **Switch to pointy hexes (unstable)** / **Switch to flat hexes (unstable)** (`:g`).

**Architecture:**
- `commands.c` (A2) gets `cmd_background_remove()` (an `OP_SET_BACKGROUND` without an image) and
  `cmd_grid_toggle()` (the `OP_GRID_ORIENTATION` `:g` sends; `:g` calls it now).
- A missing image already travels the network: `NOP_SET_BACKGROUND` has a `has_image` byte, and `ops_apply` passes
  `NULL` to `gfx_set_background_texture`.
- D5's Table group in `menu_ui.c` gets the three items.

**Tech Stack:** C11, A2 `commands.h`, B1 menu, D5 Table group, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (E2). Needs B1 and D5.

---

## Behaviour

- ☰ → **Table** (GM only):
  - **Background picture…** opens the PNG dialog, as `:b` does, and sends the picture to everyone.
  - **Remove the background** removes it for everyone. It is greyed out without a background ("No background").
  - **Switch to pointy hexes (unstable)**, or **Switch to flat hexes (unstable)** while the hexes are pointy, does
    what `:g` does. The entry's label follows the grid.
- The entries come after D5's two delete entries.
- Saves keep working as before: a table without a background saves without one.

## File structure

| File | Change |
|---|---|
| `src/commands.h`, `src/commands.c` | `cmd_background_remove`, `cmd_grid_toggle` |
| `src/console.c` | `:g` → `cmd_grid_toggle` |
| `src/menu_ui.c` | three Table items |
| `tests/core_test.c` | `test_table_background` |
| `tests/e2e_menu.sh` | the grid entry |
| `gmcontrols.md`, `README.md` | the entries |

`playercontrols.md` doesn't change: players don't see the Table group.

### Task 1: The commands and the entries

**Files:**
- Modify: `src/commands.h`, `src/commands.c`, `src/console.c`, `src/menu_ui.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: `extern Texture *stub_background;` (if not declared yet) and, after `test_table_menu` (D5):

```c
static void test_table_background(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    /* the picture: the PNG dialog for the background */
    stub_file_requests = 0;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.bg") && stub_file_requests == 1 && stub_file_kind == ACTION_BACKGROUND);
    panel_flush();
    /* removing: greyed out without one; with one it sends OP_SET_BACKGROUND without an image */
    gh->backgroundImage = NULL;
    open_group("menu.table");
    Texture *fake = vkr_texture_create(2, 2, NULL, false);
    gfx_set_background_texture(fake);
    CHECK(stub_background == fake);
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.nobg") && stub_background == fake); /* greyed out: gh has none */
    panel_close_all();
    panel_flush();
    gh->backgroundImage = fake;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.nobg") && stub_background == NULL);
    gh->backgroundImage = NULL;
    vkr_texture_release(fake);
    panel_close_all();
    panel_flush();
    /* the grid */
    bool flat = gh->isFlat;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.grid") && gh->isFlat != flat);
    panel_close_all();
    panel_flush();
    cmd_grid_toggle();
    CHECK(gh->isFlat == flat);
    reset_table();
}
```

In core tests `gfx_set_background_texture` is a stub that keeps the texture in `stub_background`. It doesn't touch
`gh->backgroundImage`, which the menu reads, so the test sets that field by hand. Call it from `main` after
`test_table_menu();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'cmd_grid_toggle'`.

- [ ] **Step 3: Implement**

`src/commands.h`:

```c
/* ---- the table (the GM) ---- */
void cmd_background_remove(void); /* no background, for everyone */
void cmd_grid_toggle(void);       /* :g: flat / pointy hexes, for everyone (unstable) */
```

`src/commands.c`:

```c
void cmd_background_remove(void) {
    Op op = { .type = OP_SET_BACKGROUND }; /* image NULL: none */
    ops_submit(&op);
}

void cmd_grid_toggle(void) {
    Op op = { .type = OP_GRID_ORIENTATION };
    ops_submit(&op);
}
```

`src/console.c`: `submit_simple(OP_GRID_ORIENTATION);` in the `:g` line becomes `cmd_grid_toggle();`. If
`submit_simple` has no other callers then, delete it (`grep -n submit_simple src/console.c`).

`src/menu_ui.c`, in the Table section (D5):

```c
static void run_background(void) { gfx_request_file(ACTION_BACKGROUND, NULL, 0, 0, 0, 0, 0, NULL, NULL, NULL); }
static const char *nobg_why_not(void) { return gh->backgroundImage ? NULL : "No background"; }
static void grid_label(char *o, size_t c) {
    snprintf(o, c, "%s", gh->isFlat ? "Switch to pointy hexes (unstable)" : "Switch to flat hexes (unstable)");
}
```

and `TABLE_ITEMS` becomes:

```c
static const MenuItem TABLE_ITEMS[] = {
    { "menu.table.chars", "Delete all characters…", NULL, run_delete_chars, chars_why_not },
    { "menu.table.walls", "Delete all walls…", NULL, run_delete_walls, walls_why_not },
    { "menu.table.bg", "Background picture…", NULL, run_background, NULL },
    { "menu.table.nobg", "Remove the background", NULL, cmd_background_remove, nobg_why_not },
    { "menu.table.grid", NULL, grid_label, cmd_grid_toggle, NULL },
};
```

`run_background` calls `gfx_request_file` directly (what `gfx_set_background_image(NULL)` does), so core tests see
it through their stub.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS (the `:g` tests too).

### Task 2: e2e, guides, commit

**Files:**
- Modify: `tests/e2e_menu.sh`, `gmcontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_menu.sh`, before its final `echo`:

```bash
# ☰ → Table → Switch to … hexes: the grid turns (the same tile's centre moves)
run --exec "@wait 2" --exec "@shot $out/grid-before.png" --exec "@click 16 16" --exec "@wait 2" \
    --exec "@clickpanel menu menu.table" --exec "@wait 2" --exec "@clickpanel menu.sub menu.table.grid" \
    --exec "@wait 5" --exec "@shot $out/grid-after.png"
[ "$(magick compare -metric AE "$out/grid-before.png" "$out/grid-after.png" null: 2>&1 | cut -d' ' -f1)" != 0 ] \
    || fail "Switch to … hexes did not change the grid"
```

`magick compare -metric AE` prints the number of differing pixels on stderr. The two shots differ only in the grid
and the closed menu, so a 0 means nothing changed.

Run: `make && ./tests/e2e_menu.sh && make e2e`
Expected: all OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 12, after the table:

```markdown
**Without typing:** ☰ → **Table** → **Background picture…** (as `:b`), **Remove the background** (for everyone;
greyed out without one: "No background"), and **Switch to pointy hexes (unstable)** / **Switch to flat hexes
(unstable)** (as `:g`).
```

and in section 16's list of the ☰ groups (D5), the Table line: "**Table** (only for you): **Delete all
characters…**, **Delete all walls…**, **Background picture…**, **Remove the background**, **Switch to … hexes
(unstable)**."

`README.md`: the ☰ → Table row (D5) becomes
`| ☰ → Table (GM) | delete all characters / walls (asks first), background picture or none, flat / pointy hexes; Delete… in the action and tile menus for one |`.

- [ ] **Step 3: Commit**

```bash
git add src/commands.h src/commands.c src/console.c src/menu_ui.c tests/core_test.c tests/e2e_menu.sh \
        gmcontrols.md README.md
git commit -m "Table menu: background picture, remove the background, flat / pointy hexes"
```

Test mode: no new requirement (the background and the grid are the GM's; no turn, cost or cooldown).
