# E3 Waypoints and Go To Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Waypoints without the console:
- ☰ → View → **Waypoints…** (everyone) lists them, and a click centres the view on one. It also has a **Go to**
  row (row and column), and the GM gets **Delete**.
- The GM makes a waypoint from the tile menu: **Make a waypoint here…** asks for a name, and an existing name moves
  that waypoint.

**Architecture:**
- The waypoint work moves from `console.c` into `commands.c` (A2):
  - `cmd_find_waypoint`;
  - `cmd_waypoint_set` (the checks and log lines of `tp waypoint create`);
  - `cmd_waypoint_delete`;
  - `cmd_waypoint_name_problem`.
  `console.c` calls them, with the same texts as today.
- A new `src/waypoints_ui.c` holds two panels: the list (paged, rebuilt when the number of waypoints on the page
  changes) and the name dialog.
- The radial config gets a GM entry in the tile menu.

**Tech Stack:** C11, A1 panels and dialogs, A2 `commands.h`, B1 menu, the radial menu config, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (E3). Needs A1, A2 and B1. No rename (move
= the same name on another tile, delete + create = a new name) and no marks on the map: both stay out, as in the
roadmap.

---

## Behaviour

- **The Waypoints panel** (☰ → View → **Waypoints…**, everyone), in the middle of the window, with a ✕:
  - one button per waypoint, `Camp [3|7]`, 8 per page in the order they were made. A click centres the view on
    it, as `tp Camp` does; the panel stays open.
  - The GM gets a red **Delete** beside each. It asks "Delete the waypoint Camp?" (**Delete** / **Cancel**) and
    logs "Deleted waypoint Camp".
  - Below: `<` / `Page 1 of 2` / `>` (greyed out at the ends), shown only with more than 8 waypoints.
  - Without waypoints: "No waypoints yet", and for the GM "No waypoints yet: right click a tile, then Make a
    waypoint here".
  - **Go to**: **Row** and **Column** fields and **Go** (Enter in either field = Go) centre the view on that tile,
    as `tp 3 7` does. Bad numbers say "Row and column are whole numbers".
  - The panel follows waypoints others make or delete while it is open.
- **Making one** (GM): the tile menu of a tile without a character has **Make a waypoint here…**. A small dialog
  asks **Name** (1 to 31 bytes):
  - With a new name the button says **Create** ("Created waypoint Camp at [3|7]").
  - With an existing name it says **Move** ("Moved waypoint Camp to [3|7]").
  - "waypoint" and "wp" are refused ("\"wp\" can't be used as a waypoint name"), as in the console.
  - **Cancel** or Esc closes it.
- Players can use the panel and Go to, but they don't get Delete or the tile menu entry.

## File structure

| File | Change |
|---|---|
| `src/commands.h`, `src/commands.c` | the waypoint functions |
| `src/console.c` | `tp waypoint …` on top of them |
| `src/waypoints_ui.h`, `src/waypoints_ui.c` | new: the list and the name dialog |
| `src/menu_ui.c` | View → Waypoints… |
| `src/radial_config.c`, `src/radial_game.c` | `waypoint.create` |
| `Makefile` | `src/waypoints_ui.c` in `CORE_SRC` |
| `tests/core_stubs.c` | `gfx_center_on` records the tile |
| `tests/core_test.c` | `test_waypoint_commands`, `test_waypoints_panel`, `test_waypoint_entry` |
| `tests/e2e_menu.sh` | Go to through the panel |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the panel, the entry |

### Task 1: The waypoint commands

**Files:**
- Modify: `src/commands.h`, `src/commands.c`, `src/console.c`, `tests/core_stubs.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_stubs.c`: `gfx_center_on` isn't stubbed yet (console.c, its only caller, isn't in the core tests).
Add:

```c
int stub_centered;
Hex stub_center_tile;
void gfx_center_on(Hex h) {
    stub_centered++;
    stub_center_tile = h;
}
```

