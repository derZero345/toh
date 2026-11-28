# B3 Start Screen, Host and Join Dialogs Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The game opens on a start screen (Play / Host a table… / Join a table… / Load a table…), and the GM can
host and a player can join through dialogs, from the start screen or from ☰ → Session. Nobody has to type `:host`
or `:join` any more.

**Architecture:**
- `src/start_ui.c` is the start screen, a modal A1 panel.
- `src/session_ui.c` holds the Host dialog and the Join dialog, also modal panels. They call `session_cmd_host` /
  `session_cmd_join` and follow the session's state every frame. Host shows "Connecting…" and then the join code
  with a Copy button; Join closes itself and the start screen once joined.
- `session.c` gets `session_join_code()`.
- `main.c` opens the start screen at launch unless a script (`--exec`) runs; `--start-screen` forces it for tests.
- `menu_ui.c` gets a **Session** group.

**Tech Stack:** C11, SDL3 clipboard, A1 panels, B1 menu, core tests, e2e with two game processes.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (B3). This plan also takes the Host and
Join dialogs from C1, because the start screen needs them; C1 keeps the session status chip, Stop hosting and Leave.

---

## Behaviour

- **Start screen:**
  - A modal card titled **Tales of Honor**, centred over the dimmed (empty) map.
  - Text: "Play on this computer, host a table for your players, or join someone's table. To quit, type :q in the
    console."
  - Buttons:
    - **Play** closes it (Enter and Esc do the same);
    - **Host a table…** opens the Host dialog;
    - **Join a table…** opens the Join dialog;
    - **Load a table…** closes it and opens the load dialog (like `:load`).
  - No Quit button: `:` opens the console as always, and `:q` quits.
  - It shows at every start, except when the game runs a script (`--exec`) without `--start-screen`.
