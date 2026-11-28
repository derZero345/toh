# B4 Settings Panel Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** One **Settings** dialog sets everything a user can change about the display without the console or a
shortcut: theme, UI size, HUD shown, pop-up messages, tile coordinates, and clearing the log. It opens from
☰ → View → Settings… and from the start screen.

**Architecture:**
- A game-side module `src/settings_ui.c` is a modal A1 panel. It shows the current values every frame and changes
  them through the same functions the commands and shortcuts use:
  - `cmd_theme_set`, `cmd_hud`, `cmd_debug_toggle`, `cmd_clear` from A2;
  - `gfx_change_ui_scale`.
- The pop-ups (A3) get an on/off switch kept in the settings file (`toasts = on|off`).
- `graphics.c` exposes the UI size steps.

**Tech Stack:** C11, A1 panels, A2 commands, A3 toasts, `settings.h`, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (B4). Needs A1, A2, A3, B1 and B3.

---

## Behaviour

**Settings** is a modal card in the middle of the window, with a ✕. Each row has a name on the left and its control
on the right:

| Row | Control | Does the same as |
|---|---|---|
| Theme | Purple / Red / Green / Yellow / Light / Dark / Black | `:t <name>` (saved) |
| UI size | − value + (0 = normal, −24 to 64) | Ctrl + / Ctrl − (saved) |
| HUD | Shown / Hidden | `:hud` (until the next start) |
| Pop-up messages | On / Off | new; saved as `toasts` |
| Tile coordinates | Off / On | `:d` |

Below them are **Clear log** (like `:cl`) and **Close**. Esc, Enter and ✕ close it too. Each change applies at
once; there is no Cancel. With pop-up messages off, log lines no longer pop up while the log is hidden. The log
still has them.

## File structure

| File | Change |
|---|---|
| `src/toast.h`, `src/toast.c` | `toast_set_enabled`, `toast_enabled` |
| `src/app.h`, `src/graphics.c` | `gfx_ui_scale_steps`; `toasts` from the settings file at start |
| `src/settings_ui.h`, `src/settings_ui.c` | new: the dialog |
| `src/menu_ui.c` | View → Settings… |
| `src/start_ui.c` | Settings… on the start screen |
| `Makefile` | `src/settings_ui.c` in `CORE_SRC` |
| `tests/core_stubs.c` | `gfx_ui_scale_steps`, `gfx_change_ui_scale` |
| `tests/core_test.c` | `test_toast_switch`, `test_settings_dialog` |
| `tests/e2e_settings.sh` | theme and pop-ups through the dialog are saved |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the dialog, `toasts` key |

### Task 1: Pop-ups on and off

**Files:**
- Modify: `src/toast.h`, `src/toast.c`, `src/graphics.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`:

```c
static void test_toast_switch(void) {
    toast_clear();
    toast_set_enabled(false);
    CHECK(!toast_enabled());
    toast_push("hidden", 100);
    CHECK(toast_visible(100) == 0);
    toast_push("a", 100);
    toast_set_enabled(true);
    CHECK(toast_enabled() && toast_visible(100) == 0); /* nothing comes back */
    toast_push("b", 100);
    CHECK(toast_visible(100) == 1);
    toast_push("c", 100);
    toast_set_enabled(false); /* turning them off clears what is shown */
    CHECK(toast_visible(100) == 0);
    toast_set_enabled(true);
    toast_clear();
}
```

Call it from `main` after `test_toasts();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'toast_set_enabled'`.

- [ ] **Step 3: Implement**

`src/toast.h`, after `toast_clear`:

```c
/* The Settings dialog's "Pop-up messages" (settings file: toasts = on|off). Off: toast_push keeps nothing, and
 * the ones shown go. On at start. */
void toast_set_enabled(bool on);
bool toast_enabled(void);
```

`src/toast.c`:

```c
static bool enabled = true;

void toast_set_enabled(bool on) {
    enabled = on;
    if (!on) count = 0;
}

bool toast_enabled(void) { return enabled; }
```

