# G2 Keyboard Reachability Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Everything the radial menu, the bottom bar and the panels offer can be reached without a mouse:
- **Right Shift + Enter** opens the menu of the tile under the keyboard cursor.
- **Arrow keys** and **Tab** pick ring entries, and **Enter** chooses one.
- **Tab** / **Shift + Tab** and the arrows move a focus ring over a bar's or a panel's buttons, fields, steppers and
  choices. **Enter** presses the focused button.

**Architecture:**
- **`hud.c` gets a keyboard focus**, `ui.keyFocus`, next to the text field's `ui.focus`.
  - `hud_nav(HUD_NAV_NEXT / PREV / LEFT / RIGHT / PRESS)` moves the focus in row order over buttons, text fields,
    steppers and choices, or presses the focused element. Left and Right step a focused stepper or choice.
  - The focused element gets a focus ring, and its tooltip shows (so a greyed-out button says why).
  - A mouse press clears the focus.
- **A1's `panel_key`** gains `PANEL_KEY_BACKTAB` and the four arrows, and passes them to the top panel's `hud_nav`.
  Tab now goes over every focusable element, not only text fields.
- **`radial.c` gets `radial_key(RADIAL_KEY_NEXT / PREV / ENTER)`.** It uses the same `hover` part the mouse sets,
  so the highlight and the tooltip need no new drawing.
- **`input.c`:**
  - sends Right Shift + Enter in the Drag tool to `radial_game_open` at the cursor;
  - sends arrows, Tab and Enter to the open radial menu first, then to the panels, then to the bar;
  - sends arrows to the map only when nothing has the keyboard focus.

**Tech Stack:** C11, SDL3 keys, HUD, A1 panels, radial menu, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (G2). Needs A1, and G1 (its test menu
`T_RADIAL`). Decided with the user (2026-11-28): keyboard-only play is a goal. Right Shift + Enter opens the tile
menu at the keyboard cursor, the arrows pick ring entries, and the arrows and Tab move between panel buttons.

---

## Behaviour

- **The radial menu:**
  - **Opening:** **Right Shift + Enter** (keyboard cursor mode, Drag tool) opens the menu of the cursor's tile, as
    a right click there would. With another tool, Right Shift + Enter stays that tool's right click.
  - **Picking:** **Right** / **Down** / **Tab** highlight the next entry clockwise, and **Left** / **Up** /
    **Shift + Tab** the previous one. The first press highlights the top entry (or the last one, going back). The
    highlighted entry shows its name and, when greyed out, why.
  - **Choosing:** **Enter** chooses the highlighted entry and opens a submenu as a click would. With nothing
    highlighted, Enter presses the centre: **Back** in a submenu, else the menu's centre action, else it closes the
    menu.
  - **Closing:** **Esc** closes the menu (as now). **Right Shift + Enter** while it is open closes it too, like a
    right click on it.
  - While the menu is open, the arrows don't move the tile cursor, and the mouse works as before.
- **The bar and the panels:**
  - **Tab** focuses the next control in the top panel, or in the bottom bar when no panel is open. **Shift + Tab**
    focuses the previous one. Both wrap around. Controls are buttons (greyed out ones too), text fields, steppers
    and choices.
  - A focused control has a ring in the theme's hover colour, and its tooltip shows.
  - **While something is focused:**
    - **Up** / **Down** move to the previous / next control;
    - **Left** / **Right** step a stepper (−1 / +1) or change a choice's option, or else move like Up / Down;
    - **Enter** presses a focused button (nothing happens on a greyed-out one);
    - **Esc** drops the focus first. The next Esc does what it did before (closes the panel, cancels a move, …).
  - **With nothing focused:** the arrows move the tile cursor and Enter is the cursor's click, as before. In a
    panel, Enter still presses its default button (A1).
  - **Text fields:** Tab leaves a focused text field for the next control. In a field, Left / Right move the caret
    and Enter is the field's own Enter (A1, the creation steps' name field).
  - A mouse click clears the keyboard focus.
- **The creation steps** in the bar now work from the keyboard. For example, Shift + Tab from nothing focuses
  **Next >**, and Enter presses it.

## File structure

| File | Change |
|---|---|
| `src/hud.h`, `src/hud.c` | `HudNav`, `hud_nav`, `hud_nav_key`, `hud_nav_clear`, `ui.keyFocus`; tooltip and ring for the focus |
| `src/hud_widgets.c`, `src/hud.h` | `hud_draw_focus` |
| `src/hud_game.h`, `src/hud_game.c` | `hud_game_nav`, `hud_game_nav_active`; Tab leaves the name field |
| `src/panel.h`, `src/panel.c` | `PANEL_KEY_BACKTAB/UP/DOWN/LEFT/RIGHT`, `panel_nav_active` |
| `src/radial.h`, `src/radial.c` | `RadialKey`, `radial_key` |
| `src/radial_game.h`, `src/radial_game.c` | `radial_game_key` |
| `src/input.c` | the key routing; Right Shift + Enter opens the menu |
| `Makefile` | `tests/e2e_keyboard.sh` in `e2e` |
| `tests/core_test.c` | `test_hud_nav`, `test_panel_nav`, `test_radial_keys` |
| `tests/e2e_keyboard.sh` | new |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | Keyboard-only play |