`tests/core_test.c`: `extern int stub_centered; extern Hex stub_center_tile;` and:

```c
/* ---- waypoints without the console (E3) ---- */

static void test_waypoint_commands(void) {
    reset_table(); /* also clears the waypoints */
    stub_client = false;
    CHECK(cmd_waypoint_set("Camp", (Hex){ 3, 7 }) && !strcmp(stub_last_log, "Created waypoint Camp at [3|7]"));
    CHECK(cmd_find_waypoint("camp") && cmd_find_waypoint("camp")->tile.col == 7);
    CHECK(cmd_waypoint_set("camp", (Hex){ 1, 1 }) && !strcmp(stub_last_log, "Moved waypoint Camp to [1|1]"));
    CHECK(gh->waypoints.count == 1);
    CHECK(!cmd_waypoint_set("wp", (Hex){ 0, 0 }) && !strcmp(stub_last_log, "\"wp\" can't be used as a waypoint name"));
    CHECK(!cmd_waypoint_set("", (Hex){ 0, 0 }));
    CHECK(cmd_waypoint_name_problem("Camp") == NULL && cmd_waypoint_name_problem("") != NULL);
    CHECK(cmd_waypoint_delete("CAMP") && gh->waypoints.count == 0 && !strcmp(stub_last_log, "Deleted waypoint Camp"));
    CHECK(!cmd_waypoint_delete("Camp") && !strcmp(stub_last_log, "No waypoint named \"Camp\""));
    /* players: refused */
    stub_client = true;
    CHECK(!cmd_waypoint_set("Camp", (Hex){ 0, 0 }) && gh->waypoints.count == 0);
    stub_client = false;
    reset_table();
}
```

Call it from `main` after A2's command tests.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'cmd_waypoint_set'`.

- [ ] **Step 3: Implement**

`src/commands.h`:

```c
/* ---- waypoints (create / move / delete: the GM; ops refuse it for players) ---- */
Waypoint *cmd_find_waypoint(const char *name); /* ignores ASCII case; NULL if none */
/* Why name can't be a waypoint's ("Missing waypoint name", "\"wp\" can't be used as a waypoint name", "Waypoint
 * names can be at most 31 characters long"), NULL if it can. */
const char *cmd_waypoint_name_problem(const char *name);
/* tp waypoint create: creates name at tile, or moves the waypoint with that name; logs what it did or why not. */
bool cmd_waypoint_set(const char *name, Hex tile);
bool cmd_waypoint_delete(const char *name); /* tp waypoint delete; logs */
```

`src/commands.c`:

```c
/* ---- waypoints ---- */

Waypoint *cmd_find_waypoint(const char *name) {
    for (int i = 0; name && i < gh->waypoints.count; i++)
        if (strcasecmp(gh->waypoints.items[i].name, name) == 0) return &gh->waypoints.items[i];
    return NULL;
}

const char *cmd_waypoint_name_problem(const char *name) {
    static char why[64];
    if (!name || !name[0]) return "Missing waypoint name";
    if (!strcasecmp(name, "waypoint") || !strcasecmp(name, "wp")) {
        snprintf(why, sizeof(why), "\"%s\" can't be used as a waypoint name", name);
        return why;
    }
    if (strlen(name) >= WAYPOINT_NAME_MAX) {
        snprintf(why, sizeof(why), "Waypoint names can be at most %d characters long", WAYPOINT_NAME_MAX - 1);
        return why;
    }
    return NULL;
}

bool cmd_waypoint_set(const char *name, Hex tile) {
    const char *why = cmd_waypoint_name_problem(name);
    if (why) {
        console_log("%s", why);
        return false;
    }
    Waypoint *w = cmd_find_waypoint(name);
    bool existed = w != NULL;
    char shown[WAYPOINT_NAME_MAX];
    snprintf(shown, sizeof(shown), "%s", existed ? w->name : name);
    Op op = { .type = OP_WAYPOINT_SET, .tile = tile };
    snprintf(op.name, sizeof(op.name), "%s", name);
    if (ops_submit(&op) != OPR_OK) return false;
    if (existed) console_log("Moved waypoint %s to [%d|%d]", shown, tile.row, tile.col);
    else console_log("Created waypoint %s at [%d|%d]", shown, tile.row, tile.col);
    return true;
}

bool cmd_waypoint_delete(const char *name) {
    Waypoint *w = cmd_find_waypoint(name);
    if (!w) {
        console_log("No waypoint named \"%s\"", name ? name : "");
        return false;
    }
    Op op = { .type = OP_WAYPOINT_DELETE };
    snprintf(op.name, sizeof(op.name), "%s", w->name);
    if (ops_submit(&op) != OPR_OK) return false;
    console_log("Deleted waypoint %s", op.name);
    return true;
}
```

