# F1 Initiative Tracker Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A strip at the top of the map shows the initiative order: a portrait and a name per entry, the current
turn green and the next one gold. Everything `:i` does has a button there:
- **Start round** / **Next** / **Resolve** / **Next round** (the GM);
- **End my turn** (a player whose character is declaring);
- **Add all**, **Add selected**, **Remove selected**, **Markers** and **End initiative…** (the GM).

Clicking a name selects that character and centres the view on it. The GM starts an order from ☰ → **Table**
(**Initiative: add everyone** / **Initiative: add the selection**).

**Architecture:**
- `commands.c` (A2) takes over the work of `:i`, `:i add`, `:i remove`, `:i next`, `:i show` and `:i clear`, and
  `console.c`'s `cmd_init` calls it.
- A pure helper, `init_view()`, turns `gh->init`, `currentTurn` and the phase into what the strip shows:
  - the entries with their state;
  - the page;
  - the step button's label and whether the local user may press it.
- `src/init_ui.c` shows that in a non-modal A1 panel. Its `publish` places it below E4's top labels every frame.

**Tech Stack:** C11, A1 panels and dialogs, A2 `commands.h`, E4 `top_labels.h`, phases, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (F1). Needs A1, A2, B1, D5 (the Table
group) and E4 (the top labels' row count). Decided with the user (2026-11-28): a strip at the top under the TEST MODE / phase labels; current
green, next gold; the GM's buttons at its end.

---

## Behaviour

- **Where:** at the top of the map, right of the toolbox, below the top labels (GM MODE, TEST MODE, the phase).
  It moves down when a label appears.
- **With an initiative order:**
  - **The entries row:** up to 8 entries, in order. Each has the portrait above a button `1 Mao` (place and name):
    green for the current turn, gold for the next, grey for the rest.
  - Before the first **Start round** there is no current turn, and the first entry is the next one.
  - Clicking a button selects that character (or wall) and centres the view on it.
  - With more than 8 entries, `<` and `>` page through them, and the page follows the current turn when it
    changes.
- **The GM's buttons:**
  - **The step button:** **Start round** (no turn yet), **Next** (declaration), **Resolve** (resolution) or
    **Next round** (everyone resolved). It does `:i next`, and its hover text says what happens: "Ends Mao's
    declaring turn", "Resolves Mao's declarations" and so on.
  - **Add all** (`:i`) and **Add selected** (`:i add`; greyed out without a selection: "Select something first").
  - **Remove selected** (`:i remove`; greyed out when nothing selected is in the order).
  - **Markers** (`:i show`).
  - **End initiative…** asks "End initiative? The order and this round's declarations go." (**End** / **Cancel**)
    and then does `:i clear`.
- **A player's buttons:** **End my turn**. It is green while one of their characters is declaring and greyed out
  otherwise ("Not your turn", or "Only the GM steps the resolution" during the resolution).
- **Without an initiative order** there is no strip. The GM starts one with ☰ → **Table** → **Initiative: add
  everyone** (`:i`) or **Initiative: add the selection** (`:i add`; greyed out without a selection). Both work during
  initiative too.
- While a panel is modal (a dialog), the strip still shows but takes no clicks (A1).
- The console's `:i …` commands work as before, with the same results.

## File structure

| File | Change |
|---|---|
| `src/commands.h`, `src/commands.c` | `cmd_init_add_all/selected`, `cmd_init_remove_selected`, `cmd_init_next`, `cmd_init_show`, `cmd_init_clear` |
| `src/console.c` | `cmd_init` on top of them; `roll_initiative` / `collect_selected_entities` move |
| `src/init_view.h`, `src/init_view.c` | new: what the strip shows |
| `src/init_ui.h`, `src/init_ui.c` | new: the strip |
| `src/main.c` | `init_ui_update()` once per frame |
| `src/menu_ui.c` | ☰ → Table: Initiative: add everyone / add the selection |
| `Makefile` | `src/init_view.c src/init_ui.c` in `CORE_SRC`; `tests/e2e_init.sh` in `e2e` |
| `tests/core_stubs.c` | `gfx_center_on` (E3 has it) |
| `tests/core_test.c` | `test_init_commands`, `test_init_view`, `test_init_strip` |
| `tests/e2e_init.sh` | new |
| `tests/e2e_moves.sh`, `tests/e2e_attack.sh` | their initiative clicks move below the strip |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the strip |

### Task 1: The initiative commands

**Files:**
- Modify: `src/commands.h`, `src/commands.c`, `src/console.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`:

```c
/* ---- initiative without the console (F1) ---- */

static void test_init_commands(void) {
    reset_table();
    stub_client = false;
    Entity *a = add_character((Hex){ 0, 0 }, 3, "");
    Entity *b = add_character((Hex){ 0, 1 }, 3, "");
    add_wall((Hex){ 3, 3 });
    da_push(&gh->selectedEntities, a->id);
    cmd_init_add_selected();
    CHECK(gh->init.count == 1 && game_is_in_initiative(a));
    cmd_init_add_selected(); /* already in: nothing */
    CHECK(gh->init.count == 1);
    cmd_init_add_all(); /* every entity, walls too, as :i */
    CHECK(gh->init.count == 3 && game_is_in_initiative(b));
    CHECK(!gh->currentTurn);
    cmd_init_next(); /* starts the round */
    CHECK(gh->currentTurn == gh->init.items[0].entity);
    cmd_init_remove_selected();
    CHECK(gh->init.count == 2 && !game_is_in_initiative(a));
    cmd_init_clear();
    CHECK(gh->init.count == 0 && !gh->currentTurn);
    da_clear(&gh->selectedEntities);
    reset_table();
}
```

Call it from `main` after A2's command tests.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'cmd_init_add_selected'`.

- [ ] **Step 3: Implement**

`src/commands.h`:

```c
/* ---- initiative (:i …; ops refuse what players may not do) ---- */
void cmd_init_add_all(void);         /* :i: every entity not in the order yet, each with a fresh roll */
void cmd_init_add_selected(void);    /* :i add */
void cmd_init_remove_selected(void); /* :i remove */
void cmd_init_next(void);            /* :i next: names the current turn, so a crossing "next" can't skip one */
void cmd_init_show(void);            /* :i show: the turn markers */
void cmd_init_clear(void);           /* :i clear */
int cmd_init_selected_in(void);      /* how many selected entities are in the order (Remove selected) */
```

`src/commands.c` (add `#include "util.h"` for `rand_unit`). Move `collect_selected_entities` and `roll_initiative`
here from `console.c`, unchanged. `op_has_id` stays in `console.c` (`cmd_character` uses it), so copy it here as a
`static` helper too:

```c
static bool op_has_id(const Op *op, uint32_t id) {
    for (int i = 0; i < op->ids.count; i++)
        if (op->ids.items[i] == id) return true;
    return false;
}

static void collect_selected_entities(EntityList *out) {
    for (int i = 0; i < gh->selectedEntities.count; i++) {
        Entity *e = entity_by_id(gh->selectedEntities.items[i]);
        if (!e) continue;
        bool dup = false;
        for (int k = 0; k < out->count; k++) if (out->items[k] == e) dup = true;
        if (!dup) da_push(out, e);
    }
}

/* Adds the entities that are not in the initiative yet, each with a fresh roll. */
static void roll_initiative(Entity **entities, int n) {
    Op op = { .type = OP_INIT_ADD };
    for (int i = 0; i < n; i++) {
        if (game_is_in_initiative(entities[i]) || op_has_id(&op, entities[i]->id)) continue;
        da_push(&op.ids, entities[i]->id);
        da_push(&op.values, rand_unit());
    }
    if (op.ids.count > 0) ops_submit(&op);
    op_free(&op);
}

void cmd_init_add_all(void) { roll_initiative(gh->entities.items, gh->entities.count); }

void cmd_init_add_selected(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    roll_initiative(sel.items, sel.count);
    da_free(&sel);
}

int cmd_init_selected_in(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    int n = 0;
    for (int i = 0; i < sel.count; i++) n += game_is_in_initiative(sel.items[i]);
    da_free(&sel);
    return n;
}

void cmd_init_remove_selected(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    Op op = { .type = OP_INIT_REMOVE };
    for (int i = 0; i < sel.count; i++)
        if (game_is_in_initiative(sel.items[i])) da_push(&op.ids, sel.items[i]->id);
    if (op.ids.count > 0) ops_submit(&op);
    op_free(&op);
    da_free(&sel);
}

void cmd_init_next(void) {
    Op op = { .type = OP_INIT_NEXT, .id = gh->currentTurn ? gh->currentTurn->id : 0 };
    ops_submit(&op);
    op_free(&op); /* the host's resolution results (phases.h) */
}

void cmd_init_show(void) {
    Op op = { .type = OP_INIT_SHOW };
    ops_submit(&op);
}

void cmd_init_clear(void) {
    Op op = { .type = OP_INIT_CLEAR };
    ops_submit(&op);
}
```

`src/console.c`: `cmd_init` becomes:

```c
static void cmd_init(Args *a) {
    if (a->argc < 2) {
        cmd_init_add_all();
        return;
    }
    char sub[32];
    snprintf(sub, sizeof(sub), "%s", a->argv[1]);
    lower(sub);
    if (!strcmp(sub, "add") || !strcmp(sub, "a")) cmd_init_add_selected();
    else if (!strcmp(sub, "remove") || !strcmp(sub, "r")) cmd_init_remove_selected();
    else if (!strcmp(sub, "clear") || !strcmp(sub, "c")) cmd_init_clear();
    else if (!strcmp(sub, "show") || !strcmp(sub, "s")) cmd_init_show();
    else if (!strcmp(sub, "next") || !strcmp(sub, "n")) cmd_init_next();
}
```

Delete `roll_initiative` and `collect_selected_entities` from `console.c`: `cmd_init` was their only user. Keep
`op_has_id` there, since `cmd_character` uses it too. `EntityList` is declared in `app.h`.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS, the existing initiative tests too.

- [ ] **Step 5: Commit**

```bash
git add src/commands.h src/commands.c src/console.c tests/core_test.c
git commit -m "Initiative commands in the command layer; :i calls them"
```

### Task 2: What the strip shows

**Files:**
- Create: `src/init_view.h`, `src/init_view.c`
- Modify: `Makefile`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "init_view.h"` and:

```c
static void test_init_view(void) {
    reset_table();
    stub_client = false;
    Entity *e[10];
    for (int i = 0; i < 10; i++) e[i] = add_character((Hex){ 0, i }, 3, i == 2 ? "alice" : "");
    InitView v;
    init_view(&v, 0);
    CHECK(v.total == 0 && v.count == 0);
    cmd_init_add_all();
    init_view(&v, 0);
    CHECK(v.total == 10 && v.count == INIT_VIEW_PAGE && v.pages == 2);
    CHECK(v.entries[0].state == INIT_NEXT && v.entries[1].state == INIT_LATER); /* no turn yet: the first is next */
    CHECK(!strcmp(v.step, "Start round") && v.may_step);
    cmd_init_next();
    init_view(&v, 0);
    CHECK(v.entries[0].state == INIT_CURRENT && v.entries[1].state == INIT_NEXT && !strcmp(v.step, "Next"));
    CHECK(v.entries[0].place == 1 && v.entries[0].id == gh->init.items[0].entity->id);
    /* the page follows the turn */
    while (gh->currentTurnIndex < 8) cmd_init_next();
    init_view(&v, -1);
    CHECK(v.page == 1 && v.count == 2 && v.entries[0].state == INIT_CURRENT);
    /* a player: End my turn only on their own declaring turn */
    stub_client = true;
    init_view(&v, 0);
    bool mine = gh->currentTurn == e[2];
    CHECK(v.may_end_turn == mine);
    CHECK(mine || !strcmp(v.end_turn_why, "Not your turn"));
    stub_client = false;
    reset_table();
}
```

Call it from `main` after `test_init_commands();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: init_view.h: No such file or directory`.

- [ ] **Step 3: Write `src/init_view.h`**

```c
/* What the initiative strip (init_ui.h) shows: one page of the order with each entry's state, the GM's step button
 * and a player's End my turn. No drawing. */
#ifndef TOH_INIT_VIEW_H
#define TOH_INIT_VIEW_H

#include "app.h"

#define INIT_VIEW_PAGE 8

typedef enum { INIT_LATER, INIT_NEXT, INIT_CURRENT } InitState;

typedef struct {
    uint32_t id;
    int place; /* 1-based place in the order */
    char name[CHAR_NAME_MAX + 16];
    Texture *image; /* borrowed */
    InitState state;
} InitEntryView;

typedef struct {
    int total, pages, page, count; /* count: entries on this page */
    InitEntryView entries[INIT_VIEW_PAGE];
    char step[24], step_tip[96]; /* the GM's step button and its hover text */
    bool may_step;
    bool may_end_turn; /* a player: End my turn */
    char end_turn_why[64];
} InitView;

/* page: that page (clamped); -1: the page with the current turn (the next one before the round starts). */
void init_view(InitView *v, int page);

#endif
```

- [ ] **Step 4: Write `src/init_view.c`**

```c
/* What the initiative strip shows (see init_view.h). */
#include "init_view.h"

#include "phases.h"
#include "session.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static bool mine(const Entity *e) {
    return e && e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0;
}

