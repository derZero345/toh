# A2 Commands: Shared Command Layer Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The settings and toggles the UI needs (theme, clear log, debug mode, HUD, test mode, gamemaster mode) are
plain functions that the console and the UI both call, with the same checks and log lines.

**Architecture:** A new `src/commands.c` holds one function per action. `console.c` stops doing the work inline and
calls these functions. Later panels (A3 to B5) call the same functions. Session, save, load and the dice already
have such functions (`session_cmd_*`, `save_command`, `load_command`, `session_roll`) and stay where they are. The
big `:c` parser is split in D1, when the character sheet needs it.

**Tech Stack:** C11, core tests (`make test`) with `tests/core_stubs.c`.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (A2). Nothing changes for the user: the
same commands print the same lines. The guides stay as they are, and test mode is untouched.

---

## File structure

| File | Change |
|---|---|
| `src/commands.h`, `src/commands.c` | new: `cmd_theme_set`, `cmd_theme_list`, `cmd_clear`, `cmd_debug_toggle`, `cmd_hud`, `cmd_test_mode`, `cmd_game_master_toggle` |
| `src/app.h` | `console_clear_history` |
| `src/console.c` | calls them; `cmd_theme`/`cmd_clear` gone; `console_clear_history` |
| `Makefile` | `src/commands.c` in `CORE_SRC` |
| `tests/core_stubs.c` | `gfx_change_theme`, `console_clear_logs`, `console_clear_history`, `io_toggle_game_master` |
| `tests/core_test.c` | `test_commands` |

### Task 1: The command functions

**Files:**
- Create: `src/commands.h`, `src/commands.c`
- Modify: `Makefile`, `tests/core_stubs.c`, `tests/core_test.c`, `src/app.h`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "commands.h"` and these declarations next to the other `extern stub_…` lines:

```c
extern int stub_theme_changes, stub_log_clears, stub_history_clears, stub_gm_toggles;
```

then:

```c
/* ---- shared commands (A2) ---- */

static void test_commands(void) {
    reset_table();
    settings_init(NULL); /* memory only */
    snprintf(app.themes[0].name, sizeof(app.themes[0].name), "light");
    snprintf(app.themes[1].name, sizeof(app.themes[1].name), "dark");
    app.nthemes = 2;
    app.currentTheme = 0;

    /* a theme is chosen and remembered; an unknown one changes nothing */
    cmd_theme_set("dark");
    CHECK(app.currentTheme == 1 && settings_get("theme") && !strcmp(settings_get("theme"), "dark"));
    cmd_theme_set("nope");
    CHECK(app.currentTheme == 1 && !strcmp(settings_get("theme"), "dark"));

    cmd_clear();
    CHECK(stub_log_clears == 1 && stub_history_clears == 1);

    bool dbg = app.debugMode;
    cmd_debug_toggle();
    CHECK(app.debugMode == !dbg);
    cmd_debug_toggle();

    /* the HUD: on, off, toggle; on the main surface even while another one is selected */
    HudSurface *a = hud_surface_new(T_ROWS_BTN, 1), *prev = hud_select(a);
    cmd_hud(0);
    hud_select(NULL);
    CHECK(!hud_visible());
    hud_select(a);
    cmd_hud(-1);
    hud_select(prev);
    hud_surface_free(a);
    CHECK(hud_visible());
    cmd_hud(1);
    CHECK(hud_visible());

    /* test mode: the GM switches it; "already" when it doesn't change; players can't */
    cmd_test_mode(1);
    CHECK(app.testMode);
    cmd_test_mode(1);
    CHECK(app.testMode && !strcmp(stub_last_log, "Test mode is already on"));
    cmd_test_mode(-1);
    CHECK(!app.testMode);
    stub_client = true;
    cmd_test_mode(1);
    CHECK(!app.testMode && !strcmp(stub_last_log, ops_result_text(OPR_GM_ONLY)));
    cmd_game_master_toggle();
    CHECK(stub_gm_toggles == 0 && !strcmp(stub_last_log, ops_result_text(OPR_GM_ONLY)));
    stub_client = false;
    cmd_game_master_toggle();
    CHECK(stub_gm_toggles == 1);
    settings_free();
}
```

Call `test_commands();` from `main`, after `test_dialogs();` (A1). `T_ROWS_BTN` comes from A1's tests.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: commands.h: No such file or directory`.