(add `#include <strings.h>` if `commands.c` doesn't have it).

`src/console.c`:
- delete `find_waypoint`; its callers use `cmd_find_waypoint`;
- `is_waypoint_keyword` stays (`cmd_teleport` uses it to spot `tp waypoint`);
- in `cmd_waypoint`, the delete branch becomes `cmd_waypoint_delete(name); return;`;
- the create branch keeps the "Missing waypoint name" check (`a->argc < 4`) and the coordinates
  (`parse_coords` / `default_waypoint_tile` and their two messages). Its keyword and length checks and the op
  become `cmd_waypoint_set(name, tile);`. Check the name before the coordinates, as today: call
  `cmd_waypoint_name_problem(name)` first and log it if set, then parse the coordinates, then `cmd_waypoint_set`.

The log texts stay the same, so the console's waypoint tests pass unchanged.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add src/commands.h src/commands.c src/console.c tests/core_stubs.c tests/core_test.c
git commit -m "Waypoint commands: find, set, delete and the name checks, shared by the console and the UI"
```

### Task 2: The panels

**Files:**
- Create: `src/waypoints_ui.h`, `src/waypoints_ui.c`
- Modify: `src/menu_ui.c`, `Makefile`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "waypoints_ui.h"` and:

```c
static void add_waypoint(const char *name, int row, int col) {
    Waypoint w = { .tile = { row, col } };
    snprintf(w.name, sizeof(w.name), "%s", name);
    da_push(&gh->waypoints, w);
}

static void test_waypoints_panel(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    for (int i = 0; i < 9; i++) {
        char n[8];
        snprintf(n, sizeof(n), "W%d", i);
        add_waypoint(n, i, 2 * i);
    }
    waypoints_ui_open();
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(WAYPOINTS_PANEL, "wp.7.go", &r) && panel_part_rect(WAYPOINTS_PANEL, "wp.7.del", &r));
    stub_centered = 0;
    CHECK(t_click(WAYPOINTS_PANEL, "wp.3.go") && stub_centered == 1 && stub_center_tile.col == 6);
    CHECK(panel_find(WAYPOINTS_PANEL)); /* stays open */
    /* page 2: one waypoint, the rows shrink */
    CHECK(t_click(WAYPOINTS_PANEL, "wp.next"));
    panel_update(false);
    CHECK(panel_part_rect(WAYPOINTS_PANEL, "wp.0.go", &r) && !panel_part_rect(WAYPOINTS_PANEL, "wp.1.go", &r));
    /* delete asks first */
    CHECK(t_click(WAYPOINTS_PANEL, "wp.0.del"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && gh->waypoints.count == 8);
    panel_flush();
    panel_update(false);
    CHECK(waypoints_ui_page() == 0); /* the last page went away */
    /* go to */
    HudEvent ev = { .type = HUD_EV_TEXT, .key = "wp.row", .text = "4" };
    waypoints_ui_event(&ev);
    ev = (HudEvent){ .type = HUD_EV_TEXT, .key = "wp.col", .text = "x" };
    waypoints_ui_event(&ev);
    stub_centered = 0;
    panel_update(false);
    t_click(WAYPOINTS_PANEL, "wp.go");
    CHECK(stub_centered == 0);
    ev.text = " 9 ";
    waypoints_ui_event(&ev);
    panel_update(false);
    CHECK(t_click(WAYPOINTS_PANEL, "wp.go") && stub_centered == 1 && stub_center_tile.row == 4 && stub_center_tile.col == 9);
    /* players: no Delete */
    panel_close_all();
    panel_flush();
    stub_client = true;
    waypoints_ui_open();
    panel_update(false);
    CHECK(panel_part_rect(WAYPOINTS_PANEL, "wp.0.go", &r) && !panel_part_rect(WAYPOINTS_PANEL, "wp.0.del", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    /* the name dialog: Create, then Move */
    da_clear(&gh->waypoints);
    waypoints_ui_name_open((Hex){ 2, 5 });
    panel_update(false);
    CHECK(panel_find(WAYPOINT_NAME_PANEL) && panel_any_modal());
    ev = (HudEvent){ .type = HUD_EV_TEXT, .key = "wn.name", .text = "Camp" };
    waypoints_ui_name_event(&ev);
    panel_update(false);
    CHECK(t_click(WAYPOINT_NAME_PANEL, "wn.ok") && gh->waypoints.count == 1 && !panel_find(WAYPOINT_NAME_PANEL));
    panel_flush();
    waypoints_ui_name_open((Hex){ 6, 6 });
    waypoints_ui_name_event(&ev);
    panel_update(false);
    CHECK(waypoints_ui_name_moves());
    t_click(WAYPOINT_NAME_PANEL, "wn.ok");
    CHECK(gh->waypoints.count == 1 && gh->waypoints.items[0].tile.row == 6);
    panel_flush();
    reset_table();
}
```

Call it from `main` after `test_waypoint_commands();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: waypoints_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/waypoints_ui.h`**

```c
/* Waypoints without the console: the Waypoints panel (☰ → View; everyone; the GM also deletes) with Go to, and the
 * name dialog the tile menu's "Make a waypoint here…" opens (the GM). */
#ifndef TOH_WAYPOINTS_UI_H
#define TOH_WAYPOINTS_UI_H

#include "app.h" /* Hex */
#include "hud.h"

#define WAYPOINTS_PANEL "waypoints"
#define WAYPOINT_NAME_PANEL "waypoint.name"
#define WAYPOINTS_PAGE 8

void waypoints_ui_open(void);
int waypoints_ui_page(void);
void waypoints_ui_event(const HudEvent *ev); /* the list's events (public for the tests) */

void waypoints_ui_name_open(Hex tile);
bool waypoints_ui_name_moves(void); /* the typed name is an existing waypoint's: the button says Move */
void waypoints_ui_name_event(const HudEvent *ev);

#endif
```

- [ ] **Step 4: Write `src/waypoints_ui.c`**

```c
/* Waypoints without the console (see waypoints_ui.h). */
#include "waypoints_ui.h"

#include "app.h"
#include "commands.h"
#include "dialog.h"
#include "panel.h"
#include "session.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the list ---- */

static const char *const GO_KEYS[WAYPOINTS_PAGE] = { "wp.0.go", "wp.1.go", "wp.2.go", "wp.3.go",
                                                     "wp.4.go", "wp.5.go", "wp.6.go", "wp.7.go" };
static const char *const DEL_KEYS[WAYPOINTS_PAGE] = { "wp.0.del", "wp.1.del", "wp.2.del", "wp.3.del",
                                                      "wp.4.del", "wp.5.del", "wp.6.del", "wp.7.del" };

static HudElement elems[WAYPOINTS_PAGE + 4][4];
static HudRow rows[WAYPOINTS_PAGE + 4];
static int page, shown = -1; /* shown: the rows built for this many entries (+ 100 for the GM); -1 = none */
static char row_text[8], col_text[8], status[64];

static bool gm(void) { return !session_is_client(); }
static int pages(void) {
    int n = gh->waypoints.count;
    return n == 0 ? 1 : (n + WAYPOINTS_PAGE - 1) / WAYPOINTS_PAGE;
}
int waypoints_ui_page(void) { return page; }

/* The rows for n entries on this page: the buttons, the page row (more than one page), Go to, the status line. */
static int build(int n, bool with_pages) {
    int r = 0;
    if (n == 0) {
        elems[r][0] = (HudElement){ .type = HUD_LABEL, .key = "wp.none", .width = 420 };
        rows[r] = (HudRow){ elems[r], 1 };
        r++;
    }
    for (int i = 0; i < n; i++) {
        elems[r][0] = (HudElement){ .type = HUD_BUTTON, .key = GO_KEYS[i], .accent = HUD_ACCENT_BLUE, .width = gm() ? 320 : 420 };
        int k = 1;
        if (gm()) elems[r][k++] = (HudElement){ .type = HUD_BUTTON, .key = DEL_KEYS[i], .accent = HUD_ACCENT_RED,
                                                .label = "Delete", .width = 90 };
        rows[r] = (HudRow){ elems[r], k };
        r++;
    }
    if (with_pages) {
        elems[r][0] = (HudElement){ .type = HUD_BUTTON, .key = "wp.prev", .accent = HUD_ACCENT_GREY, .label = "<", .width = 50 };
        elems[r][1] = (HudElement){ .type = HUD_LABEL, .key = "wp.page", .width = 140 };
        elems[r][2] = (HudElement){ .type = HUD_BUTTON, .key = "wp.next", .accent = HUD_ACCENT_GREY, .label = ">", .width = 50 };
        rows[r] = (HudRow){ elems[r], 3 };
        r++;
    }
    elems[r][0] = (HudElement){ .type = HUD_LABEL, .key = "wp.l.go", .label = "Go to row", .width = 110 };
    elems[r][1] = (HudElement){ .type = HUD_TEXTFIELD, .key = "wp.row", .accent = HUD_ACCENT_GOLD, .label = "row", .width = 70, .max_len = 6 };
    elems[r][2] = (HudElement){ .type = HUD_TEXTFIELD, .key = "wp.col", .accent = HUD_ACCENT_GOLD, .label = "column", .width = 70, .max_len = 6 };
    elems[r][3] = (HudElement){ .type = HUD_BUTTON, .key = "wp.go", .accent = HUD_ACCENT_GREEN, .label = "Go", .width = 70 };
    rows[r] = (HudRow){ elems[r], 4 };
    r++;
    elems[r][0] = (HudElement){ .type = HUD_LABEL, .key = "wp.status", .width = 420 };
    rows[r] = (HudRow){ elems[r], 1 };
    r++;
    return r;
}

static int on_page(void) {
    int n = gh->waypoints.count - page * WAYPOINTS_PAGE;
    return n < 0 ? 0 : n > WAYPOINTS_PAGE ? WAYPOINTS_PAGE : n;
}

/* what the rows depend on, as one number: the entries on the page, the GM's Delete column, the page row */
static int layout_key(void) { return on_page() + (gm() ? 100 : 0) + (pages() > 1 ? 1000 : 0); }

static void publish(Panel *p) {
    if (page >= pages()) page = pages() - 1;
    int n = on_page();
    if (layout_key() != shown) { /* a waypoint came or went, or the GM role changed: other rows */
        shown = layout_key();
        panel_set_rows(p, rows, build(n, pages() > 1));
    }
    hud_set_label("wp.none", gm() ? "No waypoints yet: right click a tile, then Make a waypoint here" : "No waypoints yet");
    for (int i = 0; i < n; i++) {
        const Waypoint *w = &gh->waypoints.items[page * WAYPOINTS_PAGE + i];
        char t[HUD_TEXT_MAX];
        snprintf(t, sizeof(t), "%s [%d|%d]", w->name, w->tile.row, w->tile.col);
        hud_set_button(GO_KEYS[i], t, true, NULL);
        hud_set_button(DEL_KEYS[i], "Delete", true, NULL);
    }
    char t[32];
    snprintf(t, sizeof(t), "Page %d of %d", page + 1, pages());
    hud_set_label("wp.page", t);
    hud_set_button("wp.prev", "<", page > 0, "First page");
    hud_set_button("wp.next", ">", page + 1 < pages(), "Last page");
    hud_set_textfield("wp.row", row_text);
    hud_set_textfield("wp.col", col_text);
    hud_set_button("wp.go", "Go", true, NULL);
    hud_set_label("wp.status", status);
}

static bool whole(const char *s, int *out) {
    while (isspace((unsigned char)*s)) s++;
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s) return false;
    while (isspace((unsigned char)*end)) end++;
    if (*end || v < -100000 || v > 100000) return false;
    *out = (int)v;
    return true;
}

static char deleting[WAYPOINT_NAME_MAX];

static void delete_answer(bool ok, void *ctx) {
    if (ok) cmd_waypoint_delete(deleting);
}

void waypoints_ui_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_TEXT) {
        if (!strcmp(k, "wp.row")) snprintf(row_text, sizeof(row_text), "%s", ev->text);
        else if (!strcmp(k, "wp.col")) snprintf(col_text, sizeof(col_text), "%s", ev->text);
        status[0] = '\0';
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "wp.prev") && page > 0) page--;
    else if (!strcmp(k, "wp.next") && page + 1 < pages()) page++;
    else if (!strcmp(k, "wp.go")) {
        int r, c;
        if (whole(row_text, &r) && whole(col_text, &c)) gfx_center_on((Hex){ r, c });
        else snprintf(status, sizeof(status), "Row and column are whole numbers");
    } else
        for (int i = 0; i < on_page(); i++) {
            const Waypoint *w = &gh->waypoints.items[page * WAYPOINTS_PAGE + i];
            if (!strcmp(k, GO_KEYS[i])) gfx_center_on(w->tile);
            else if (!strcmp(k, DEL_KEYS[i]) && gm()) {
                char text[WAYPOINT_NAME_MAX + 32];
                snprintf(deleting, sizeof(deleting), "%s", w->name);
                snprintf(text, sizeof(text), "Delete the waypoint %s?", w->name);
                dialog_confirm("Delete a waypoint", text, "Delete", "Cancel", delete_answer, NULL);
            }
        }
}

static void on_event(Panel *p, const HudEvent *ev) { waypoints_ui_event(ev); }
static void on_close(Panel *p) { shown = -1; }

void waypoints_ui_open(void) {
    if (panel_find(WAYPOINTS_PANEL)) return;
    page = 0;
    status[0] = '\0';
    shown = layout_key();
    int nrows = build(on_page(), pages() > 1);
    PanelDef def = { .id = WAYPOINTS_PANEL, .rows = rows, .nrows = nrows, .place = HUD_PLACE_CENTER,
                     .title = "Waypoints", .closable = true, .defaultKey = "wp.go", .publish = publish,
                     .on_event = on_event, .on_close = on_close };
    panel_open(&def);
}

/* ---- the name dialog ---- */

static const HudElement N_FIELD[] = {
    { .type = HUD_LABEL, .key = "wn.l", .label = "Name", .width = 80 },
    { .type = HUD_TEXTFIELD, .key = "wn.name", .accent = HUD_ACCENT_GOLD, .label = "Camp", .width = 260,
      .max_len = WAYPOINT_NAME_MAX - 1 },
};
static const HudElement N_STATUS[] = { { .type = HUD_LABEL, .key = "wn.status", .width = 350 } };
static const HudElement N_BUTTONS[] = {
    { .type = HUD_LABEL, .key = "wn.gap", .width = 130 },
    { .type = HUD_BUTTON, .key = "wn.cancel", .accent = HUD_ACCENT_GREY, .label = "Cancel", .width = 100 },
    { .type = HUD_BUTTON, .key = "wn.ok", .accent = HUD_ACCENT_GREEN, .label = "Create", .width = 100 },
};
static const HudRow N_ROWS[] = { { N_FIELD, 2 }, { N_STATUS, 1 }, { N_BUTTONS, 3 } };

static Hex name_tile;
static char name_text[WAYPOINT_NAME_MAX];
static bool name_focus;

bool waypoints_ui_name_moves(void) { return cmd_find_waypoint(name_text) != NULL; }

static void name_publish(Panel *p) {
    const char *why = cmd_waypoint_name_problem(name_text);
    char t[96];
    if (!name_text[0]) snprintf(t, sizeof(t), "On [%d|%d]", name_tile.row, name_tile.col);
    else if (why) snprintf(t, sizeof(t), "%s", why);
    else if (waypoints_ui_name_moves()) snprintf(t, sizeof(t), "Moves %s to [%d|%d]", cmd_find_waypoint(name_text)->name, name_tile.row, name_tile.col);
    else snprintf(t, sizeof(t), "A new waypoint on [%d|%d]", name_tile.row, name_tile.col);
    hud_set_label("wn.status", t);
    hud_set_textfield("wn.name", name_text);
    hud_set_button("wn.cancel", "Cancel", true, NULL);
    hud_set_button("wn.ok", waypoints_ui_name_moves() ? "Move" : "Create", why == NULL, name_text[0] ? why : "Type a name");
    if (name_focus) {
        hud_focus("wn.name");
        name_focus = false;
    }
}

void waypoints_ui_name_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_TEXT && !strcmp(k, "wn.name")) {
        snprintf(name_text, sizeof(name_text), "%s", ev->text);
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "wn.cancel")) panel_close_id(WAYPOINT_NAME_PANEL);
    else if (!strcmp(k, "wn.ok") && !cmd_waypoint_name_problem(name_text) && cmd_waypoint_set(name_text, name_tile))
        panel_close_id(WAYPOINT_NAME_PANEL);
}

static void name_on_event(Panel *p, const HudEvent *ev) { waypoints_ui_name_event(ev); }

void waypoints_ui_name_open(Hex tile) {
    name_tile = tile;
    name_text[0] = '\0';
    name_focus = true;
    PanelDef def = { .id = WAYPOINT_NAME_PANEL, .rows = N_ROWS, .nrows = 3, .place = HUD_PLACE_CENTER,
                     .modal = true, .title = "Make a waypoint", .closable = true, .defaultKey = "wn.ok",
                     .cancelKey = "wn.cancel", .publish = name_publish, .on_event = name_on_event };
    panel_open(&def);
}
```

Notes for the executor:
- Each `HudElement` row of the list lives in `elems[r]`, static, as A1 requires. The panel gets new rows through
  `panel_set_rows` only when what is shown changes: the number on the page, the page row, the GM's Delete column
  (`layout_key`).
- Players get no Delete column, and the delete branch checks `gm()` too.
- The test clicks Delete on page 2 (a ninth waypoint). After it, `publish` moves `page` back to the last page.
- Game texts stay ASCII apart from "·" and "…": the font has no arrows.

Add `src/waypoints_ui.c` to `CORE_SRC`.

`src/menu_ui.c`: `#include "waypoints_ui.h"`, and in `VIEW[]` after Parties… (D4):
`{ "menu.view.waypoints", "Waypoints…", NULL, waypoints_ui_open, NULL },`.

- [ ] **Step 5: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 3: The tile menu entry

**Files:**
- Modify: `src/radial_config.c`, `src/radial_game.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`, after `test_delete_entries` (D5; it uses `menu_entry`):

```c
static void test_waypoint_entry(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    const RadialEntry *e = menu_entry("tile", "waypoint.create");
    CHECK(e && !strcmp(e->visible_if, "gm"));
    CHECK(radial_game_open(hex_center((Hex){ 5, 5 })) && !strcmp(radial_menu_id(), "tile"));
    rad_settle();
    radial_emit_action(e);
    panel_flush();
    CHECK(panel_find(WAYPOINT_NAME_PANEL));
    panel_close_all();
    panel_flush();
    rad_settle();
    radial_game_shutdown();
    reset_table();
}
```

Call it from `main` after `test_delete_entries();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: FAIL at `CHECK(e && …)`.

- [ ] **Step 3: Implement**

`src/radial_config.c`, in `TILE[]` after `delete.wall` (D5):
`ACTION("waypoint.create", "Make a waypoint here…", HUD_ACCENT_BLUE, .visible_if = "gm"),`.

`src/radial_game.c`: `#include "waypoints_ui.h"`, and in `on_event`:

```c
        } else if (strcmp(ev->id, "waypoint.create") == 0) {
            waypoints_ui_name_open((Hex){ ev->target.row, ev->target.col });
```

The GM's tile menu has 9 entries now. In `test_radial_menu`, `ring.8 && !ring.9` (D5) becomes
`ring.9 && !ring.10`.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 4: e2e, guides, commit

**Files:**
- Modify: `tests/e2e_menu.sh`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_menu.sh`, before its final `echo`:

```bash
# View → Waypoints…, Go to row 20 column 20: the view moves (the grid shifts)
run --exec "@wait 2" --exec "@shot $out/wp-before.png" --exec "@click 16 16" --exec "@wait 2" \
    --exec "@clickpanel menu menu.view" --exec "@wait 2" --exec "@clickpanel menu.sub menu.view.waypoints" \
    --exec "@wait 2" --exec "@clickpanel waypoints wp.row" --exec "@type 20" --exec "@clickpanel waypoints wp.col" \
    --exec "@type 20" --exec "@clickpanel waypoints wp.go" --exec "@wait 5" \
    --exec "@clickpanel waypoints tab.close" --exec "@wait 2" --exec "@shot $out/wp-after.png"
[ "$(magick compare -metric AE "$out/wp-before.png" "$out/wp-after.png" null: 2>&1 | cut -d' ' -f1)" != 0 ] \
    || fail "Go to did not move the view"
```

`@clickpanel ID PART` clicks a field to give it the focus, then `@type` types into it. `tab.close` is the panel's
✕ (`panel_part_rect` uses `hud_part_rect`'s names).

Run: `make && ./tests/e2e_menu.sh && make e2e`
Expected: all OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 11, after the table:

```markdown
**Without typing:** ☰ → View → **Waypoints…** lists them (`Camp [3|7]`, 8 per page, `<` / `>`). Click one to
centre the view on it; **Delete** beside it asks "Delete the waypoint Camp?". **Go to** takes a row and a column
(Enter = Go). To make one, right click a tile without a character and choose **Make a waypoint here…**: type a name
and **Create**; an existing name says **Move** and moves that waypoint there. "waypoint" and "wp" can't be names.
```

and "Players can jump to waypoints but not create or delete them." → "Players can jump to waypoints (also with the
Waypoints panel and Go to) but not create or delete them."

- section 10, the tile menu paragraph: "**Make a waypoint here…** (only for you)".

`playercontrols.md`, the camera table near `tp <waypoint>`: add before it
`| ☰ → View → Waypoints… | The waypoints: click one to jump there; Go to jumps to a row and column |`.

`README.md`, Controls table: add `| ☰ → View → Waypoints… | jump to a waypoint or a tile; GM: delete; tile menu: make one |`.

- [ ] **Step 3: Commit**

```bash
git add src/waypoints_ui.h src/waypoints_ui.c src/menu_ui.c src/radial_config.c src/radial_game.c Makefile \
        tests/core_test.c tests/e2e_menu.sh gmcontrols.md playercontrols.md README.md
git commit -m "Waypoints panel with Go to; Make a waypoint here… in the tile menu"
```

Test mode: no new requirement (waypoints have no turn, cost or cooldown).