void init_view(InitView *v, int page) {
    memset(v, 0, sizeof(*v));
    int n = gh->init.count;
    v->total = n;
    v->pages = n == 0 ? 1 : (n + INIT_VIEW_PAGE - 1) / INIT_VIEW_PAGE;
    int cur = gh->currentTurn ? gh->currentTurnIndex : -1;
    int next = n == 0 ? -1 : (cur + 1) % n;
    if (page < 0) page = (cur >= 0 ? cur : 0) / INIT_VIEW_PAGE;
    v->page = page >= v->pages ? v->pages - 1 : page;
    for (int i = v->page * INIT_VIEW_PAGE; i < n && v->count < INIT_VIEW_PAGE; i++) {
        InitEntryView *o = &v->entries[v->count++];
        Entity *e = gh->init.items[i].entity;
        o->id = e->id;
        o->place = i + 1;
        o->image = e->image;
        entity_display_name(e, o->name, sizeof(o->name));
        o->state = i == cur ? INIT_CURRENT : i == next ? INIT_NEXT : INIT_LATER;
    }
    char name[CHAR_NAME_MAX + 16] = "";
    if (gh->currentTurn) entity_display_name(gh->currentTurn, name, sizeof(name));
    if (!gh->currentTurn) {
        snprintf(v->step, sizeof(v->step), "Start round");
        snprintf(v->step_tip, sizeof(v->step_tip), "Starts the declaration at the top of the order");
    } else if (gh->phase == PHASE_DECLARE) {
        snprintf(v->step, sizeof(v->step), "Next");
        snprintf(v->step_tip, sizeof(v->step_tip), "Ends %s's declaring turn", name);
    } else if (!gh->resolveDone) {
        snprintf(v->step, sizeof(v->step), "Resolve");
        snprintf(v->step_tip, sizeof(v->step_tip), "Resolves %s's declarations", name);
    } else {
        snprintf(v->step, sizeof(v->step), "Next round");
        snprintf(v->step_tip, sizeof(v->step_tip), "Starts the next round's declaration");
    }
    v->may_step = n > 0 && !session_is_client();
    bool declaring = gh->currentTurn && gh->phase == PHASE_DECLARE;
    v->may_end_turn = declaring && mine(gh->currentTurn);
    snprintf(v->end_turn_why, sizeof(v->end_turn_why), "%s",
             v->may_end_turn                         ? ""
             : gh->currentTurn && gh->phase == PHASE_RESOLVE ? "Only the GM steps the resolution"
                                                       : "Not your turn");
}
```

`PHASE_DECLARE`, `PHASE_RESOLVE` and `gh->resolveDone` are `phases.h`'s and `app.h`'s. `gh->currentTurn` is NULL
until the first `:i next` (the order exists, no turn has started).

Add `src/init_view.c` to `CORE_SRC`.

- [ ] **Step 5: Run the tests**

Run: `make test`
Expected: PASS.

### Task 3: The strip

**Files:**
- Create: `src/init_ui.h`, `src/init_ui.c`
- Modify: `src/main.c`, `Makefile`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "init_ui.h"` and:

```c
static void test_init_strip(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    add_character((Hex){ 2, 2 }, 3, "");
    add_character((Hex){ 2, 3 }, 3, "");
    /* no order: no strip; ☰ → Table starts one */
    init_ui_update();
    panel_flush();
    CHECK(!panel_find(INIT_PANEL));
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.initall") && gh->init.count == 2);
    panel_close_all();
    panel_flush();
    init_ui_update();
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(INIT_PANEL, "it.0", &r) && panel_part_rect(INIT_PANEL, "it.1", &r) &&
          !panel_part_rect(INIT_PANEL, "it.2", &r));
    CHECK(t_click(INIT_PANEL, "it.step") && gh->currentTurn);
    /* a name: select and centre */
    stub_centered = 0;
    uint32_t first = gh->init.items[0].entity->id;
    CHECK(t_click(INIT_PANEL, "it.0") && stub_centered == 1 && gh->selectedEntities.count == 1 &&
          gh->selectedEntities.items[0] == first);
    /* End initiative asks */
    CHECK(t_click(INIT_PANEL, "it.clear"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && gh->init.count == 0);
    panel_flush();
    init_ui_update(); /* the order is gone: so is the strip */
    panel_flush();
    CHECK(!panel_find(INIT_PANEL));
    panel_close_all();
    panel_flush();
    reset_table();
}
```

