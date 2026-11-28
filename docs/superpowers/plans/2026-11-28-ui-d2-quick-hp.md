# D2 Quick HP and Stamina Changes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Click the HUD's HP or stamina bar (or **Change HP…** / **Change stamina…** in the character sheet) and a
small popup takes a number: **Damage** / **Heal** / **Set** for HP, **Spend** / **Recover** / **Set** for stamina.
They are the same changes as `:c damage`, `heal`, `hp`, `spend`, `recover` and `stamina`.

**Architecture:**
- The HUD's bar component gets a click: a bar with a `label` sends `HUD_EV_BUTTON` with its key on release, and
  shows the label as its hover text.
- A game-side module `src/quick_ui.c` is an A1 popup with a number field and three buttons. It builds the same
  `OP_SET_HEALTH` / `OP_SET_STAMINA` ops `cmd_character` sends.
- `hud_game.c` opens it for the bar's character; the sheet (D1) opens it from two buttons.

**Tech Stack:** C11, HUD widgets, A1 panels, D1 sheet, ops, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (D2). Needs D1.

---

## Behaviour

- **The bars:** the HUD's HP bar says "Click: change HP" when hovered, the stamina bar "Click: change stamina". A
  click opens a popup just above the HUD, at the bar's left edge.
- **HP popup:**
  - a line `Mao: HP 14/20`;
  - a number field (it has the focus), then **Damage** (red), **Heal** (green) and **Set** (grey).
  - Enter = Damage. The buttons are greyed out until the field holds a whole number ("Type a whole number").
  - Damage and Heal also need a number of 0 or more ("Damage and heal take 0 or more"). Set takes −1000000 to
    1000000, as `:c hp`.
  - A button applies the change and closes the popup. The log shows the usual line `Mao: 14/20 -> 10/20 (Injured)`.
- **Stamina popup:** the same with `Mao: stamina 6/9`, **Spend** (red), **Recover** (green) and **Set**. Spend is
  refused with "Not enough stamina" if it would go below 0, as `:c spend`. Enter = Spend.
- A press outside the popup, a right click or Esc closes it.
- **Who:**
  - the GM for every character; a player for their own (as `:c damage` etc.);
  - for a party member's bar a player sees the popup with the buttons greyed out ("Not your character").
- **In the sheet** (GM and owner): **Change HP…** and **Change stamina…** open the same popups (Change stamina… is
  greyed out without a stamina stat: "No stamina").

## File structure

| File | Change |
|---|---|
| `src/hud_widgets.c` | the bar's click and hover text |
| `src/hud_config.c` | labels on the HP and stamina bars |
| `src/quick_ui.h`, `src/quick_ui.c` | new: the popup |
| `src/hud_game.c` | the bars open it |
| `src/sheet_ui.c` | Change HP… / Change stamina… |
| `Makefile` | `src/quick_ui.c` in `CORE_SRC` |
| `tests/core_test.c` | `test_bar_click`, `test_quick_change` |
| `tests/e2e_sheet.sh` | damage through the bar |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the popups |

### Task 1: A click on a bar

**Files:**
- Modify: `src/hud_widgets.c`, `src/hud_config.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c` (after `hud_record`):

```c
static void test_bar_click(void) {
    static const HudElement bars[] = {
        { .type = HUD_BAR, .key = "hp", .accent = HUD_ACCENT_RED, .label = "Click: change HP" },
        { .type = HUD_BAR, .key = "plain", .accent = HUD_ACCENT_GREEN },
    };
    static const HudRow rows[] = { { &bars[0], 1 }, { &bars[1], 1 } };
    HudScreen scr = { 800, 600, 600, 32, 1 };
    hud_select(NULL);
    hud_use_config(rows, 2);
    hud_set_screen(&scr);
    hud_set_visible(true);
    hud_set_event_handler(hud_record);
    hud_begin_frame();
    HudBar b = { .solidHi = 1 };
    hud_set_bar("hp", &b);
    hud_set_bar("plain", &b);
    HudRect r;
    CHECK(hud_part_rect("hp", &r));
    hud_nevents = 0;
    hud_mouse_move(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(hud_tooltip() && !strcmp(hud_tooltip(), "Click: change HP"));
    hud_mouse_down(r.x + r.w / 2, r.y + r.h / 2);
    hud_mouse_up(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(hud_nevents == 1 && hud_events[0].type == HUD_EV_BUTTON && !strcmp(hud_events[0].key, "hp"));
    CHECK(hud_part_rect("plain", &r)); /* a bar without a label isn't clickable */
    hud_mouse_down(r.x + r.w / 2, r.y + r.h / 2);
    hud_mouse_up(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(hud_nevents == 1);
    hud_set_event_handler(NULL);
    hud_use_config(NULL, 0);
}
```