- [ ] **Step 3: Write `src/commands.h`**

```c
/* Commands the console and the UI share: one function per action, with the console's checks and log lines, so a
 * button does exactly what the command does. */
#ifndef TOH_COMMANDS_H
#define TOH_COMMANDS_H

void cmd_theme_set(const char *name); /* :t <name>: shows it and remembers it for the next start (settings.h) */
void cmd_theme_list(void);            /* :t */
void cmd_clear(void);                 /* :cl: the log and the command history */
void cmd_debug_toggle(void);          /* :d */
void cmd_hud(int on);                 /* :hud: 1 on, 0 off, -1 toggle (the bottom HUD) */
void cmd_test_mode(int on);           /* :tm: 1 on, 0 off, -1 toggle; GM only */
void cmd_game_master_toggle(void);    /* :gm; GM only */

#endif
```

- [ ] **Step 4: Write `src/commands.c`**

```c
/* Shared commands (see commands.h). The texts are the console's. */
#include "commands.h"

#include "app.h"
#include "hud.h"
#include "ops.h"
#include "session.h"
#include "settings.h"

void cmd_theme_set(const char *name) {
    /* remembered for the next start; a theme shown by :load is not */
    if (gfx_change_theme(name) && !settings_set("theme", gh->themes[gh->currentTheme].name))
        console_log("Could not save the theme to %s", settings_path());
}

void cmd_theme_list(void) {
    console_log("The following themes are available:");
    for (int i = 0; i < gh->nthemes; i++) {
        const Theme *t = &gh->themes[i];
        console_log("%s: Primary ff%02x%02x%02x, Secondary ff%02x%02x%02x", t->name, t->primary.r, t->primary.g,
                    t->primary.b, t->secondary.r, t->secondary.g, t->secondary.b);
    }
}

void cmd_clear(void) {
    console_clear_history();
    console_clear_logs();
}

void cmd_debug_toggle(void) { gh->debugMode = !gh->debugMode; }

void cmd_hud(int on) {
    HudSurface *prev = hud_select(NULL); /* the bottom HUD, also when a panel's surface is selected */
    hud_set_visible(on < 0 ? !hud_visible() : on != 0);
    hud_select(prev);
}

void cmd_test_mode(int on) {
    bool want = on < 0 ? !gh->testMode : on != 0;
    if (session_is_client()) {
        console_log("%s", ops_result_text(OPR_GM_ONLY));
    } else if (want == gh->testMode) {
        console_log("Test mode is already %s", want ? "on" : "off");
    } else {
        Op tm = { .type = OP_SET_TEST_MODE, .value = want };
        ops_submit(&tm);
    }
}

void cmd_game_master_toggle(void) {
    if (session_is_client()) console_log("%s", ops_result_text(OPR_GM_ONLY));
    else io_toggle_game_master();
}
```

- [ ] **Step 5: Declare `console_clear_history` and add the stubs**

`src/app.h`, after `void console_clear_logs(void);`:
`void console_clear_history(void); /* the command history (:cl) */`.

`tests/core_stubs.c`, at the end:

```c
/* commands.c's calls into graphics.c, console.c and input.c */
int stub_theme_changes, stub_log_clears, stub_history_clears, stub_gm_toggles;
bool gfx_change_theme(const char *name) {
    for (int i = 0; i < gh->nthemes; i++)
        if (!strcmp(gh->themes[i].name, name)) {
            gh->currentTheme = i;
            stub_theme_changes++;
            return true;
        }
    console_log("Unknown theme: %s", name);
    return false;
}
void console_clear_logs(void) { stub_log_clears++; }
void console_clear_history(void) { stub_history_clears++; }
void io_toggle_game_master(void) { stub_gm_toggles++; }
```