Call it from `main` after `test_init_view();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: init_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/init_ui.h`**

```c
/* The initiative strip: a non-modal panel at the top of the map, below the top labels (top_labels.h), open while
 * there is an initiative order. It shows the order (init_view.h) and the :i buttons. */
#ifndef TOH_INIT_UI_H
#define TOH_INIT_UI_H

#define INIT_PANEL "init"

/* Once per frame: opens, rebuilds or closes the strip for the current order and role. */
void init_ui_update(void);

#endif
```

- [ ] **Step 4: Write `src/init_ui.c`**

```c
/* The initiative strip (see init_ui.h). */
#include "init_ui.h"

#include "app.h"
#include "commands.h"
#include "dialog.h"
#include "init_view.h"
#include "panel.h"
#include "session.h"
#include "top_labels.h"

#include <stdio.h>
#include <string.h>

static const char *const PIC_KEYS[INIT_VIEW_PAGE] = { "it.0.pic", "it.1.pic", "it.2.pic", "it.3.pic",
                                                      "it.4.pic", "it.5.pic", "it.6.pic", "it.7.pic" };
static const char *const NAME_KEYS[INIT_VIEW_PAGE] = { "it.0", "it.1", "it.2", "it.3", "it.4", "it.5", "it.6", "it.7" };
#define ENTRY_W 96 /* a name button */
#define PIC_W 40   /* a portrait; the row lays the portraits out at the name buttons' spacing */

static HudElement pics[INIT_VIEW_PAGE], names[INIT_VIEW_PAGE], buttons[HUD_MAX_ROW_ELEMENTS];
static HudRow rows[3];
static int built = -1; /* the layout the rows were built for (layout_key); -1 = none */
static int page = -1;  /* -1: follow the current turn */
static uint32_t last_turn;
static InitView V;

static bool gm(void) { return !session_is_client(); }

/* what the rows depend on: the entries on the page, the GM's buttons, the paging */
static int layout_key(void) { return V.count + (gm() ? 100 : 0) + (V.pages > 1 ? 1000 : 0); }

static HudElement button(const char *key, const char *label, HudAccent accent, float w) {
    return (HudElement){ .type = HUD_BUTTON, .key = key, .accent = accent, .label = label, .width = w };
}

static int build(void) {
    int r = 0, nb = 0;
    for (int i = 0; i < V.count; i++) { /* the strip is only open with an order: count >= 1 */
        pics[i] = (HudElement){ .type = HUD_IMAGE, .key = PIC_KEYS[i], .width = PIC_W };
        names[i] = button(NAME_KEYS[i], "", HUD_ACCENT_GREY, ENTRY_W);
    }
    rows[r++] = (HudRow){ pics, V.count };
    rows[r++] = (HudRow){ names, V.count };
    if (V.pages > 1) {
        buttons[nb++] = button("it.prev", "<", HUD_ACCENT_GREY, 40);
        buttons[nb++] = button("it.next", ">", HUD_ACCENT_GREY, 40);
    }
    if (gm()) {
        buttons[nb++] = button("it.step", "Next", HUD_ACCENT_GREEN, 110);
        buttons[nb++] = button("it.addall", "Add all", HUD_ACCENT_BLUE, 90);
        buttons[nb++] = button("it.addsel", "Add selected", HUD_ACCENT_BLUE, 120);
        buttons[nb++] = button("it.remove", "Remove selected", HUD_ACCENT_GREY, 140);
        buttons[nb++] = button("it.markers", "Markers", HUD_ACCENT_GREY, 90);
        buttons[nb++] = button("it.clear", "End initiative…", HUD_ACCENT_RED, 130);
    } else {
        buttons[nb++] = button("it.endturn", "End my turn", HUD_ACCENT_GREEN, 130);
    }
    rows[r++] = (HudRow){ buttons, nb };
    return r;
}

static void publish(Panel *p) {
    if (layout_key() != built) {
        built = layout_key();
        panel_set_rows(p, rows, build());
    }
    /* below the top labels, right of the toolbox */
    TopLabel l[TOP_LABELS_MAX];
    hud_set_placement(HUD_PLACE_AT, (float)gh->toolbox.size + 8, 8 + (float)top_labels(l) * TOP_LABEL_ROW_H);
    static const HudAccent ACC[] = { [INIT_LATER] = HUD_ACCENT_GREY, [INIT_NEXT] = HUD_ACCENT_GOLD,
                                     [INIT_CURRENT] = HUD_ACCENT_GREEN };
    for (int i = 0; i < V.count; i++) {
        char t[HUD_TEXT_MAX];
        snprintf(t, sizeof(t), "%d %s", V.entries[i].place, V.entries[i].name);
        hud_set_image(PIC_KEYS[i], V.entries[i].image);
        hud_set_button(NAME_KEYS[i], t, true, NULL);
        hud_set_button_accent(NAME_KEYS[i], ACC[V.entries[i].state]);
    }
    hud_set_button("it.prev", "<", V.page > 0, "First page");
    hud_set_button("it.next", ">", V.page + 1 < V.pages, "Last page");
    hud_set_button("it.step", V.step, V.may_step, NULL);
    hud_set_tip("it.step", V.step_tip);
    hud_set_button("it.addall", "Add all", true, NULL);
    hud_set_button("it.addsel", "Add selected", gh->selectedEntities.count > 0, "Select something first");
    hud_set_button("it.remove", "Remove selected", cmd_init_selected_in() > 0, "Nothing selected is in the order");
    hud_set_button("it.markers", "Markers", true, NULL);
    hud_set_button("it.clear", "End initiative…", true, NULL);
    hud_set_button("it.endturn", "End my turn", V.may_end_turn, V.end_turn_why);
}

static void clear_answer(bool ok, void *ctx) {
    if (ok) cmd_init_clear();
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    const char *k = ev->key;
    if (!strcmp(k, "it.prev") && V.page > 0) page = V.page - 1;
    else if (!strcmp(k, "it.next") && V.page + 1 < V.pages) page = V.page + 1;
    else if (!strcmp(k, "it.step") || !strcmp(k, "it.endturn")) cmd_init_next();
    else if (!strcmp(k, "it.addall")) cmd_init_add_all();
    else if (!strcmp(k, "it.addsel")) cmd_init_add_selected();
    else if (!strcmp(k, "it.remove")) cmd_init_remove_selected();
    else if (!strcmp(k, "it.markers")) cmd_init_show();
    else if (!strcmp(k, "it.clear"))
        dialog_confirm("End initiative", "End initiative? The order and this round's declarations go.", "End",
                       "Cancel", clear_answer, NULL);
    else
        for (int i = 0; i < V.count; i++)
            if (!strcmp(k, NAME_KEYS[i])) {
                Entity *e = entity_by_id(V.entries[i].id);
                if (!e) return;
                da_clear(&gh->selectedEntities);
                da_push(&gh->selectedEntities, e->id);
                gfx_center_on(e->tile);
            }
}

static void on_close(Panel *p) { built = -1; }

void init_ui_update(void) {
    uint32_t turn = gh->currentTurn ? gh->currentTurn->id : 0;
    if (turn != last_turn) { /* the turn moved on: follow it */
        last_turn = turn;
        page = -1;
    }
    init_view(&V, page);
    bool shown = V.total > 0;
    bool open = panel_find(INIT_PANEL) != NULL;
    if (!shown) {
        if (open) panel_close_id(INIT_PANEL);
        return;
    }
    if (open) return;
    built = layout_key();
    PanelDef def = { .id = INIT_PANEL, .rows = rows, .nrows = build(), .place = HUD_PLACE_AT,
                     .x = (float)gh->toolbox.size + 8, .y = 4, .publish = publish, .on_event = on_event,
                     .on_close = on_close };
    panel_open(&def);
}
```