### Task 1: The HUD's keyboard focus

**Files:**
- Modify: `src/hud.h`, `src/hud.c`, `src/hud_widgets.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`:

```c
/* ---- keyboard reachability (G2) ---- */

static const HudElement T_NAV_FIELD[] = { { .type = HUD_TEXTFIELD, .key = "n.a", .width = 100 } };
static const HudElement T_NAV_BTNS[] = {
    { .type = HUD_BUTTON, .key = "n.b", .label = "B", .width = 60 },
    { .type = HUD_BUTTON, .key = "n.c", .label = "C", .width = 60 },
    { .type = HUD_STEPPER, .key = "n.d", .width = 112 },
};
static const HudRow T_NAV_ROWS[] = { { T_NAV_FIELD, 1 }, { T_NAV_BTNS, 3 } };
static HudEvent t_nav_ev[8];
static int t_nav_n;
static void t_nav_events(const HudEvent *ev) {
    if (t_nav_n < 8) t_nav_ev[t_nav_n++] = *ev;
}

static void test_hud_nav(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    HudSurface *s = hud_surface_new(T_NAV_ROWS, 2);
    HudSurface *prev = hud_select(s);
    hud_set_screen(&scr);
    hud_set_event_handler(t_nav_events);
    hud_begin_frame();
    hud_set_textfield("n.a", "");
    hud_set_button("n.b", "B", true, NULL);
    hud_set_button("n.c", "C", false, "Not now");
    hud_set_stepper("n.d", "D", 1, 0, 5);
    t_nav_n = 0;
    CHECK(!hud_nav_key() && !hud_nav(HUD_NAV_PRESS)); /* nothing focused */
    CHECK(hud_nav(HUD_NAV_NEXT) && hud_focused() && !strcmp(hud_nav_key(), "n.a")); /* the field: text focus */
    CHECK(hud_nav(HUD_NAV_NEXT) && !hud_focused() && !strcmp(hud_nav_key(), "n.b"));
    CHECK(hud_nav(HUD_NAV_PRESS) && t_nav_n == 1 && t_nav_ev[0].type == HUD_EV_BUTTON && !strcmp(t_nav_ev[0].key, "n.b"));
    CHECK(hud_nav(HUD_NAV_RIGHT) && !strcmp(hud_nav_key(), "n.c")); /* a button: Right moves on */
    CHECK(!strcmp(hud_tooltip(), "Not now"));                        /* its tooltip shows */
    CHECK(!hud_nav(HUD_NAV_PRESS) && t_nav_n == 1);                  /* greyed out: nothing */
    CHECK(hud_nav(HUD_NAV_NEXT) && !strcmp(hud_nav_key(), "n.d"));
    CHECK(hud_nav(HUD_NAV_LEFT) && t_nav_n == 2 && t_nav_ev[1].type == HUD_EV_STEP && t_nav_ev[1].value == -1);
    CHECK(!strcmp(hud_nav_key(), "n.d")); /* a stepper: Left steps, the focus stays */
    CHECK(hud_nav(HUD_NAV_NEXT) && !strcmp(hud_nav_key(), "n.a")); /* wraps */
    CHECK(hud_nav(HUD_NAV_PREV) && !strcmp(hud_nav_key(), "n.d") && !hud_focused());
    hud_nav_clear();
    CHECK(!hud_nav_key());
    CHECK(hud_nav(HUD_NAV_PREV) && !strcmp(hud_nav_key(), "n.d")); /* from nothing: the last */
    /* a mouse press clears it */
    HudRect r;
    CHECK(hud_part_rect("n.b", &r));
    hud_mouse_down(r.x + 2, r.y + 2);
    hud_mouse_up(r.x + 2, r.y + 2);
    CHECK(!hud_nav_key());
    hud_set_event_handler(NULL);
    hud_select(prev);
    hud_surface_free(s);
}
```

The surface calls (`hud_surface_new`, `hud_select`, `hud_begin_frame`) are A1's, as in its `test_hud_focus_next`.
Call the test from `main` after `test_hud_focus_next();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'hud_nav'`, `'HUD_NAV_NEXT' undeclared`.

- [ ] **Step 3: Implement**

`src/hud.h`:
- in `HudUiState`, after `int focus;`:
  `int keyFocus; /* the keyboard focus (hud_nav): a flat index, -1 = none; a focused text field also has focus */`;
- after `hud_focus_next`:

```c
/* The keyboard focus over buttons, text fields, steppers and choices, in row order (G2). True = used. */
typedef enum { HUD_NAV_NEXT, HUD_NAV_PREV, HUD_NAV_LEFT, HUD_NAV_RIGHT, HUD_NAV_PRESS } HudNav;
/* NEXT / PREV: the next / previous control, wrapping (from nothing: the first / last); a text field gets the text
 * focus. LEFT / RIGHT: a focused stepper steps, a choice changes its option, others move like PREV / NEXT; false
 * with nothing focused. PRESS: a focused enabled button sends HUD_EV_BUTTON; false otherwise. */
bool hud_nav(HudNav n);
const char *hud_nav_key(void); /* the focused control's key, NULL = none */
void hud_nav_clear(void);
```

- next to `hud_draw_tooltip`: `void hud_draw_focus(HudRect r, float scale); /* the keyboard focus ring */`.

`src/hud.c` (after A1, the surface's state is `S->ui`, `S->rows`, `S->edit`; use the names A1's
`hud_focus_next` uses):
- `UI_NONE` and the initial `ui` (`{ .hover = -1, …, .focus = -1, … }`, which A1 turns into each surface's
  starting state) get `.keyFocus = -1`. `ui_reset` copies `UI_NONE`, so `hud_use_config` (a new config, e.g. the
  next creation step) starts without a keyboard focus.
- in `hud_mouse_down`, at the top after `if (!active()) return false;`: `S->ui.keyFocus = -1;`;
- in `hud_blur`, leave `keyFocus` alone: `hud_nav` calls `hud_blur` when it moves off a text field.
- add after `hud_focus_next`:

```c
static bool navigable(const HudElement *e) {
    return e->type == HUD_BUTTON || e->type == HUD_TEXTFIELD || e->type == HUD_STEPPER || e->type == HUD_CHOICE;
}

/* the flat indexes of the navigable controls in row order; *at = the focused one's place or -1 */
static int nav_list(int *out, int *at) {
    int n = 0;
    *at = -1;
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++) {
            if (!navigable(&S->rows[i].elements[k])) continue;
            int idx = i * HUD_MAX_ROW_ELEMENTS + k;
            if (idx == S->ui.keyFocus) *at = n;
            out[n++] = idx;
        }
    return n;
}

static void nav_to(int idx) {
    S->ui.keyFocus = idx;
    if (element(idx)->type == HUD_TEXTFIELD) focus_index(idx);
    else hud_blur();
}

bool hud_nav(HudNav nav) {
    if (!active()) return false;
    ensure_layout();
    int list[HUD_MAX_ROWS * HUD_MAX_ROW_ELEMENTS], at;
    int n = nav_list(list, &at);
    if (n == 0) return false;
    const HudElement *e = at >= 0 ? element(S->ui.keyFocus) : NULL;
    HudValue *v = e ? element_value(e) : NULL;
    switch (nav) {
    case HUD_NAV_LEFT: case HUD_NAV_RIGHT: {
        if (!e) return false;
        int d = nav == HUD_NAV_RIGHT ? 1 : -1;
        if (e->type == HUD_STEPPER) {
            send(&(HudEvent){ .type = HUD_EV_STEP, .key = e->key, .value = d });
            return true;
        }
        if (e->type == HUD_CHOICE && v) {
            int to = v->choice.selected + d;
            if (to >= 0 && to < v->choice.count) send(&(HudEvent){ .type = HUD_EV_CHOICE, .key = e->key, .value = to });
            return true;
        }
        nav_to(list[(at + (d > 0 ? 1 : n - 1)) % n]);
        return true;
    }
    case HUD_NAV_NEXT:
        nav_to(list[at < 0 ? 0 : (at + 1) % n]);
        return true;
    case HUD_NAV_PREV:
        nav_to(list[at < 0 ? n - 1 : (at + n - 1) % n]);
        return true;
    case HUD_NAV_PRESS:
        if (!e || e->type != HUD_BUTTON || !v || !v->button.enabled) return false;
        send(&(HudEvent){ .type = HUD_EV_BUTTON, .key = e->key });
        return true;
    }
    return false;
}

const char *hud_nav_key(void) {
    if (!active() || S->ui.keyFocus < 0) return NULL;
    ensure_layout();
    int list[HUD_MAX_ROWS * HUD_MAX_ROW_ELEMENTS], at;
    nav_list(list, &at);
    return at >= 0 ? element(S->ui.keyFocus)->key : NULL; /* the rows may have changed under it */
}

void hud_nav_clear(void) {
    if (!active()) return;
    if (S->ui.keyFocus >= 0 && S->ui.focus == S->ui.keyFocus) hud_blur();
    S->ui.keyFocus = -1;
}
```

`element(idx)`, `element_value(e)`, `focus_index(idx)`, `send(ev)` and `row_count()` are `hud.c`'s own helpers
(`hud_tooltip` uses `element` and `element_value`, `hud_key` uses `send`, A1's `hud_focus_next` uses
`focus_index`). `v->choice.count` / `selected` are `HudValue`'s choice fields.

When a surface's rows change, `hud_use_config` calls `ui_reset`, which clears `keyFocus` with the rest.