and the first line of `toast_push` becomes `if (!enabled) return;` (above the `count == TOAST_MAX` check).

`src/graphics.c`, `gfx_init`, after `ui_scale_from_settings();`:

```c
    const char *toasts = settings_get("toasts"); /* the Settings dialog's "Pop-up messages" */
    toast_set_enabled(!toasts || strcmp(toasts, "off") != 0);
```

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 2: The dialog

**Files:**
- Create: `src/settings_ui.h`, `src/settings_ui.c`
- Modify: `src/app.h`, `src/graphics.c`, `Makefile`, `tests/core_stubs.c`, `tests/core_test.c`

- [ ] **Step 1: The UI size steps**

`src/app.h`, after `gfx_change_ui_scale`:

```c
int gfx_ui_scale_steps(void); /* the UI size: steps from the normal size (GFX_UI_SCALE_MIN..GFX_UI_SCALE_MAX) */
#define GFX_UI_SCALE_MIN (-24)
#define GFX_UI_SCALE_MAX 64
```

`src/graphics.c`: the line `enum { UI_SCALE_MIN = -24, UI_SCALE_MAX = 64, TOOLBOX_MIN = 8 };` becomes
`enum { UI_SCALE_MIN = GFX_UI_SCALE_MIN, UI_SCALE_MAX = GFX_UI_SCALE_MAX, TOOLBOX_MIN = 8 };`, and after
`gfx_change_ui_scale` add:

```c
int gfx_ui_scale_steps(void) { return ui_scale_steps; }
```

- [ ] **Step 2: Write the failing test**

`tests/core_stubs.c`, at the end:

```c
/* graphics.c's UI size for the Settings dialog */
int stub_ui_steps;
int gfx_ui_scale_steps(void) { return stub_ui_steps; }
void gfx_change_ui_scale(int delta) { stub_ui_steps += delta; }
```

`tests/core_test.c`: add `#include "settings_ui.h"`, `extern int stub_ui_steps;` and:

```c
/* ---- the Settings dialog (B4) ---- */

static void test_settings_dialog(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    settings_init(NULL); /* in memory only: test_settings left a file behind */
    static const char *const NAMES[] = { "purple", "red", "green", "yellow", "light", "dark", "black" };
    app.nthemes = 7;
    for (int i = 0; i < 7; i++) snprintf(app.themes[i].name, sizeof(app.themes[i].name), "%s", NAMES[i]);
    app.currentTheme = 4;
    stub_ui_steps = 0;
    stub_theme_changes = stub_log_clears = 0;
    toast_set_enabled(true);
    cmd_hud(1);
    settings_ui_open();
    CHECK(panel_find(SETTINGS_PANEL) && panel_any_modal());
    panel_update(false);
    /* the theme choice: option 5 is "dark" */
    HudEvent ev = { .type = HUD_EV_CHOICE, .key = "set.theme", .value = 5 };
    settings_ui_event(&ev);
    CHECK(stub_theme_changes == 1 && !strcmp(settings_get("theme"), "dark"));
    ev = (HudEvent){ .type = HUD_EV_STEP, .key = "set.ui", .value = 1 };
    settings_ui_event(&ev);
    CHECK(stub_ui_steps == 1);
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.toasts", .value = 1 }; /* Off */
    settings_ui_event(&ev);
    CHECK(!toast_enabled() && !strcmp(settings_get("toasts"), "off"));
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.hud", .value = 1 }; /* Hidden */
    settings_ui_event(&ev);
    hud_select(NULL);
    CHECK(!hud_visible());
    bool dbg = app.debugMode;
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.coords", .value = dbg ? 0 : 1 };
    settings_ui_event(&ev);
    CHECK(app.debugMode == !dbg);
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.coords", .value = app.debugMode ? 1 : 0 }; /* no change */
    settings_ui_event(&ev);
    CHECK(app.debugMode == !dbg);
    app.debugMode = dbg;
    CHECK(t_click(SETTINGS_PANEL, "set.clear") && stub_log_clears == 1);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(SETTINGS_PANEL));
    panel_flush();
    toast_set_enabled(true);
    cmd_hud(1);
    app.nthemes = 0;
}
```