`Makefile`: add `src/commands.c` to `CORE_SRC`.

- [ ] **Step 6: Run the tests**

Run: `make test`
Expected: PASS. If the core-test link reports a duplicate `gfx_change_theme`, `console_clear_logs` or
`io_toggle_game_master`, an earlier plan already stubbed it: delete the new duplicate, keep the counter and make the
existing stub count.

- [ ] **Step 7: Commit**

```bash
git add src/commands.h src/commands.c src/app.h Makefile tests/core_stubs.c tests/core_test.c
git commit -m "Commands: theme, clear, debug, HUD, test mode and GM mode as shared functions"
```

### Task 2: The console uses them

**Files:**
- Modify: `src/console.c`

- [ ] **Step 1: Add `console_clear_history` and remove the inline versions**

In `src/console.c`:
- add `#include "commands.h"`;
- replace `static void cmd_theme(Args *a) { … }` with:

```c
static void cmd_theme(Args *a) {
    if (a->argc > 1) cmd_theme_set(a->argv[1]);
    else cmd_theme_list();
}
```

- replace `static void cmd_clear(void) { … }` with:

```c
void console_clear_history(void) {
    for (int i = 0; i < C->history.count; i++) free(C->history.items[i]);
    da_clear(&C->history);
    C->historyIndex = 0;
}
```

- in `console_command`:
  - `else if (!strcmp(cmd, "debug") || !strcmp(cmd, ":d")) gh->debugMode = !gh->debugMode;` →
    `… cmd_debug_toggle();`
  - the `:gm` branch → `else if (!strcmp(cmd, "gamemaster") || !strcmp(cmd, ":gm")) cmd_game_master_toggle();`
  - `else if (!strcmp(cmd, "clear") || !strcmp(cmd, ":cl")) cmd_clear();` stays as it is (it now calls the shared
    `cmd_clear` from `commands.h`);
  - the `:hud` branch:

```c
    else if (!strcmp(cmd, "hud") || !strcmp(cmd, ":hud")) {
        if (a.argc == 1) cmd_hud(-1);
        else if (a.argc == 2 && !strcmp(a.argv[1], "on")) cmd_hud(1);
        else if (a.argc == 2 && !strcmp(a.argv[1], "off")) cmd_hud(0);
        else console_log("Usage: :hud [on|off]");
    }
```

  - the `:tm` branch:

```c
    else if (!strcmp(cmd, "testmode") || !strcmp(cmd, ":tm")) {
        if (a.argc == 1) cmd_test_mode(-1);
        else if (a.argc == 2 && !strcmp(a.argv[1], "on")) cmd_test_mode(1);
        else if (a.argc == 2 && !strcmp(a.argv[1], "off")) cmd_test_mode(0);
        else console_log("Usage: :tm [on|off]");
    }
```

Check: the old `:tm` printed the usage line before the GM check, and so does this version. `:tm off` while off still
says "Test mode is already off".

- [ ] **Step 2: Build and run every test**

Run: `make && make test && make e2e`
Expected: no warnings (in particular no unused static function); all tests pass. `tests/e2e_settings.sh` covers
`:t`, `tests/e2e_hud.sh` covers `:hud`, `tests/e2e_moves.sh` covers `:tm`.

- [ ] **Step 3: Check the guides, then commit**

Nothing a user types or sees changed, so `playercontrols.md`, `gmcontrols.md` and the README stay as they are.
Test mode: no new requirement.

```bash
git add src/console.c
git commit -m "Console: :t, :cl, :d, :hud, :tm and :gm call the shared commands

No user-visible change: guides and test mode unchanged."
```