- `hud_tooltip`: `if (ui.hover < 0) return NULL;` and the lines after it use `ui.hover`. Make them use the focus
  when nothing is hovered:

```c
    int at = S->ui.hover >= 0 ? S->ui.hover : S->ui.keyFocus;
    if (at < 0) return NULL;
    const HudElement *e = element(at);
    const HudComponent *c = component(e);
    return c->tooltip ? c->tooltip(e, element_value(e), &S->ui, at) : NULL;
```

  `button_tip` only reads `v` (not `ui`), so a disabled focused button shows its `why`.
- `hud_draw`: after the element loop, add

```c
    if (S->ui.keyFocus >= 0 && hud_nav_key()) hud_draw_focus(element_rect(S->ui.keyFocus), s);
```

  and in the tooltip's position, `HudRect over = ui.hover >= 0 ? element_rect(ui.hover) : layout.tab;` becomes
  `… S->ui.hover >= 0 ? element_rect(S->ui.hover) : S->ui.keyFocus >= 0 ? element_rect(S->ui.keyFocus) : S->layout.tab;`.

`src/hud_widgets.c`:

```c
void hud_draw_focus(HudRect r, float s) {
    float g = 3 * s;
    stroke_round_rect((HudRect){ r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g }, (T->slotRadius + 3) * s, 2 * s,
                      T->hover);
}
```

`T->slotRadius` (6) is the controls' corner radius; `T->radius` (10) is the panel's.

- [ ] **Step 4: Run the tests**

Run: `make build/core_test && make test`
Expected: PASS, A1's focus tests too. `hud_focus_next` (fields only) stays for its callers.

- [ ] **Step 5: Commit**

```bash
git add src/hud.h src/hud.c src/hud_widgets.c tests/core_test.c
git commit -m "HUD: a keyboard focus over buttons, fields, steppers and choices"
```

### Task 2: Panels and the bar