Call it from `main` after `test_start_screen();`. Add `#include "settings.h"` if `core_test.c` doesn't have it.

- [ ] **Step 3: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: settings_ui.h: No such file or directory`.

- [ ] **Step 4: Write `src/settings_ui.h`**

```c
/* The Settings dialog: a modal panel (panel.h) with the theme, the UI size, the HUD, the pop-up messages, the
 * tile coordinates and Clear log. Every change applies at once through the same functions as the commands. */
#ifndef TOH_SETTINGS_UI_H
#define TOH_SETTINGS_UI_H

#include "hud.h"

#define SETTINGS_PANEL "settings"

void settings_ui_open(void);
void settings_ui_event(const HudEvent *ev); /* the panel's events (public for the tests) */

#endif
```

- [ ] **Step 5: Write `src/settings_ui.c`**

```c
/* The Settings dialog (see settings_ui.h). */
#include "settings_ui.h"

#include "app.h"
#include "commands.h"
#include "panel.h"
#include "settings.h"
#include "toast.h"

#include <stdio.h>
#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
#define NAME(key, text) { .type = HUD_LABEL, .key = (key), .label = (text), .width = 130 }

static const HudElement THEME[] = {
    NAME("set.l.theme", "Theme"), { .type = HUD_CHOICE, .key = "set.theme", .accent = HUD_ACCENT_BLUE, .width = 520 },
};
static const HudElement UI[] = {
    NAME("set.l.ui", "UI size"), { .type = HUD_STEPPER, .key = "set.ui", .accent = HUD_ACCENT_BLUE, .width = 160 },
};
static const HudElement HUDROW[] = {
    NAME("set.l.hud", "HUD"), { .type = HUD_CHOICE, .key = "set.hud", .accent = HUD_ACCENT_BLUE, .width = 220 },
};
static const HudElement TOASTS[] = {
    NAME("set.l.toasts", "Pop-up messages"),
    { .type = HUD_CHOICE, .key = "set.toasts", .accent = HUD_ACCENT_BLUE, .width = 220 },
};
static const HudElement COORDS[] = {
    NAME("set.l.coords", "Tile coordinates"),
    { .type = HUD_CHOICE, .key = "set.coords", .accent = HUD_ACCENT_BLUE, .width = 220 },
};
static const HudElement BUTTONS[] = {
    { .type = HUD_BUTTON, .key = "set.clear", .accent = HUD_ACCENT_GREY, .label = "Clear log", .width = 120 },
    { .type = HUD_LABEL, .key = "set.gap", .width = 20 }, /* flex: pushes Close to the right */
    { .type = HUD_BUTTON, .key = "set.close", .accent = HUD_ACCENT_GREEN, .label = "Close", .width = 120 },
};
static const HudRow ROWS[] = { ROW(THEME), ROW(UI), ROW(HUDROW), ROW(TOASTS), ROW(COORDS), ROW(BUTTONS) };

static bool main_hud_visible(void) {
    HudSurface *prev = hud_select(NULL);
    bool v = hud_visible();
    hud_select(prev);
    return v;
}