This uses three things the HUD may not have yet. Add them in this task:

- **`hud_set_button_accent(key, accent)`**: the name buttons' colour changes with the turn. In `src/hud.h`, the
  button value (`HudButton`, next to `label`/`enabled`/`why`) gets `int accent; /* -1: the element's */`, and
  `hud_set_button` sets it to -1. The new setter:

  ```c
  void hud_set_button_accent(const char *key, HudAccent accent); /* after hud_set_button; until the next one */
  ```

  It sets the stored value's `accent`.

- **`hud_set_tip(key, text)`**: the step button's hover text. `HudButton` is
  `{ char label[…]; bool enabled; char why[…]; }`: add `char tip[HUD_TEXT_MAX];` (and `int accent;`, above).
  `hud_set_button` clears `tip`. `button_tip` in `hud_widgets.c` returns `why` for a disabled button today; make it
  `return v && !v->button.enabled && v->button.why[0] ? v->button.why : v && v->button.tip[0] ? v->button.tip : NULL;`.
  `button_draw`'s line colour `T->accent[e->accent]` becomes
  `T->accent[v && v->button.accent >= 0 ? v->button.accent : e->accent]`.

- **`TOP_LABEL_ROW_H`**: `src/top_labels.h` gets `#define TOP_LABEL_ROW_H 36 /* one label row and its gap */`.
  `draw_top_label` in `graphics.c` puts row `row` at `y = 8 + row * (h + 6)`, where `h` is the text height plus 8
  (about 27 px for the 16 px bold font). Make it `y = 8 + row * TOP_LABEL_ROW_H` so the strip and the labels agree.
  The strip then goes at `8 + labels * TOP_LABEL_ROW_H`.