**Files:**
- Modify: `src/panel.h`, `src/panel.c`, `src/hud_game.h`, `src/hud_game.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c` (A1's `T_FORM` panel has two fields and an OK button `t.ok`):

```c
static void test_panel_nav(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    panel_open(&T_FORM);
    panel_update(false);
    CHECK(!panel_nav_active());
    CHECK(!panel_key(PANEL_KEY_DOWN)); /* nothing focused: the arrows go on to the map */
    CHECK(panel_key(PANEL_KEY_TAB) && panel_text_focused());     /* the first field */
    CHECK(panel_key(PANEL_KEY_BACKTAB) && panel_nav_active() && !panel_text_focused()); /* back: wraps to OK */
    t_last[0] = '\0';
    CHECK(panel_key(PANEL_KEY_ENTER) && !strcmp(t_last, "t.ok")); /* Enter presses the focused button */
    panel_close_all();
    panel_flush();
    /* Esc drops the focus before it closes */
    panel_open(&T_FORM);
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_BACKTAB) && panel_nav_active());
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_nav_active() && panel_find("t.form"));
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find("t.form"));
    panel_flush();
}
```

`t_last` is A1's record of the last button event. Call the test from `main` after `test_panel_input();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `'PANEL_KEY_BACKTAB' undeclared`, `implicit declaration of function 'panel_nav_active'`.

- [ ] **Step 3: Implement**

`src/panel.h`: `PanelKey` becomes

```c
typedef enum {
    PANEL_KEY_ENTER, PANEL_KEY_ESCAPE, PANEL_KEY_TAB, PANEL_KEY_BACKTAB,
    PANEL_KEY_UP, PANEL_KEY_DOWN, PANEL_KEY_LEFT, PANEL_KEY_RIGHT
} PanelKey;
```

and its comment: "Enter presses the focused button, else the default one (or is swallowed by a modal panel); Esc
drops the keyboard focus, else presses the cancel button or closes the panel; Tab / Shift + Tab move the keyboard
focus (hud_nav); the arrows move it too, but only while something is focused." Add:

```c
bool panel_nav_active(void); /* does the top panel have a keyboard focus? */
```

`src/panel.c`, `panel_key`: the switch becomes

```c
    switch (k) {
    case PANEL_KEY_TAB: case PANEL_KEY_BACKTAB: {
        Sel s = enter(p);
        used = hud_nav(k == PANEL_KEY_TAB ? HUD_NAV_NEXT : HUD_NAV_PREV) || p->def.modal;
        leave(s);
        break;
    }
    case PANEL_KEY_UP: case PANEL_KEY_DOWN: case PANEL_KEY_LEFT: case PANEL_KEY_RIGHT: {
        static const HudNav NAV[] = { [PANEL_KEY_UP] = HUD_NAV_PREV, [PANEL_KEY_DOWN] = HUD_NAV_NEXT,
                                      [PANEL_KEY_LEFT] = HUD_NAV_LEFT, [PANEL_KEY_RIGHT] = HUD_NAV_RIGHT };
        Sel s = enter(p);
        used = hud_nav_key() != NULL && hud_nav(NAV[k]);
        leave(s);
        break;
    }
    case PANEL_KEY_ENTER: {
        Sel s = enter(p);
        bool pressed = hud_nav(HUD_NAV_PRESS);
        bool on_control = hud_nav_key() != NULL;
        leave(s);
        if (pressed) break;
        if (on_control) { /* a greyed-out button, a stepper, …: Enter does nothing there */
            used = true;
            break;
        }
        if (p->def.defaultKey && button_enabled(p, p->def.defaultKey)) press(p, p->def.defaultKey);
        else used = p->def.modal || p->def.defaultKey != NULL;
        break;
    }
    case PANEL_KEY_ESCAPE: {
        Sel s = enter(p);
        bool had = hud_nav_key() != NULL;
        if (had) hud_nav_clear();
        leave(s);
        if (!had) cancel(p);
        break;
    }
    }
```

`hud_nav(HUD_NAV_PRESS)` sends `HUD_EV_BUTTON` while the panel's surface is selected, as a click does. A1's
`enter` / `leave` dispatch what the surface sent to the panel's `on_event`, as for `hud_focus_next`. A text field
with the focus is also the keyboard focus, so Enter there goes to the field first (A1's `panel_edit_key` path
sends `HUD_EDIT_ENTER` before `panel_key` sees it) and keeps working as before.

```c
bool panel_nav_active(void) {
    Panel *p = top();
    if (!p) return false;
    Sel s = enter(p);
    bool a = hud_nav_key() != NULL;
    leave(s);
    return a;
}
```

`src/hud_game.h`:

```c
bool hud_game_nav(HudNav n);     /* the bar's keyboard focus (hud_nav) */
bool hud_game_nav_active(void);
void hud_game_nav_clear(void);
```

`src/hud_game.c`:

```c
bool hud_game_nav(HudNav n) {
    hud_game_refresh_screen();
    return hud_nav(n);
}
bool hud_game_nav_active(void) { return hud_nav_key() != NULL; }
void hud_game_nav_clear(void) { hud_nav_clear(); }
```

and in `hud_game_text_key`, before `default:`:

```c
    case SDLK_TAB: /* leaves the field for the next control (G2) */
        return hud_nav(gh->isShiftDown || gh->isRShiftDown ? HUD_NAV_PREV : HUD_NAV_NEXT);
```

A1's `panel_edit_key` runs `hud_game_text_key` on the top panel's surface, so Tab leaves a panel's field the same
way.

- [ ] **Step 4: Run the tests**

Run: `make test`
Expected: PASS. A1's `test_panel_input` ("Tab focuses them") still passes: `T_FORM`'s first control is a field.

- [ ] **Step 5: Commit**

```bash
git add src/panel.h src/panel.c src/hud_game.h src/hud_game.c tests/core_test.c
git commit -m "Panels and the bar: Tab, Shift+Tab and the arrows move the keyboard focus; Enter presses it"
```

### Task 3: The radial menu by keyboard

**Files:**
- Modify: `src/radial.h`, `src/radial.c`, `src/radial_game.h`, `src/radial_game.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c` (G1's `T_RADIAL`: Action 1, Action 2, Menu A, Action 3 (needs something), Menu B, GM action;
the centre "Main action"):

```c
static void test_radial_keys(void) {
    reset_table();
    stub_client = false;
    radial_game_init();
    radial_use_config(T_RADIAL, 1);
    radial_set_event_handler(rad_record);
    RadialScreen scr = { 1000, 800, 1 };
    radial_set_screen(&scr);
    RadialTarget tg = { 3, 4 };
    CHECK(!radial_key(RADIAL_KEY_NEXT)); /* closed */
    /* Next twice, Enter: Action 2 */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(radial_key(RADIAL_KEY_NEXT) && radial_key(RADIAL_KEY_NEXT) && radial_key(RADIAL_KEY_ENTER));
    CHECK(rad_nevents == 2 && !strcmp(rad_events[0].id, "action.2"));
    rad_settle();
    /* Prev from nothing: the last entry (GM action); a disabled one does nothing */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(radial_key(RADIAL_KEY_PREV) && radial_key(RADIAL_KEY_ENTER) && !strcmp(rad_events[0].id, "action.gm"));
    rad_settle();
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    for (int i = 0; i < 4; i++) radial_key(RADIAL_KEY_NEXT); /* Action 3: nothing on the tile */
    CHECK(radial_key(RADIAL_KEY_ENTER) && rad_nevents == 0 && radial_is_open());
    /* a submenu: Menu A, then Prev = its last entry (Option A6) */
    radial_key(RADIAL_KEY_PREV); /* Menu A */
    CHECK(radial_key(RADIAL_KEY_ENTER) && radial_depth() == 1 && !strcmp(radial_submenu_id(), "menu.a"));
    CHECK(radial_key(RADIAL_KEY_PREV) && radial_key(RADIAL_KEY_ENTER) && !strcmp(rad_events[0].id, "a.6"));
    rad_settle();
    /* Enter with nothing highlighted: the centre (here the menu's own action; Back in a submenu) */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(radial_key(RADIAL_KEY_ENTER) && !strcmp(rad_events[0].id, "center"));
    rad_settle();
    radial_open("tile", &tg, 500, 400);
    radial_key(RADIAL_KEY_NEXT);
    radial_key(RADIAL_KEY_NEXT);
    radial_key(RADIAL_KEY_NEXT); /* Menu A */
    radial_key(RADIAL_KEY_ENTER);
    CHECK(radial_depth() == 1 && radial_key(RADIAL_KEY_ENTER) && radial_depth() == 0 && radial_is_open()); /* Back */
    radial_close();
    rad_settle();
    radial_use_config(NULL, 0);
    reset_table();
}
```

Call it from `main` after `test_radial_menu();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'radial_key'`.

- [ ] **Step 3: Implement**

`src/radial.h`:

```c
/* The keyboard (G2). NEXT / PREV highlight the next / previous entry of the open ring, clockwise and wrapping (from
 * nothing: the first / last); ENTER chooses the highlighted entry, or presses the centre with nothing highlighted.
 * The highlight is the hover the mouse sets, so it shows the entry's name. False while closed. */
typedef enum { RADIAL_KEY_NEXT, RADIAL_KEY_PREV, RADIAL_KEY_ENTER } RadialKey;
bool radial_key(RadialKey k);
```

`src/radial.c`, after `radial_clear_hover`:

```c
bool radial_key(RadialKey k) {
    if (state != ST_OPEN) return false;
    if (k == RADIAL_KEY_ENTER) {
        Part p = hover.kind == PART_RING ? hover : (Part){ PART_CENTER, -1 };
        hover = (Part){ PART_NONE, -1 };
        activate(p); /* a disabled entry does nothing; the highlight is gone, the next key starts again */
        return true;
    }
    int ri = current_ring();
    int n = ri >= 0 ? rings[ri].lv.n : 0;
    if (n == 0) return true;
    int i = hover.kind == PART_RING ? hover.idx : -1;
    if (k == RADIAL_KEY_NEXT) i = (i + 1) % n;
    else i = i < 0 ? n - 1 : (i + n - 1) % n;
    hover = (Part){ PART_RING, i };
    char part[16];
    snprintf(part, sizeof(part), "ring.%d", i + 1);
    radial_part_point(part, &hoverX, &hoverY); /* the tooltip goes beside the entry */
    return true;
}
```

After Enter the highlight is cleared. In a new submenu ring the first NEXT starts at its top entry, and after a
disabled entry the next key starts again from nothing. `activate` already handles the centre: Back in a submenu,
the menu's centre action, or closing a menu without one. `radial.c` has `<stdio.h>` (its config check uses
`snprintf`).