static void publish(Panel *p) {
    const char *themes[HUD_MAX_CHOICES];
    char names[HUD_MAX_CHOICES][16];
    int n = gh->nthemes < HUD_MAX_CHOICES ? gh->nthemes : HUD_MAX_CHOICES;
    for (int i = 0; i < n; i++) { /* "dark" → "Dark" */
        snprintf(names[i], sizeof(names[i]), "%s", gh->themes[i].name);
        if (names[i][0] >= 'a' && names[i][0] <= 'z') names[i][0] = (char)(names[i][0] - 32);
        themes[i] = names[i];
    }
    hud_set_choice("set.theme", themes, NULL, n, gh->currentTheme);
    hud_set_stepper("set.ui", "UI size", gfx_ui_scale_steps(), GFX_UI_SCALE_MIN, GFX_UI_SCALE_MAX);
    static const char *const SHOWN[] = { "Shown", "Hidden" }, *const ONOFF[] = { "On", "Off" },
                             *const OFFON[] = { "Off", "On" };
    hud_set_choice("set.hud", SHOWN, NULL, 2, main_hud_visible() ? 0 : 1);
    hud_set_choice("set.toasts", ONOFF, NULL, 2, toast_enabled() ? 0 : 1);
    hud_set_choice("set.coords", OFFON, NULL, 2, gh->debugMode ? 1 : 0);
    hud_set_button("set.clear", "Clear log", true, NULL);
    hud_set_button("set.close", "Close", true, NULL);
}

void settings_ui_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.theme")) {
        if (ev->value >= 0 && ev->value < gh->nthemes) cmd_theme_set(gh->themes[ev->value].name);
    } else if (ev->type == HUD_EV_STEP && !strcmp(k, "set.ui")) {
        gfx_change_ui_scale(ev->value);
    } else if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.hud")) {
        cmd_hud(ev->value == 0);
    } else if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.toasts")) {
        toast_set_enabled(ev->value == 0);
        if (!settings_set("toasts", ev->value == 0 ? "on" : "off"))
            console_log("Could not save the setting to %s", settings_path());
    } else if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.coords")) {
        if ((ev->value == 1) != gh->debugMode) cmd_debug_toggle();
    } else if (ev->type == HUD_EV_BUTTON && !strcmp(k, "set.clear")) {
        cmd_clear();
    }
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "set.close")) panel_close(p);
    else settings_ui_event(ev);
}