`hud_set_placement` is A1's: `publish` runs with the panel's surface selected, so the call moves the strip. An image
element is as tall as it is wide, so the portraits row is 40 px high. Each portrait sits at the left of its column
because the name buttons below are wider: the columns of the two rows don't line up exactly. That is fine for a
strip of faces and names.

**☰ → Table** (`src/menu_ui.c`, the Table section from D5):

```c
static void run_init_all(void) { cmd_init_add_all(); }
static void run_init_selected(void) { cmd_init_add_selected(); }
static const char *init_sel_why_not(void) { return gh->selectedEntities.count ? NULL : "Select something first"; }
```

and two items at the end of `TABLE_ITEMS`:

```c
    { "menu.table.initall", "Initiative: add everyone", NULL, run_init_all, NULL },
    { "menu.table.initsel", "Initiative: add the selection", NULL, run_init_selected, init_sel_why_not },
```

(9 items with E2's and E4's, within `HUD_MAX_ROWS`).

Add `src/init_ui.c` to `CORE_SRC`. `src/main.c`, next to `wall_ui_update` (E1): `init_ui_update();`.

- [ ] **Step 5: Run the tests**

Run: `make && make test`
Expected: PASS. Then check `./toh` by eye: `:c` a few characters, Add all, and step through a round with Next.