`src/radial_game.h`:

```c
/* A key while the menu is open (G2): the arrows and Tab pick, Enter chooses, Right Shift + Enter and Esc close.
 * True = used (every key but the modifiers while it is open, so the arrows don't move the tile cursor). */
bool radial_game_key(SDL_Keycode key);
```

`src/radial_game.c`:

```c
bool radial_game_key(SDL_Keycode key) {
    if (!radial_is_open()) return false;
    bool shift = gh->isShiftDown || gh->isRShiftDown;
    switch (key) {
    case SDLK_LSHIFT: case SDLK_RSHIFT: case SDLK_LCTRL: case SDLK_RCTRL: case SDLK_LALT: case SDLK_RALT:
        return false; /* the game tracks them */
    case SDLK_RIGHT: case SDLK_DOWN: return radial_key(RADIAL_KEY_NEXT);
    case SDLK_LEFT: case SDLK_UP: return radial_key(RADIAL_KEY_PREV);
    case SDLK_TAB: return radial_key(shift ? RADIAL_KEY_PREV : RADIAL_KEY_NEXT);
    case SDLK_RETURN: case SDLK_KP_ENTER:
        if (gh->isRShiftDown) radial_game_close(); /* like a right click on the menu */
        else radial_key(RADIAL_KEY_ENTER);
        return true;
    case SDLK_ESCAPE:
        radial_game_close();
        return true;
    default:
        return false; /* number keys (the hotbar), ':' (the console) and the rest work as before */
    }
}
```

`radial_game.h` includes `app.h`, which includes `<SDL3/SDL.h>`, so `SDL_Keycode` is known there.

- [ ] **Step 4: Run the tests**

Run: `make test`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add src/radial.h src/radial.c src/radial_game.h src/radial_game.c tests/core_test.c
git commit -m "Radial menu: the arrows and Tab pick an entry, Enter chooses it"
```

### Task 4: The key routing

**Files:**
- Modify: `src/input.c`

`input.c` is not in the core tests. Task 5's e2e checks this task.

- [ ] **Step 1: The radial menu first**

`src/input.c`, `key_pressed`: right after `CON->swallowText = false;`, before A1's panel keys and the HUD's text
key, add:

```c
    bool arrow = key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_UP || key == SDLK_DOWN;
    if (!CON->active && (!k->repeat || arrow) && radial_game_key(key)) return; /* the open menu takes the keys (G2) */