- **Host dialog** (title **Host a table**):
  - A **Your name** field (default `GM`, at most 24 bytes; the console's rules apply).
  - **Players join** with the choice **Relay** / **Direct**, and a line explaining the choice:
    - Relay: "Players connect through the relay server; no router setup is needed."
    - Direct: "Players connect straight to this computer; the game tries to open the router port."
  - **Cancel** and **Host**. Host is greyed out without a name ("Enter your name").
  - **Host** is `:host [--direct] <name>`. If hosting started, the dialog shows "Connecting…" and then "Players join
    with this code (it is in your clipboard):" with the code, plus **Copy code** and **Close**. If hosting failed
    (the toasts say why) the form stays. If hosting ends while the dialog is open: "Not hosting any more; see the
    messages." **Close** also closes the start screen.
- **Join dialog** (title **Join a table**):
  - **Join code** (Ctrl + V pastes) and **Your name** fields; the code field has the focus first, Tab switches.
  - A line: "The GM gives you the code (it starts with toh1-)."
  - **Cancel** and **Join**. Join is greyed out until both are filled ("Enter the code and your name").
  - **Join** is `:join <code> <name>`. The line says "Joining…". Once joined, the dialog and the start screen close.
    If it fails: "Could not join; see the messages." and the form can be sent again. **Cancel** while joining stops
    it (`:leave`).
- **☰ → Session:**
  - **Host a table…** is greyed out while hosting ("You are already hosting") or at a table ("Leave the table first
    (:leave)").
  - **Join a table…** is greyed out while hosting ("Stop hosting first (:unhost)") or at a table ("You are already
    at a table").

## File structure

| File | Change |
|---|---|
| `src/session.h`, `src/session.c` | `session_join_code` |
| `src/session_ui.h`, `src/session_ui.c` | new: Host and Join dialogs |
| `src/start_ui.h`, `src/start_ui.c` | new: the start screen |
| `src/menu_ui.c` | Session group |
| `src/main.c` | start screen at launch, `--start-screen` |
| `Makefile` | `src/session_ui.c src/start_ui.c` in `CORE_SRC`; `tests/e2e_start.sh` in `e2e` |
| `tests/core_stubs.c` | session commands for the dialogs |
| `tests/core_test.c` | `test_start_screen`, `test_host_dialog`, `test_join_dialog` |
| `tests/e2e_start.sh` | new: host and join through the dialogs |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | start screen, dialogs, `--start-screen`, Session menu |

### Task 1: The join code for the dialog

**Files:**
- Modify: `src/session.h`, `src/session.c`

- [ ] **Step 1: Declare and implement**

`src/session.h`, after `session_my_name`:

```c
/* Host: our join code once players can join (out: JOINCODE_MAX_LEN bytes); false while connecting or not hosting. */
bool session_join_code(char *out, size_t cap);
```

`src/session.c`, after `session_my_name`:

```c
bool session_join_code(char *out, size_t cap) {
    char code[JOINCODE_MAX_LEN];
    if (S.role != ROLE_HOST || !S.codeReady || !joincode_encode(&S.code, code)) return false;
    snprintf(out, cap, "%s", code);
    return true;
}
```

`<stddef.h>` comes in through `ops.h`; if not, add it to `session.h`.

- [ ] **Step 2: Build**

Run: `make`
Expected: builds.

### Task 2: Host and Join dialogs

**Files:**
- Create: `src/session_ui.h`, `src/session_ui.c`
- Modify: `Makefile`, `tests/core_stubs.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_stubs.c`:
- change the existing `bool session_is_host(void) { return false; }` to
  `bool stub_host; bool session_is_host(void) { return stub_host; }`;
- change `bool session_is_client(void) { return stub_client; }` to
  `bool session_is_client(void) { return stub_client || stub_joining; }` and declare `bool stub_joining;` above it;
- at the end:

```c
/* session.c's commands for the Host and Join dialogs (session_ui.c); stub_*_ok: the command succeeds */
bool stub_host_ok = true, stub_join_ok = true, stub_code_ready;
int stub_hosts, stub_joins, stub_leaves;
bool stub_host_direct;
char stub_host_name[32], stub_join_code[320], stub_join_name[32];
void session_cmd_host(const char *name, bool direct) {
    stub_hosts++;
    stub_host_direct = direct;
    snprintf(stub_host_name, sizeof(stub_host_name), "%s", name);
    stub_host = stub_host_ok;
}
void session_cmd_join(const char *code, const char *name) {
    stub_joins++;
    snprintf(stub_join_code, sizeof(stub_join_code), "%s", code);
    snprintf(stub_join_name, sizeof(stub_join_name), "%s", name);
    stub_joining = stub_join_ok;
}
void session_cmd_leave(void) {
    stub_leaves++;
    stub_client = stub_joining = false;
}
bool session_join_code(char *out, size_t cap) {
    if (!stub_host || !stub_code_ready) return false;
    snprintf(out, cap, "toh1-TEST-CODE");
    return true;
}
bool session_ready(int n) { return stub_client || (stub_host && n == 0); }
```

`tests/core_test.c`: add `#include "session_ui.h"` and the externs
`extern bool stub_host, stub_joining, stub_host_ok, stub_join_ok, stub_code_ready, stub_host_direct;`
`extern int stub_hosts, stub_joins, stub_leaves;`
`extern char stub_host_name[32], stub_join_code[320], stub_join_name[32];`, then:

```c
/* ---- Host and Join dialogs (B3) ---- */

static bool t_type_text(const void *arg) { return hud_text_input((const char *)arg); }

static void test_host_dialog(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_host = stub_client = stub_joining = false;
    stub_host_ok = true;
    stub_code_ready = false;
    stub_hosts = 0;
    session_ui_host_open();
    CHECK(panel_find(HOST_PANEL) && panel_any_modal());
    panel_update(false);
    CHECK(panel_text_focused()); /* the name field */
    panel_run_on_top(t_type_text, "2");
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ENTER)); /* Enter = Host */
    CHECK(stub_hosts == 1 && !strcmp(stub_host_name, "GM2") && !stub_host_direct);
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(HOST_PANEL, "host.copy", &r) && panel_part_rect(HOST_PANEL, "host.status", &r));
    stub_code_ready = true;
    panel_update(false);
    CHECK(t_click(HOST_PANEL, "host.close") && !panel_find(HOST_PANEL));
    /* a failed :host keeps the form */
    stub_host = false;
    stub_host_ok = false;
    session_ui_host_open();
    panel_update(false);
    CHECK(t_click(HOST_PANEL, "host.ok") && stub_hosts == 2 && panel_part_rect(HOST_PANEL, "host.name", &r));
    panel_close_all();
    panel_flush();
    stub_host_ok = true;
}

static void test_join_dialog(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_host = stub_client = stub_joining = false;
    stub_join_ok = true;
    stub_joins = stub_leaves = 0;
    session_ui_join_open();
    panel_update(false);
    CHECK(panel_text_focused());
    CHECK(!panel_key(PANEL_KEY_ENTER) || stub_joins == 0); /* greyed out while empty */
    panel_run_on_top(t_type_text, "toh1-ABCD");
    panel_key(PANEL_KEY_TAB);
    panel_run_on_top(t_type_text, "Bob");
    panel_update(false);
    CHECK(t_click(JOIN_PANEL, "join.ok") && stub_joins == 1);
    CHECK(!strcmp(stub_join_code, "toh1-ABCD") && !strcmp(stub_join_name, "Bob"));
    panel_update(false);
    CHECK(panel_find(JOIN_PANEL)); /* joining */
    stub_joining = false; /* joined */
    stub_client = true;
    panel_update(false);
    CHECK(!panel_find(JOIN_PANEL));
    /* Cancel while joining stops it */
    stub_client = false;
    session_ui_join_open();
    panel_update(false);
    panel_run_on_top(t_type_text, "c");
    panel_key(PANEL_KEY_TAB);
    panel_run_on_top(t_type_text, "n");
    panel_update(false);
    t_click(JOIN_PANEL, "join.ok");
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && stub_leaves == 1 && !panel_find(JOIN_PANEL));
    panel_close_all();
    panel_flush();
    stub_client = stub_joining = false;
}
```

Call both from `main` (after `test_menu_file();`). `t_click` is B1's test helper.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: session_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/session_ui.h`**

```c
/* The Host and Join dialogs (modal panels, panel.h): the start screen and ☰ → Session open them. They run :host /
 * :join (session.h) and follow the session every frame. */
#ifndef TOH_SESSION_UI_H
#define TOH_SESSION_UI_H

#define HOST_PANEL "host"
#define JOIN_PANEL "join"

void session_ui_host_open(void);
void session_ui_join_open(void);

#endif
```

- [ ] **Step 4: Write `src/session_ui.c`**

```c
/* Host and Join dialogs (see session_ui.h). */
#include "session_ui.h"

#include "app.h"
#include "panel.h"
#include "session.h"
#include "start_ui.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
#define LBL(key, text) { .type = HUD_LABEL, .key = (key), .label = (text), .width = 100 }
#define GAP(key) { .type = HUD_LABEL, .key = (key), .width = 20 } /* flex and empty: pushes the buttons right */
#define BTN(key, text, acc) { .type = HUD_BUTTON, .key = (key), .accent = (acc), .label = (text), .width = 120 }

/* ---- Host ---- */

static const HudElement H_NAME[] = {
    LBL("host.l.name", "Your name"),
    { .type = HUD_TEXTFIELD, .key = "host.name", .accent = HUD_ACCENT_GOLD, .label = "Your name", .width = 230,
      .max_len = PLAYER_NAME_MAX - 1 },
};
static const HudElement H_HOW[] = {
    LBL("host.l.how", "Players join"), { .type = HUD_CHOICE, .key = "host.how", .accent = HUD_ACCENT_BLUE, .width = 230 },
};
static const HudElement H_HINT[] = { { .type = HUD_LABEL, .key = "host.hint", .width = 338, .lines = 2 } };
static const HudElement H_BUTTONS[] = {
    GAP("host.gap"), BTN("host.cancel", "Cancel", HUD_ACCENT_GREY), BTN("host.ok", "Host", HUD_ACCENT_GREEN),
};
static const HudRow H_FORM[] = { ROW(H_NAME), ROW(H_HOW), ROW(H_HINT), ROW(H_BUTTONS) };
static const HudElement H_STATUS[] = { { .type = HUD_LABEL, .key = "host.status", .width = 400, .lines = 7 } };
static const HudElement H_DONE[] = {
    GAP("host.gap2"), BTN("host.copy", "Copy code", HUD_ACCENT_BLUE), BTN("host.close", "Close", HUD_ACCENT_GREEN),
};
static const HudRow H_WAIT[] = { ROW(H_STATUS), ROW(H_DONE) };

static struct {
    char name[PLAYER_NAME_MAX];
    int how; /* 0 relay, 1 direct */
    bool waiting, focus;
} H = { "GM", 0, false, false };

static void host_publish(Panel *p) {
    if (!H.waiting) {
        static const char *const HOW[] = { "Relay", "Direct" };
        hud_set_textfield("host.name", H.name);
        hud_set_choice("host.how", HOW, NULL, 2, H.how);
        hud_set_label("host.hint", H.how == 0 ? "Players connect through the relay server; no router setup is needed."
                                              : "Players connect straight to this computer; the game tries to open "
                                                "the router port.");
        hud_set_button("host.cancel", "Cancel", true, NULL);
        hud_set_button("host.ok", "Host", H.name[0] != '\0', "Enter your name");
        if (H.focus) {
            hud_focus("host.name");
            H.focus = false;
        }
        return;
    }
    char code[JOINCODE_MAX_LEN], text[HUD_LABEL_MAX];
    bool have = session_join_code(code, sizeof(code));
    if (!session_is_host()) snprintf(text, sizeof(text), "Not hosting any more; see the messages.");
    else if (!have) snprintf(text, sizeof(text), "Connecting…");
    else snprintf(text, sizeof(text), "Players join with this code (it is in your clipboard):\n%s", code);
    hud_set_label("host.status", text);
    hud_set_button("host.copy", "Copy code", have, "No code yet");
    hud_set_button("host.close", "Close", true, NULL);
}

static void host_event(Panel *p, const HudEvent *ev) {
    if (ev->type == HUD_EV_TEXT && !strcmp(ev->key, "host.name")) {
        snprintf(H.name, sizeof(H.name), "%s", ev->text);
    } else if (ev->type == HUD_EV_CHOICE && !strcmp(ev->key, "host.how")) {
        H.how = ev->value;
    } else if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "host.ok")) {
        session_cmd_host(H.name, H.how == 1);
        if (session_is_host()) { /* started; it logged why if not */
            H.waiting = true;
            panel_set_rows(p, H_WAIT, 2);
        }
    } else if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "host.copy")) {
        char code[JOINCODE_MAX_LEN];
        if (session_join_code(code, sizeof(code))) {
            SDL_SetClipboardText(code);
            console_log("Join code copied to the clipboard");
        }
    } else if (ev->type == HUD_EV_BUTTON && (!strcmp(ev->key, "host.close") || !strcmp(ev->key, "host.cancel"))) {
        bool done = H.waiting;
        panel_close(p);
        if (done) start_ui_close();
    }
}

void session_ui_host_open(void) {
    H.waiting = false;
    H.focus = true;
    PanelDef def = { .id = HOST_PANEL, .rows = H_FORM, .nrows = 4, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Host a table", .closable = true, .defaultKey = "host.ok", .cancelKey = "host.cancel",
                     .publish = host_publish, .on_event = host_event };
    panel_open(&def);
}

/* ---- Join ---- */

static const HudElement J_CODE[] = {
    LBL("join.l.code", "Join code"),
    { .type = HUD_TEXTFIELD, .key = "join.code", .accent = HUD_ACCENT_GOLD, .label = "toh1-…", .width = 300,
      .max_len = JOINCODE_MAX_LEN - 1 },
};
static const HudElement J_NAME[] = {
    LBL("join.l.name", "Your name"),
    { .type = HUD_TEXTFIELD, .key = "join.name", .accent = HUD_ACCENT_GOLD, .label = "Your name", .width = 300,
      .max_len = PLAYER_NAME_MAX - 1 },
};
static const HudElement J_STATUS[] = { { .type = HUD_LABEL, .key = "join.status", .width = 408, .lines = 2 } };
static const HudElement J_BUTTONS[] = {
    GAP("join.gap"), BTN("join.cancel", "Cancel", HUD_ACCENT_GREY), BTN("join.ok", "Join", HUD_ACCENT_GREEN),
};
static const HudRow J_ROWS[] = { ROW(J_CODE), ROW(J_NAME), ROW(J_STATUS), ROW(J_BUTTONS) };

static struct {
    char code[JOINCODE_MAX_LEN], name[PLAYER_NAME_MAX];
    bool joining, failed, focus;
} J;

static void join_publish(Panel *p) {
    if (J.joining && session_is_client() && session_ready(0)) { /* joined */
        J.joining = false;
        panel_close(p);
        start_ui_close();
        return;
    }
    if (J.joining && !session_is_client()) { /* the session ended: it logged why */
        J.joining = false;
        J.failed = true;
    }
    hud_set_textfield("join.code", J.code);
    hud_set_textfield("join.name", J.name);
    hud_set_label("join.status", J.joining  ? "Joining…"
                                 : J.failed ? "Could not join; see the messages."
                                            : "The GM gives you the code (it starts with toh1-).");
    hud_set_button("join.cancel", "Cancel", true, NULL);
    bool ready = !J.joining && J.code[0] && J.name[0];
    hud_set_button("join.ok", "Join", ready, J.joining ? "Joining…" : "Enter the code and your name");
    if (J.focus) {
        hud_focus("join.code");
        J.focus = false;
    }
}

static void join_event(Panel *p, const HudEvent *ev) {
    if (ev->type == HUD_EV_TEXT && !strcmp(ev->key, "join.code")) {
        snprintf(J.code, sizeof(J.code), "%s", ev->text);
    } else if (ev->type == HUD_EV_TEXT && !strcmp(ev->key, "join.name")) {
        snprintf(J.name, sizeof(J.name), "%s", ev->text);
    } else if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "join.ok")) {
        session_cmd_join(J.code, J.name);
        J.joining = session_is_client();
        J.failed = !J.joining;
    } else if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "join.cancel")) {
        if (J.joining && session_is_client()) session_cmd_leave(); /* stop joining */
        J.joining = false;
        panel_close(p);
    }
}

void session_ui_join_open(void) {
    J.joining = J.failed = false;
    J.focus = true;
    PanelDef def = { .id = JOIN_PANEL, .rows = J_ROWS, .nrows = 4, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Join a table", .closable = true, .defaultKey = "join.ok", .cancelKey = "join.cancel",
                     .publish = join_publish, .on_event = join_event };
    panel_open(&def);
}
```

`JOINCODE_MAX_LEN` is in `netmsg.h`: add `#include "netmsg.h"` if `session.h` doesn't bring it in. The text fields
keep the typed text in `J` and `H` through the TEXT events, and publishing gives it back to the field each frame.
Closing and reopening the dialog keeps what was typed, so a second try needs no retyping.

Add `src/session_ui.c` and `src/start_ui.c` (Task 3) to `CORE_SRC`. Task 3 writes `start_ui.c`, so do Task 3's
Steps 3 and 4 before running the tests.

### Task 3: The start screen

**Files:**
- Create: `src/start_ui.h`, `src/start_ui.c`
- Modify: `src/main.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "start_ui.h"` and:

```c
static void test_start_screen(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_host = stub_client = stub_joining = false;
    stub_loads = 0;
    start_ui_open();
    CHECK(panel_find(START_PANEL) && panel_any_modal());
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(START_PANEL, "start.quit", &r)); /* no Quit: :q */
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(START_PANEL)); /* Esc = Play */
    start_ui_open();
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.host") && panel_find(HOST_PANEL) && panel_find(START_PANEL));
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(HOST_PANEL) && panel_find(START_PANEL)); /* back to it */
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.load") && !panel_find(START_PANEL) && stub_loads == 1);
    start_ui_open();
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.play") && !panel_find(START_PANEL));
    panel_flush();
}
```

Call it from `main`, after `test_join_dialog();`. (`stub_loads` is B2's.)

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: start_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/start_ui.h`**

```c
/* The start screen: a modal panel (panel.h) shown at launch with Play, Host a table…, Join a table… and Load a
 * table…. There is no Quit button: :q in the console quits, as always. */
#ifndef TOH_START_UI_H
#define TOH_START_UI_H

#define START_PANEL "start"

void start_ui_open(void);
void start_ui_close(void);

#endif
```

- [ ] **Step 4: Write `src/start_ui.c`**

```c
/* The start screen (see start_ui.h). */
#include "start_ui.h"

#include "app.h"
#include "panel.h"
#include "session_ui.h"

#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
#define BIG(key, text, acc) { .type = HUD_BUTTON, .key = (key), .accent = (acc), .label = (text), .width = 300 }

static const HudElement INTRO[] = { { .type = HUD_LABEL, .key = "start.intro", .width = 300, .lines = 4 } };
static const HudElement PLAY[] = { BIG("start.play", "Play", HUD_ACCENT_GREEN) };
static const HudElement HOST[] = { BIG("start.host", "Host a table…", HUD_ACCENT_BLUE) };
static const HudElement JOIN[] = { BIG("start.join", "Join a table…", HUD_ACCENT_BLUE) };
static const HudElement LOAD[] = { BIG("start.load", "Load a table…", HUD_ACCENT_GREY) };
static const HudRow ROWS[] = { ROW(INTRO), ROW(PLAY), ROW(HOST), ROW(JOIN), ROW(LOAD) };

static void publish(Panel *p) {
    hud_set_label("start.intro", "Play on this computer, host a table for your players, or join someone's table. "
                                 "To quit, type :q in the console.");
    hud_set_button("start.play", "Play", true, NULL);
    hud_set_button("start.host", "Host a table…", true, NULL);
    hud_set_button("start.join", "Join a table…", true, NULL);
    hud_set_button("start.load", "Load a table…", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(ev->key, "start.play")) {
        panel_close(p);
    } else if (!strcmp(ev->key, "start.host")) {
        session_ui_host_open();
    } else if (!strcmp(ev->key, "start.join")) {
        session_ui_join_open();
    } else if (!strcmp(ev->key, "start.load")) {
        panel_close(p);
        load_command(NULL, false); /* a fresh table has no unsaved changes */
    }
}

void start_ui_open(void) {
    PanelDef def = { .id = START_PANEL, .rows = ROWS, .nrows = 5, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Tales of Honor", .defaultKey = "start.play", .cancelKey = "start.play",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}

void start_ui_close(void) { panel_close_id(START_PANEL); }
```

- [ ] **Step 5: Run the unit tests**

Run: `make test`
Expected: PASS (`test_host_dialog`, `test_join_dialog`, `test_start_screen`).

- [ ] **Step 6: Open it at launch**

`src/main.c`: add `#include "start_ui.h"`. In the argument loop add
`else if (!strcmp(argv[i], "--start-screen")) start_screen = true;` with `bool start_screen = false;` declared next to
`width`/`height`. Extend the usage line and the comment at the top:
`usage: %s [--exec <line>]... [--auto-file <png>] [--size WxH] [--port N] [--start-screen]` and
` * --start-screen shows the start screen also when a script runs (without one it always shows).`
After `session_init();`:

```c
    if (nscript == 0 || start_screen) start_ui_open(); /* scripts start on the map unless they ask for it */
```

- [ ] **Step 7: Build and run every e2e test**

Run: `make && make e2e`
Expected: all OK. They all use `--exec`, so they start on the map as before.

### Task 4: ☰ → Session

**Files:**
- Modify: `src/menu_ui.c`

- [ ] **Step 1: Add the group**

`src/menu_ui.c`: add `#include "session_ui.h"`, then above `/* ---- View ---- */`:

```c
/* ---- Session ---- */

static const char *host_why_not(void) {
    return session_is_host() ? "You are already hosting" : session_is_client() ? "Leave the table first (:leave)" : NULL;
}
static const char *join_why_not(void) {
    return session_is_host() ? "Stop hosting first (:unhost)" : session_is_client() ? "You are already at a table" : NULL;
}

static const MenuItem SESSION_ITEMS[] = {
    { "menu.session.host", "Host a table…", NULL, session_ui_host_open, host_why_not },
    { "menu.session.join", "Join a table…", NULL, session_ui_join_open, join_why_not },
};
```

In `GROUPS`, after the File line: `{ "menu.session", "Session >", SESSION_ITEMS, N(SESSION_ITEMS), NULL },`.

- [ ] **Step 2: Extend the menu test**

At the end of `test_menu_file` (B2), before `menu_ui_close();`:

```c
    stub_host = stub_client = false;
    open_group("menu.session");
    CHECK(t_click(MENU_SUB_PANEL, "menu.session.join") && panel_find(JOIN_PANEL));
    panel_close_all();
    stub_host = true; /* greyed out while hosting */
    open_group("menu.session");
    t_click(MENU_SUB_PANEL, "menu.session.host");
    CHECK(!panel_find(HOST_PANEL));
    stub_host = false;
```

Run: `make test`
Expected: PASS.

### Task 5: e2e and guides, then commit

**Files:**
- Create: `tests/e2e_start.sh`
- Modify: `Makefile`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: Write `tests/e2e_start.sh`** (`chmod +x`)

```bash
#!/usr/bin/env bash
# End-to-end check of the start screen and the Host / Join dialogs: Play closes the start screen; the GM hosts
# through the Host dialog (direct, on localhost), a player joins through the Join dialog, and their start screen
# closes once joined. Opens two windows (needs Wayland or X11).
# Usage: tests/e2e_start.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS= TOH_RELAY= TOH_NO_PORTMAP=1

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
port=${TOH_TEST_PORT:-41297}

# 1. Play closes the start screen
timeout 60 ./toh --size 600x400 --start-screen --exec "@wait 2" --exec "@panelrect start start.play $out/play.txt" \
    --exec "@clickpanel start start.play" --exec "@wait 2" --exec "@panelrect start panel $out/after.txt" \
    --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $?"
[ -s "$out/play.txt" ] || fail "no start screen"
[ ! -s "$out/after.txt" ] || fail "Play did not close the start screen"

# 2. host through the dialog (the relay is off, so it hosts directly), join through the other dialog
TOH_JOINCODE_FILE="$out/code" timeout 90 ./toh --size 600x400 --port "$port" --start-screen \
    --exec "@wait 2" --exec "@clickpanel start start.host" --exec "@wait 2" --exec "@clickpanel host host.ok" \
    --exec "@waitfile $out/code" --exec "@wait 5" --exec "@panelrect host host.copy $out/copy.txt" \
    --exec "@waitnet 1" --exec "@touch $out/host-saw" --exec "@waitfile $out/client-done" --exec "@quit" \
    >> "$out/host.log" 2>&1 &
host=$!
for _ in $(seq 200); do [ -s "$out/code" ] && break; sleep 0.1; done
[ -s "$out/code" ] || fail "the Host dialog did not host (see $out/host.log)"
code=$(head -n1 "$out/code")
timeout 90 ./toh --size 600x400 --start-screen \
    --exec "@wait 2" --exec "@clickpanel start start.join" --exec "@wait 2" \
    --exec "@clickpanel join join.code" --exec "@type $code" --exec "@clickpanel join join.name" --exec "@type Bob" \
    --exec "@wait 2" --exec "@clickpanel join join.ok" --exec "@waitnet 0" --exec "@waitfile $out/host-saw" \
    --exec "@wait 10" --exec "@panelrect start panel $out/client-start.txt" \
    --exec "@panelrect join panel $out/client-join.txt" --exec "@touch $out/client-done" --exec "@quit" \
    >> "$out/client.log" 2>&1 || fail "the client exited with status $? (see $out/client.log)"
wait "$host" || fail "the host exited with status $? (see $out/host.log)"
[ -s "$out/copy.txt" ] || fail "the Host dialog did not show the code"
[ ! -s "$out/client-start.txt" ] && [ ! -s "$out/client-join.txt" ] || fail "the dialogs stayed open after joining"

echo "e2e start: OK"
```

Add `./tests/e2e_start.sh` to the `e2e` target, after `./tests/e2e_menu.sh`.

Run: `make && ./tests/e2e_start.sh && make e2e`
Expected: `e2e start: OK`, all others OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`:
- Section 13, before the table:

```markdown
**The start screen.** The game opens on a start screen: **Play** (or Enter / Esc) goes to the map, **Host a table…**
and **Join a table…** open the dialogs below, **Load a table…** opens the load dialog. There is no Quit button:
type `:q` in the console (`:` opens it). Scripts (`--exec`) start on the map unless `--start-screen` is given.

**The Host dialog** (start screen, or ☰ → Session → Host a table…): your name (default `GM`), **Players join**:
**Relay** (through the relay server, no router setup) or **Direct** (`--direct`: straight to this computer), then
**Host** (Enter). While it connects it says "Connecting…", then shows the join code (also copied to the clipboard)
with **Copy code** and **Close**. If hosting fails, the form stays and the messages say why. Host is greyed out
without a name; ☰ → Session → Host is greyed out while you host ("You are already hosting") or are at a table.
```

- Section 18: add `[--start-screen]` to the usage line, and the row
  `| `--start-screen` | Show the start screen also when a script runs (without `--exec` it always shows) |`.
- Section 16's ☰ table: add `| Session | Host a table… / Join a table… | `:host` / `:join` (dialogs, section 13) |`.

`playercontrols.md`, section 1 (Join the table): before the `:join` block, add:

```markdown
At the start screen click **Join a table…** (later: ☰ → Session → Join a table…). Paste the code the GM gave you
into **Join code** (Ctrl + V; it starts with `toh1-`), type **Your name** (up to 24 characters, no spaces), and click
**Join** (or press Enter). The dialog closes once you have joined. If it can't join, it says so and you can try
again; Cancel stops joining.

Or type it in the console:
```

`README.md`: in the Controls table add
`| Start screen | Play, Host a table… (name, relay or direct, then the join code), Join a table… (code and name), Load a table…; quit with :q |`;
in "Playing together", add one sentence: `The start screen's Host a table… and Join a table… (also ☰ → Session) do
the same as :host and :join without typing.`

- [ ] **Step 3: Commit**

```bash
git add src/session.h src/session.c src/session_ui.h src/session_ui.c src/start_ui.h src/start_ui.c src/menu_ui.c \
        src/main.c Makefile tests/core_stubs.c tests/core_test.c tests/e2e_start.sh gmcontrols.md playercontrols.md \
        README.md
git commit -m "Start screen; Host and Join dialogs (also ☰ → Session)"
```

Test mode: no new requirement.