void settings_ui_open(void) {
    if (panel_find(SETTINGS_PANEL)) return;
    PanelDef def = { .id = SETTINGS_PANEL, .rows = ROWS, .nrows = 6, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Settings", .closable = true, .defaultKey = "set.close", .cancelKey = "set.close",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}
```

`cmd_theme_set` (A2) already saves the theme. `gfx_change_ui_scale` saves the UI size. `cmd_hud` takes `1` / `0`.

`Makefile`: add `src/settings_ui.c` to `CORE_SRC`.

- [ ] **Step 6: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 3: Open it from the menu and the start screen

**Files:**
- Modify: `src/menu_ui.c`, `src/start_ui.c`, `tests/core_test.c`

- [ ] **Step 1: ☰ → View → Settings…**

`src/menu_ui.c`: add `#include "settings_ui.h"`, and as the last entry of `VIEW`:
`{ "menu.view.settings", "Settings…", NULL, settings_ui_open, NULL },`.

- [ ] **Step 2: The start screen**

`src/start_ui.c`: add `#include "settings_ui.h"`, a row
`static const HudElement SETTINGS[] = { BIG("start.settings", "Settings…", HUD_ACCENT_GREY) };` after `LOAD`, add
`ROW(SETTINGS)` at the end of `ROWS` and change `.nrows = 5` to `.nrows = 6`. In `publish`:
`hud_set_button("start.settings", "Settings…", true, NULL);`. In `on_event`:

```c
    } else if (!strcmp(ev->key, "start.settings")) {
        settings_ui_open(); /* on top; closing it goes back to the start screen */
```

- [ ] **Step 3: Extend the tests**

`test_start_screen` (B3) ends with the Play check:

```c
    start_ui_open();
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.play") && !panel_find(START_PANEL));
```

Insert between its `panel_update(false);` and the Play click:

```c
    CHECK(t_click(START_PANEL, "start.settings") && panel_find(SETTINGS_PANEL) && panel_find(START_PANEL));
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(SETTINGS_PANEL) && panel_find(START_PANEL)); /* back */
    panel_flush();
    panel_update(false);
```

Run: `make test`
Expected: PASS.

### Task 4: e2e and guides, then commit

**Files:**
- Modify: `tests/e2e_settings.sh`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

At the end of `tests/e2e_settings.sh`, before its final `echo`, add the check below.
- The script already exports `TOH_SETTINGS="$out/settings.txt"` and has `out` and `fail`. This part uses its own file
  `$out/dialog.txt` and an 800x600 window (the dialog is wider than 400 px).
- A choice splits its width equally between its options (`choice_option` in `hud_widgets.c`; the small gaps don't
  matter for a click in the middle). So option `i` of `n` is at `x + w * (2i + 1) / (2n)`: Dark is option 5 of 7,
  and Off is option 1 of 2.

```bash
# the Settings dialog (☰ → View → Settings…) changes and saves the theme and the pop-ups
dialog() { TOH_SETTINGS="$out/dialog.txt" timeout 60 ./toh --size 800x600 --exec "@click 16 16" --exec "@wait 2" \
    --exec "@clickpanel menu menu.view" --exec "@wait 2" --exec "@clickpanel menu.sub menu.view.settings" \
    --exec "@wait 2" "$@" --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"; }
dialog --exec "@panelrect settings set.theme $out/theme.txt" --exec "@panelrect settings set.toasts $out/toasts.txt"
[ -s "$out/theme.txt" ] || fail "☰ → View → Settings… did not open the dialog"
read -r tx ty tw th < "$out/theme.txt"
read -r ox oy ow oh < "$out/toasts.txt"
dialog --exec "@click $(( tx + tw * 11 / 14 )) $(( ty + th / 2 ))" --exec "@wait 2" \
       --exec "@click $(( ox + ow * 3 / 4 )) $(( oy + oh / 2 ))" --exec "@wait 2"
grep -qx "theme = dark" "$out/dialog.txt" || fail "the dialog did not save the theme: $(cat "$out/dialog.txt")"
grep -qx "toasts = off" "$out/dialog.txt" || fail "the dialog did not save the pop-ups: $(cat "$out/dialog.txt")"
```

`@panelrect` writes `x y w h` as whole numbers (A1, Task 8).

Run: `make && ./tests/e2e_settings.sh && make e2e`
Expected: all OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 16:
- after the ☰ menu part, add:

```markdown
### The Settings dialog

☰ → View → **Settings…** (or **Settings…** on the start screen) opens it. Every change applies at once:

| Row | Choices | Same as |
|---|---|---|
| Theme | Purple, Red, Green, Yellow, Light, Dark, Black | `:t <name>` (saved) |
| UI size | − / + (0 = normal, −24 to 64) | Ctrl + / Ctrl − (saved) |
| HUD | Shown / Hidden | `:hud` (until the next start) |
| Pop-up messages | On / Off | only here (saved as `toasts`); Off: log lines no longer pop up above the HUD |
| Tile coordinates | Off / On | `:d` |

**Clear log** clears the log like `:cl`. **Close**, Esc, Enter or ✕ close the dialog.
```

- the ☰ table: add `| View | Settings… | the Settings dialog (below) |`;
- the settings-file table: add
  `| `toasts` | Pop-up messages from the Settings dialog: `toasts = off` turns them off (anything else: on) |`;
- section 13 (start screen paragraph from B3): add **Settings…** to the list of buttons.

`playercontrols.md`, section 11 (Comfort): add a row or sentence: `☰ → View → Settings…: theme, UI size, HUD,
pop-up messages, tile coordinates.`

`README.md`:
- the settings sentence at line 31: add `and whether messages pop up (Settings dialog)`;
- the ☰ row of the Controls table: add `Settings…` to View.

- [ ] **Step 3: Commit**

```bash
git add src/toast.h src/toast.c src/app.h src/graphics.c src/settings_ui.h src/settings_ui.c src/menu_ui.c \
        src/start_ui.c Makefile tests/core_stubs.c tests/core_test.c tests/e2e_settings.sh gmcontrols.md \
        playercontrols.md README.md
git commit -m "Settings dialog: theme, UI size, HUD, pop-ups, tile coordinates, clear log"
```

Test mode: no new requirement.