```

A held arrow key repeats and keeps moving the highlight. Other keys act once per press.

- [ ] **Step 2: The panels' new keys**

In A1's `panel_keys`:
- `if (key == SDLK_TAB) return panel_key(PANEL_KEY_TAB);` becomes
  `if (key == SDLK_TAB) return panel_key(gh->isShiftDown || gh->isRShiftDown ? PANEL_KEY_BACKTAB : PANEL_KEY_TAB);`.
  Without any panel open, `panel_key` returns false and Tab goes on to the bar (step 3).
- after it, add:

```c
    if (panel_nav_active()) {
        if (key == SDLK_UP) return panel_key(PANEL_KEY_UP);
        if (key == SDLK_DOWN) return panel_key(PANEL_KEY_DOWN);
        if (key == SDLK_LEFT) return panel_key(PANEL_KEY_LEFT);
        if (key == SDLK_RIGHT) return panel_key(PANEL_KEY_RIGHT);
    }
```

- [ ] **Step 3: The bar's focus**

In `key_pressed`'s non-console branch (`} else { switch (key) {`):
- add a case: `case SDLK_TAB: hud_game_nav(gh->isShiftDown || gh->isRShiftDown ? HUD_NAV_PREV : HUD_NAV_NEXT); break;`;
- the four arrow cases first check the bar's focus. `case SDLK_LEFT:` becomes

```c
        case SDLK_LEFT:
            if (hud_game_nav_active()) hud_game_nav(HUD_NAV_LEFT);
            else move_tile_under_mouse(gh->isRShiftDown ? 5 : 6);
            break;
```

  Right becomes `HUD_NAV_RIGHT` or `move_tile_under_mouse(gh->isRShiftDown ? 2 : 3)`. Up becomes `HUD_NAV_PREV`,
  else the zoom or `move_tile_under_mouse(1)`. Down becomes `HUD_NAV_NEXT`, else the zoom or
  `move_tile_under_mouse(4)`.

In the always-active part:
- `SDLK_ESCAPE`: add a first branch `if (hud_game_nav_active()) hud_game_nav_clear(); else` before
  `if (radial_is_open())`, so Esc drops the bar's focus first;
- `SDLK_RETURN`: after `if (CON->active) { … }`, add
  `if (hud_game_nav_active()) { hud_game_nav(HUD_NAV_PRESS); break; } /* the bar's focused button */`.

- [ ] **Step 4: Right Shift + Enter opens the menu**

`SDLK_RETURN`, the keyboard-cursor branch:

```c
        if (!gh->mouseActive) {
            /* simulate a click on the keyboard cursor */
            gh->mousePos = gh->hasTileUnderMouse ? hex_center(gh->tileUnderMouse)
                                                 : (Vec2){ gh->winW / 2, gh->winH / 2 };
            if (gh->isRShiftDown) rmb_pressed();
            else lmb_pressed();
        }
```

becomes

```c
        if (!gh->mouseActive) {
            /* simulate a click on the keyboard cursor */
            gh->mousePos = gh->hasTileUnderMouse ? hex_center(gh->tileUnderMouse)
                                                 : (Vec2){ gh->winW / 2, gh->winH / 2 };
            if (gh->isRShiftDown && gh->mode == DRAG_MODE) radial_game_open(gh->mousePos); /* the tile's menu (G2) */
            else if (gh->isRShiftDown) rmb_pressed();
            else lmb_pressed();
        }
```

A mouse right click in the Drag tool opens the menu on release (`rclick_pending`). The keyboard has no release to
wait for, so it opens at once. An open menu took Right Shift + Enter in step 1 and closed, so this branch only runs
while the menu is closed.

- [ ] **Step 5: Build and try it**

Run: `make && ./toh`. Press an arrow key (the cursor appears), then Right Shift + Enter: the tile menu opens. Press
the arrows (the entries highlight with their names) and Esc. Type `:c` on a tile, select it with Enter, and press
Right Shift + Enter: its action menu. Press Down, Enter (Minor action), then Enter again (Back).

- [ ] **Step 6: Commit**

```bash
git add src/input.c
git commit -m "Keyboard: Right Shift + Enter opens the tile menu; arrows, Tab and Enter reach menus, panels and the bar"
```

### Task 5: e2e, guides, commit

**Files:**
- Create: `tests/e2e_keyboard.sh`
- Modify: `Makefile`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_keyboard.sh` (`chmod +x`). It creates a character without the mouse, from the tile menu to placing:

```bash
#!/usr/bin/env bash
# End-to-end check of keyboard-only play: an arrow key shows the cursor, Right Shift + Enter opens the tile menu,
# Down x3 + Enter chooses Create character, and the creation steps go by Enter (the name field) and Shift + Tab +
# Enter (Next >) up to placing it with Enter. Opens a window (needs Wayland or X11).
# Usage: tests/e2e_keyboard.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
icon=resources/images/toolIcons/area.png
next() { printf -- '--exec\n@key lshift+tab\n--exec\n@wait 2\n--exec\n@key return\n--exec\n@wait 3\n'; }

mapfile -t steps < <(next; next; printf -- '--exec\n@key tab\n--exec\n@key return\n--exec\n@wait 3\n'; next; next)
timeout 60 ./toh --size 900x650 --auto-file "$icon" --exec "@logfile $out/log.txt" \
    --exec "@wait 5" --exec "@key down" --exec "@wait 2" --exec "@key rshift+return" --exec "@wait 20" \
    --exec "@radialpoint ring.1 $out/menu" \
    --exec "@key down" --exec "@key down" --exec "@key down" --exec "@key return" --exec "@wait 5" \
    --exec "@hudrect cc.name $out/name" --exec "@type Kiri" --exec "@key return" --exec "@wait 3" \
    "${steps[@]}" \
    --exec "@key return" --exec "@wait 5" --exec "@hudrect cc.start $out/start" \
    --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

[ -s "$out/menu" ] || fail "Right Shift + Enter did not open the tile menu"
[ -s "$out/name" ] || fail "Down x3 + Enter did not choose Create character"
grep -q "Click a tile to place Kiri" "$out/log.txt" || fail "the creation steps did not reach placing"
[ ! -s "$out/start" ] || fail "Enter did not place the character"

echo "e2e keyboard: OK"
```

The steps after the name:
- size: Shift + Tab, Enter (Next >);
- attributes: Shift + Tab, Enter;
- picture: Tab (the first control, **Choose picture…**) and Enter; `--auto-file` answers the file dialog. Then
  Shift + Tab (from Choose picture… it wraps to the last control, Next >) and Enter;
- summary: Shift + Tab, Enter. Placing starts and logs "Click a tile to place Kiri".
- The last Enter places Kiri on the cursor's tile. The bar then has no **+ Create character** (`cc.start`) any
  more.

Each step's rows are new (`hud_use_config`), so the keyboard focus starts empty and Shift + Tab lands on the last
control, **Next >**. The cursor tile is the one Down moved to, and it is empty on a new table.

Add `./tests/e2e_keyboard.sh` to the `e2e` target.

Run: `make && ./tests/e2e_keyboard.sh && make e2e`
Expected: `e2e keyboard: OK`, all others OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 17 (Keyboard-only play): the table becomes

```markdown
| Input | Action |
|---|---|
| Arrow keys | Move a cursor from tile to tile (the view follows) |
| Right Shift + Left / Right | Move the cursor along the other diagonals |
| Enter | Left click on the cursor |
| Right Shift + Enter | Open the cursor tile's menu (Drag tool; with other tools: their right click) |
| Right Shift + Up / Down | Zoom in / out at the cursor |
| In a menu: Right / Down / Tab, Left / Up / Shift + Tab | Highlight the next / previous entry (its name shows) |
| In a menu: Enter | Choose the highlighted entry; with none, the centre (Back in a submenu) |
| In a menu: Esc, or Right Shift + Enter | Close it |
| Tab / Shift + Tab | Focus the next / previous button, field, stepper or choice of the top panel, or of the bar |
| While focused: Up / Down | The previous / next control |
| While focused: Left / Right | Step a stepper, change a choice; otherwise like Up / Down |
| While focused: Enter | Press the focused button |
| While focused: Esc | Drop the focus (the next Esc does what it did before) |
```

and the paragraph under it becomes:

```markdown
While placing a new character (section 4), Enter places it on the cursor's tile and Right Shift + Enter goes back to
the summary. The creation steps work by keyboard: in the name field Enter is **Next >**, and on the other steps
Shift + Tab focuses **Next >** (Tab focuses the first control). A greyed-out focused button shows why. A mouse
click drops the keyboard focus.
```

Also change the radial menu section's sentence "The menu needs a mouse: keyboard-only play can't open it." to
"Keyboard: Right Shift + Enter opens it on the cursor's tile (section 17)."

`playercontrols.md`: in the keyboard section (`grep -n -i "keyboard" playercontrols.md`), add:

```markdown
**Without a mouse:** the arrow keys move a cursor over the tiles and Enter clicks there. **Right Shift + Enter**
opens the tile's menu; pick with the arrows and Enter, close with Esc. **Tab** moves through the buttons of the bar
or of an open panel, and Enter presses the focused one.
```

`README.md`, Controls table: the keyboard row becomes
`| Arrows + Enter, Right Shift + Enter, Tab | play without a mouse: the cursor, the tile menu, the buttons |`.

- [ ] **Step 3: Commit**

```bash
git add tests/e2e_keyboard.sh Makefile gmcontrols.md playercontrols.md README.md
git commit -m "Keyboard reachability: e2e and guides"
```

Test mode: no new requirement. The keyboard reaches the same entries and buttons, with the same rules.