- [ ] **Step 6: Commit**

```bash
git add src/hud.h src/hud.c src/hud_widgets.c src/top_labels.h src/graphics.c src/init_view.h src/init_view.c \
        src/init_ui.h src/init_ui.c src/main.c src/menu_ui.c Makefile tests/core_test.c
git commit -m "Initiative strip: the order with current and next, :i's buttons, End my turn for players"
```

### Task 4: e2e, guides, commit

**Files:**
- Create: `tests/e2e_init.sh`
- Modify: `Makefile`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_init.sh` (`chmod +x`):

```bash
#!/usr/bin/env bash
# End-to-end check of the initiative strip: ☰ → Table → Initiative: add everyone opens it, Start round starts it
# (the phase label says DECLARATION), Next moves the turn on, End initiative… ends it.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_init.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
pic=resources/images/toolIcons/area.png

timeout 60 ./toh --size 1000x700 --auto-file "$pic" \
    --exec "@click 400 300" --exec ":c name Mao" --exec "@wait 5" --exec "@click 520 300" --exec ":c name Kiri" \
    --exec "@wait 5" --exec "@click 16 16" --exec "@wait 2" --exec "@clickpanel menu menu.table" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.table.initall" --exec "@wait 2" \
    --exec "@panelrect init it.1 $out/entry.txt" --exec "@clickpanel init it.step" --exec "@wait 2" \
    --exec "@clickpanel init it.step" --exec "@wait 2" --exec "@logfile $out/log.txt" \
    --exec "@clickpanel init it.clear" --exec "@wait 2" --exec "@clickpanel dialog dialog.ok" --exec "@wait 2" \
    --exec "@panelrect init it.0 $out/after.txt" --exec "@quit" > "$out/toh.log" 2>&1 \
    || fail "toh exited with status $? (see $out/toh.log)"