Call it from `main` after `test_hud_tab_click();` (D1).

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: FAIL at the tooltip and event checks.

- [ ] **Step 3: Implement**

`src/hud_widgets.c`, above the component table:

```c
/* A bar with a label is clickable (the game: change HP / stamina); the label is its hover text. */
static bool bar_mouse(const HudElement *e, HudRect r, HudValue *v, HudMouse m, HudUiState *ui, int self, float s,
                      HudEvent *ev) {
    if (!e->label || m.kind != HUD_MOUSE_UP || !hud_rect_contains(r, m.x, m.y)) return false;
    ev->type = HUD_EV_BUTTON;
    return true;
}

static const char *bar_tip(const HudElement *e, const HudValue *v, const HudUiState *ui, int self) {
    return e->label;
}
```

and `static const HudComponent BAR = { true, bar_min_width, bar_height, bar_draw, NULL, NULL };` becomes
`{ true, bar_min_width, bar_height, bar_draw, bar_mouse, bar_tip };`. A bar's `label` was unused until now
(`bar_draw` draws the value's text only). Update the `label` comment in
`hud.h`'s `HudElement`: `bar: clickable, with this as its hover text`.

`src/hud_config.c`: the HP bar gets `.label = "Click: change HP"`, the stamina bar `.label = "Click: change stamina"`.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS. The other HUD tests use their own rows or don't click the HP bar. `hud_game.c` ignores the event
until Task 2.

### Task 2: The popup

**Files:**
- Create: `src/quick_ui.h`, `src/quick_ui.c`
- Modify: `src/hud_game.c`, `src/sheet_ui.c`, `Makefile`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "quick_ui.h"` and:

```c
/* ---- quick HP and stamina changes (D2) ---- */

static void t_quick(const char *text, const char *button) {
    HudEvent ev = { .type = HUD_EV_TEXT, .key = "qk.n", .text = text };
    quick_ui_event(&ev);
    panel_update(false);
    t_click(QUICK_PANEL, button);
}

static void test_quick_change(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    e->maxHealth = e->health = 20;
    e->maxStamina = e->stamina = 9;
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    CHECK(panel_find(QUICK_PANEL) && !panel_any_modal());
    panel_update(false);
    CHECK(panel_text_focused());
    t_quick("4", "qk.minus");
    CHECK(e->health == 16 && !panel_find(QUICK_PANEL)); /* applied and closed */
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("2", "qk.plus");
    CHECK(e->health == 18);
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("-5", "qk.set");
    CHECK(e->health == -5);
    /* greyed out: not a number, or a negative damage */
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("x", "qk.minus");
    CHECK(e->health == -5 && panel_find(QUICK_PANEL));
    t_quick("-3", "qk.minus");
    CHECK(e->health == -5);
    panel_close_all();
    panel_flush();
    /* stamina: spend, recover (up to max), set; spending too much is refused */
    quick_ui_open(e->id, QUICK_STAMINA, 100, 500);
    t_quick("3", "qk.minus");
    CHECK(e->stamina == 6);
    quick_ui_open(e->id, QUICK_STAMINA, 100, 500);
    t_quick("10", "qk.plus");
    CHECK(e->stamina == 9);
    quick_ui_open(e->id, QUICK_STAMINA, 100, 500);
    t_quick("20", "qk.minus");
    CHECK(e->stamina == 9 && strstr(stub_last_log, "Not enough stamina"));
    panel_close_all();
    panel_flush();
    /* a player and someone else's character: greyed out */
    stub_client = true;
    snprintf(e->owner, sizeof(e->owner), "bob");
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("1", "qk.minus");
    CHECK(e->health == -5);
    panel_close_all();
    panel_flush();
    stub_client = false;
    reset_table();
}
```

Call it from `main` after `test_sheet_panel();` (D1). "Not enough stamina" is `ops_result_text(OPR_NO_STAMINA)`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: quick_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/quick_ui.h`**

```c
/* The quick HP / stamina popup (panel.h): a number and Damage / Heal / Set (HP) or Spend / Recover / Set (stamina),
 * the changes :c damage / heal / hp / spend / recover / stamina make. The HUD's bars and the sheet open it. */
#ifndef TOH_QUICK_UI_H
#define TOH_QUICK_UI_H

#include "hud.h"

#define QUICK_PANEL "quick"

typedef enum { QUICK_HP, QUICK_STAMINA } QuickWhat;

/* For character id, with its top left corner near x, y (kept inside the window). */
void quick_ui_open(uint32_t id, QuickWhat what, float x, float y);
void quick_ui_event(const HudEvent *ev); /* the panel's events (public for the tests) */

#endif
```

- [ ] **Step 4: Write `src/quick_ui.c`**

```c
/* The quick HP / stamina popup (see quick_ui.h). */
#include "quick_ui.h"

#include "app.h"
#include "ops.h"
#include "panel.h"
#include "savefmt.h"
#include "session.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const HudElement WHAT[] = { { .type = HUD_LABEL, .key = "qk.what", .width = 330 } };
static const HudElement FORM[] = {
    { .type = HUD_TEXTFIELD, .key = "qk.n", .accent = HUD_ACCENT_GOLD, .label = "0", .width = 80, .max_len = 8 },
    { .type = HUD_BUTTON, .key = "qk.minus", .accent = HUD_ACCENT_RED, .label = "Damage", .width = 80 },
    { .type = HUD_BUTTON, .key = "qk.plus", .accent = HUD_ACCENT_GREEN, .label = "Heal", .width = 80 },
    { .type = HUD_BUTTON, .key = "qk.set", .accent = HUD_ACCENT_GREY, .label = "Set", .width = 60 },
};
static const HudRow ROWS[] = { ROW(WHAT), ROW(FORM) };

static struct {
    uint32_t id;
    QuickWhat what;
    char text[16];
    bool focus;
} Q;

/* The field as a whole number in -SAVEFMT_MAX_HP..SAVEFMT_MAX_HP. */
static bool number(int *out) {
    const char *s = Q.text;
    while (isspace((unsigned char)*s)) s++;
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s) return false;
    while (isspace((unsigned char)*end)) end++;
    if (*end || v < -SAVEFMT_MAX_HP || v > SAVEFMT_MAX_HP) return false;
    *out = (int)v;
    return true;
}

static bool may_change(const Entity *e) {
    return !session_is_client() || (e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0);
}

static void publish(Panel *p) {
    Entity *e = entity_by_id(Q.id);
    if (!e || e->type != ENTITY_CHARACTER || (Q.what == QUICK_STAMINA && e->maxStamina <= 0)) {
        panel_close(p);
        return;
    }
    char name[CHAR_NAME_MAX + 16], t[HUD_TEXT_MAX];
    entity_display_name(e, name, sizeof(name));
    if (Q.what == QUICK_HP) snprintf(t, sizeof(t), "%s: HP %d/%d", name, e->health, e->maxHealth);
    else snprintf(t, sizeof(t), "%s: stamina %d/%d", name, e->stamina, e->maxStamina);
    hud_set_label("qk.what", t);
    hud_set_textfield("qk.n", Q.text);
    int v = 0;
    bool ok = number(&v), hp = Q.what == QUICK_HP;
    const char *why = !may_change(e) ? "Not your character" : !ok ? "Type a whole number" : NULL;
    const char *change_why = why       ? why
                             : v < 0   ? (hp ? "Damage and heal take 0 or more" : "Spend and recover take 0 or more")
                                       : NULL;
    hud_set_button("qk.minus", hp ? "Damage" : "Spend", change_why == NULL, change_why);
    hud_set_button("qk.plus", hp ? "Heal" : "Recover", change_why == NULL, change_why);
    hud_set_button("qk.set", "Set", why == NULL, why);
    if (Q.focus) {
        hud_focus("qk.n");
        Q.focus = false;
    }
}

static void submit(int mode, int value) {
    Op op = { .type = Q.what == QUICK_HP ? OP_SET_HEALTH : OP_SET_STAMINA, .healthMode = mode, .value = value };
    da_push(&op.ids, Q.id);
    ops_submit(&op); /* refused: it logged why (a toast shows it) */
    op_free(&op);
}

void quick_ui_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_TEXT && !strcmp(k, "qk.n")) {
        snprintf(Q.text, sizeof(Q.text), "%s", ev->text);
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    int v;
    if (!number(&v)) return;
    bool hp = Q.what == QUICK_HP;
    if (!strcmp(k, "qk.minus") && v >= 0) submit(hp ? HEALTH_CHANGE : STAMINA_SPEND, hp ? -v : v);
    else if (!strcmp(k, "qk.plus") && v >= 0) submit(HEALTH_CHANGE, v);
    else if (!strcmp(k, "qk.set")) submit(HEALTH_SET, v);
    else return;
    panel_close_id(QUICK_PANEL);
}

static void on_event(Panel *p, const HudEvent *ev) { quick_ui_event(ev); }

void quick_ui_open(uint32_t id, QuickWhat what, float x, float y) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER || (what == QUICK_STAMINA && e->maxStamina <= 0)) return;
    Q.id = id;
    Q.what = what;
    Q.text[0] = '\0';
    Q.focus = true;
    PanelDef def = { .id = QUICK_PANEL, .rows = ROWS, .nrows = 2, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .closeOnOutside = true, .defaultKey = "qk.minus", .publish = publish, .on_event = on_event };
    panel_open(&def);
}
```

`hud_set_button` sets the label every frame (its second argument), so the static `.label` values in `FORM` are only
the HP defaults. `apply_stamina` in `ops.c` subtracts for `STAMINA_SPEND`, adds for `HEALTH_CHANGE` and clamps to
the maximum, as `:c recover` does (`cmd_character` sends recover as `HEALTH_CHANGE`).

Add `src/quick_ui.c` to `CORE_SRC`.

- [ ] **Step 5: Open it from the bars**

`src/hud_game.c`: add `#include "quick_ui.h"`. In `on_event`, the button case becomes:

```c
    case HUD_EV_BUTTON: /* the HP and stamina bars (hud_config.c gives them a label: clickable) */
        if (shown_id && ev->key && (!strcmp(ev->key, "hp") || !strcmp(ev->key, "stamina"))) {
            HudRect bar, panel;
            if (hud_part_rect(ev->key, &bar) && hud_part_rect("panel", &panel)) {
                float above = 110 * hud_layout_scale(); /* about the popup's height */
                quick_ui_open(shown_id, ev->key[0] == 'h' ? QUICK_HP : QUICK_STAMINA, bar.x, panel.y - above);
            }
        }
        break;
    case HUD_EV_TEXT: case HUD_EV_SUBMIT: case HUD_EV_STEP: case HUD_EV_CHOICE:
        break; /* only the creation rows have controls */
```

The handler runs while the main surface is selected (it is the HUD's), so `hud_part_rect` and `hud_layout_scale`
are the HUD's.

- [ ] **Step 6: The sheet's buttons**

`src/sheet_ui.c`: add `#include "quick_ui.h"` and a row before the status row in `GM_ROWS` and `OWNER_ROWS`:

```c
static const HudElement QUICK[] = {
    { .type = HUD_BUTTON, .key = "sh.hp", .accent = HUD_ACCENT_RED, .label = "Change HP…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.st", .accent = HUD_ACCENT_GREEN, .label = "Change stamina…", .width = 150 },
};
```

In `publish`:

```c
    hud_set_button("sh.hp", "Change HP…", true, NULL);
    hud_set_button("sh.st", "Change stamina…", e->maxStamina > 0, "No stamina");
```

In `sheet_ui_event`'s button branch:

```c
        else if (!strcmp(k, "sh.hp") || !strcmp(k, "sh.st")) {
            HudRect r;
            if (panel_part_rect(SHEET_PANEL, k, &r))
                quick_ui_open(D.id, k[4] == 'h' ? QUICK_HP : QUICK_STAMINA, r.x, r.y + r.h + 4);
        }
```

- [ ] **Step 7: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 3: e2e, guides, commit

**Files:**
- Modify: `tests/e2e_sheet.sh`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_sheet.sh`, before the final `echo`:

```bash
# a click on the HP bar: 3 damage (the character has max HP 10 from :c h 10)
timeout 60 ./toh --size 1000x700 --auto-file "$pic" --exec "@click 500 200" --exec ":c name Mao h 10" \
    --exec "@wait 5" --exec "@click 500 200" --exec "@wait 5" --exec "@clickhud hp" --exec "@wait 2" \
    --exec "@type 3" --exec "@clickpanel quick qk.minus" --exec "@wait 2" --exec "@logfile $out/hp.txt" \
    --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $?"
grep -q "Mao: 10/10 -> 7/10" "$out/hp.txt" || fail "the HP bar's Damage did not work: $(tail -3 "$out/hp.txt")"
```

`@type` goes to the focused field: the popup gives its field the focus when it opens. `@clickhud hp` clicks the
middle of the bar's element, which is inside the frame.

Run: `make && ./tests/e2e_sheet.sh && make e2e`
Expected: all OK (`tests/e2e_hud.sh` reads the HP bar's colours but never clicks it).

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 4, **Names, current HP and stamina**: after the table add:

```markdown
**Without typing:** click the HUD's HP bar ("Click: change HP") or stamina bar, or **Change HP…** / **Change
stamina…** in the character sheet. A popup asks for a number (Enter = Damage / Spend):

| Button | HP | Stamina |
|---|---|---|
| red | **Damage**: `:c damage` | **Spend**: `:c spend` |
| green | **Heal**: `:c heal` | **Recover**: `:c recover` |
| grey | **Set**: `:c hp` | **Set**: `:c stamina` |

The buttons are greyed out until the field holds a whole number ("Type a whole number"); Damage, Heal, Spend and
Recover need 0 or more. A button applies the change to that one character and closes the popup; a press outside
it or Esc closes it without a change. Players can use it for their own characters; on a party member's bar the
buttons are greyed out ("Not your character").
```

`playercontrols.md`, section 3: replace "Type `:c spend <n>` to use stamina … `:c stamina <n>` sets it directly."
and the `:c damage` paragraph by putting first:

```markdown
**Click the HP bar** (or the stamina bar) to change it: type a number, then **Damage** / **Heal** / **Set**
(stamina: **Spend** / **Recover** / **Set**); Enter is Damage / Spend. Spend is refused with "Not enough stamina"
if you don't have enough.
```

and keep the typed commands after it as "Or type …".

`README.md`, Controls table: add
`| Click the HUD's HP / stamina bar | popup: Damage / Heal / Set HP, Spend / Recover / Set stamina |`.

- [ ] **Step 3: Commit**

```bash
git add src/hud.h src/hud_widgets.c src/hud_config.c src/quick_ui.h src/quick_ui.c src/hud_game.c src/sheet_ui.c \
        Makefile tests/core_test.c tests/e2e_sheet.sh gmcontrols.md playercontrols.md README.md
git commit -m "Quick HP and stamina: click a bar (or the sheet) for Damage / Heal / Set, Spend / Recover / Set"
```

Test mode: no new requirement (`:c spend`'s "Not enough stamina" isn't lifted by test mode today, and stays so).