[ -s "$out/entry.txt" ] || fail "Initiative: add everyone did not list two entries"
[ ! -s "$out/after.txt" ] || fail "End initiative… left the order"

echo "e2e initiative: OK"
```

The script checks the order through the strip's parts. The step clicks run the real `OP_INIT_NEXT`, and the core
tests check what they do.

Add `./tests/e2e_init.sh` to the `e2e` target.

**The other initiative scripts.** During initiative the strip covers the top of the map, about 170 px. Two scripts
click there while an order runs:
- `tests/e2e_moves.sh`: `@click 500 60` clears the selection, and 300 80 / 150 are tiles;
- `tests/e2e_attack.sh`: the same points.

Move everything in both scripts two tile rows down. With flat hexes of 40 px, a row is `2 × 40 × √3 / 2` = 69.28
px, so two rows are 138.56 px. Add **139** to every y coordinate in them: the `@click`, `@rclick`, `@move`, `@rdown`,
`@rdrag` and `@rup` actions, and the pixel checks (`occupied`, `differ`, `red` and the like with literal y values).
Grow each `--size` by 140 in height (600x500 becomes 600x640). Each point then lands on the tile two rows below its
old one, at the same place inside it, and every distance between tiles stays the same. `tests/e2e_save.sh` adds an
order with `:i` too, but it clicks at y 200 and below, under the strip; leave it as it is.

Run: `make && ./tests/e2e_init.sh && ./tests/e2e_moves.sh && ./tests/e2e_attack.sh && make e2e`
Expected: `e2e initiative: OK`, all others OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 8, after the command table:

```markdown
**The initiative strip** at the top of the map (right of the toolbox, below the top labels) shows the order: a
portrait and `1 Mao` per entry, the current turn green, the next gold (before **Start round**, the first entry),
8 at a time with `<` / `>` (the page follows the current turn). Click a name to select that character and centre
the view on it. Your buttons:

| Button | Same as |
|---|---|
| **Start round** / **Next** / **Resolve** / **Next round** (hover: what it does) | `:i next` |
| **Add all** | `:i` |
| **Add selected** (greyed out without a selection) | `:i add` |
| **Remove selected** (greyed out when none of the selection is in the order) | `:i remove` |
| **Markers** | `:i show` |
| **End initiative…** (asks first) | `:i clear` |

Without an order there is no strip: start one with ☰ → **Table** → **Initiative: add everyone** (`:i`) or
**Initiative: add the selection** (`:i add`).
```

`playercontrols.md`, the initiative / your turn section (`grep -n ":i next" playercontrols.md`): put first:

```markdown
The **initiative strip** at the top shows the order: the current turn is green, the next gold. When your character
is declaring, press **End my turn** there (or type `:i next`). It is greyed out on other turns ("Not your turn")
and during the resolution, which the GM steps.
```

`README.md`, Controls table: add
`| The strip at the top | initiative order (current green, next gold); GM: Start / Next, Add, Remove, Markers, End; players: End my turn |`.

- [ ] **Step 3: Commit**

```bash
git add tests/e2e_init.sh tests/e2e_moves.sh tests/e2e_attack.sh Makefile gmcontrols.md playercontrols.md README.md
git commit -m "Initiative strip: e2e and guides"
```

Test mode: no new requirement. **End my turn** is `:i next`, which test mode doesn't change: a player still ends
only their own declaring turn.
