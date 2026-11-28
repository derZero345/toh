# C1 Session Status, Stop Hosting, Leave Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** While hosting or at a table, a small status chip in the top right corner shows the session state ("Hosting
· 3 players", "At the table as Bob"). It opens a short menu with **Show the join code**, **Stop hosting…** and
**Leave the table…**, which are also in ☰ → Session. The Join dialog says why a join failed, and the Host dialog
shows the router result for direct hosting.

**Architecture:**
- `session.c` keeps two texts the dialogs show:
  - why the last join or session ended (`session_end_reason`);
  - the direct-hosting note (`session_host_note`).
  It also counts the players (`session_player_count`).
- A game-side module `src/session_chip.c` is a non-modal A1 panel holding one button, plus a popup with the session
  entries.
- B3's Host dialog can reopen on its code, and the question card (A4) moves below the chip.

**Tech Stack:** C11, A1 panels and dialogs, B1 menu, B3 dialogs, core tests, e2e (two processes).

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (C1). Needs A1–A4 and B1–B3.

---

## Behaviour

- **Chip:**
  - In the top right corner of the window, while hosting, joining or at a table. It reads:
    - `Hosting · connecting…` until players can join;
    - `Hosting · no players`, `Hosting · 1 player`, `Hosting · 3 players`;
    - `Joining…`;
    - `At the table as Bob · 3 players`.
  - A click opens a menu under it:
    - **Show the join code** (GM): the Host dialog with the code and Copy;
    - **Stop hosting…** (GM) or **Leave the table…** (player).
- **Stop hosting…** asks "Stop hosting? Everyone leaves the table; they keep a copy of it." (**Cancel** / **Stop
  hosting**), then does `:unhost`.
- **Leave the table…** asks "Leave the table? Your table becomes an unsaved copy of the GM's." (**Cancel** /
  **Leave**), then does `:leave`.
- **☰ → Session** gets the same three entries below Host and Join. Each is greyed out when it can't be used:
  - "You are not hosting" (Show the join code, Stop hosting);
  - "No join code yet" (Show the join code while connecting);
  - "You are not at a table" (Leave the table).
- **Join dialog:** a failed join says why, e.g. "Could not join: The host runs a different version of ToH." or
  "Could not join: No game with this join code is hosted right now. Ask the GM for a new one." These are the same
  texts as in the log.
- **Host dialog (direct hosting):** under the code it shows the router result as the log does, e.g. "Hosting on
  port 41234. Router port opened via UPnP." or "The router did not open the port (no answer). Forward TCP 41234 to
  this computer by hand, or use a VPN such as Tailscale."
- **Question card:** opens under the chip while the chip is shown.

## File structure

| File | Change |
|---|---|
| `src/session.h`, `src/session.c` | `session_end_reason`, `session_host_note`, `session_player_count` |
| `src/session_chip.h`, `src/session_chip.c` | new: the chip, its menu, the confirm dialogs |
| `src/session_ui.h`, `src/session_ui.c` | `session_ui_host_show_code`; join error and host note texts |
| `src/question_ui.c` | the card opens under the chip |
| `src/menu_ui.c` | Session: Show the join code, Stop hosting…, Leave the table… |
| `src/graphics.c` | `session_chip_update()` before the panels |
| `Makefile` | `src/session_chip.c` in `CORE_SRC` |
| `tests/core_stubs.c` | `session_end_reason`, `session_host_note`, `session_player_count`, `session_cmd_unhost` |
| `tests/core_test.c` | `test_session_chip` |
| `tests/e2e_start.sh` | the chip on both sides; the player leaves through it |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | chip, stop hosting, leave |

### Task 1: What the session tells the dialogs

**Files:**
- Modify: `src/session.h`, `src/session.c`

- [ ] **Step 1: Declare**

`src/session.h`, after `session_join_code` (B3):

```c
/* Why the last join or session ended on this side ("" = it didn't, or it was :leave); for the Join dialog. */
const char *session_end_reason(void);
/* Host, direct: the port and router result that the log showed when players could first join ("" = none, e.g.
 * through the relay); lines separated by '\n'. */
const char *session_host_note(void);
/* Players at the table, not counting the GM (a client counts itself). 0 offline. */
int session_player_count(void);
```

- [ ] **Step 2: The end reason**

`src/session.c`: in the `S` struct after `bool rejoined;` add `char endReason[192];`, and after `char relay[...]`
add `char hostNote[512];`.

Add above `end_client`:

```c
static void end_client(void);

/* The session ends on our side for this reason: the log says it and the Join dialog shows it. */
static void client_end(const char *why) {
    console_log("%s", why);
    snprintf(S.endReason, sizeof(S.endReason), "%s", why);
    end_client();
}
```

and the three getters after `session_my_name`:

```c
const char *session_end_reason(void) { return S.endReason; }
const char *session_host_note(void) { return S.role == ROLE_HOST ? S.hostNote : ""; }

int session_player_count(void) {
    int n = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) /* a client's list has the GM somewhere in it: the role check skips it */
        if (S.players[i].used && S.players[i].welcomed && !S.players[i].leaving &&
            S.players[i].role != NET_ROLE_GM)
            n++;
    return n;
}
```

On the host, `S.players[0]` is the GM; on a client, `NM_SESSION` fills the list from index 0 in the host's order,
with the GM anywhere in it. So the loop starts at 0 and skips the GM by its role.

Replace each "log, then end" pair on the client side with `client_end`:
- `NM_REJECT`: `console_log("%s", msg); end_client();` → `client_end(msg);`
- `NM_CLOSE`: the two-line `console_log(...)` plus `end_client();` →
  `client_end(m->reason == NET_CLOSE_KICKED ? "You were removed from the table by the GM." : "The GM closed the session.");`
- `client_event`, `NET_EV_CLOSED`: turn the `if / else if` chain of `console_log` calls into picking a text, then
  one `client_end`:

```c
    case NET_EV_CLOSED: {
        char why[160];
        if (S.role == ROLE_CLIENT) snprintf(why, sizeof(why), "Connection to the host lost.");
        else if (ev->end == NET_END_UNREACHABLE && S.code.relay)
            snprintf(why, sizeof(why), "Could not reach the relay %s.", S.relay);
        else if (ev->end == NET_END_UNREACHABLE)
            snprintf(why, sizeof(why), "Could not reach the host. Is the GM still hosting and the port open?");
        else if (ev->end == NET_END_NO_ROOM)
            snprintf(why, sizeof(why), "No game with this join code is hosted right now. Ask the GM for a new one.");
        else if (ev->end == NET_END_RELAY_FULL) snprintf(why, sizeof(why), "The relay is full. Try again later.");
        else if (ev->end == NET_END_TIMEOUT) snprintf(why, sizeof(why), "The host did not answer.");
        else if (ev->end == NET_END_VERSION)
            snprintf(why, sizeof(why), "The relay speaks a different version. Update the game or the relay.");
        else if (S.code.relay) snprintf(why, sizeof(why), "The relay closed the connection. Try again.");
        else snprintf(why, sizeof(why), "The host rejected the join code. Ask the GM for a new one.");
        client_end(why);
        break;
    }
```

`session_cmd_join`: right after the role check, `S.endReason[0] = '\0';`. Its own early failures ("That is not a
valid join code.", the relay messages, `name_ok`, "Could not start the network") also fill it. In
`session_cmd_join`, replace each early `console_log(...); return;` with `join_fail(...); return;`, using:

```c
/* A join that doesn't start: logged, and the Join dialog shows it. */
static void join_fail(const char *why) {
    console_log("%s", why);
    snprintf(S.endReason, sizeof(S.endReason), "%s", why);
}
```

For the relay address check, keep `relay_addr_ok()` and after it fails copy the logged line: set
`snprintf(S.endReason, sizeof(S.endReason), "The relay address \"%s\" is not valid; set TOH_RELAY=host:port.", S.relay);`.
For `name_ok`, set `"Names are 1-24 characters without spaces"`.

`session_cmd_leave` keeps `endReason` empty (a chosen leave is no failure): after `end_client();` add
`S.endReason[0] = '\0';`.

- [ ] **Step 3: The host note**

`finish_hosting` logs the port and router lines. Give it a helper that also collects them:

```c
/* finish_hosting's lines: logged, and kept for the Host dialog. */
static void host_note(const char *fmt, ...) {
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    console_log("%s", line);
    size_t n = strlen(S.hostNote);
    snprintf(S.hostNote + n, sizeof(S.hostNote) - n, "%s%s", n ? "\n" : "", line);
}
```

(`#include <stdarg.h>` if missing.) In `finish_hosting`, set `S.hostNote[0] = '\0';` first, then turn every
`console_log(` in it into `host_note(` except the last line `console_log("Join code: %s", code);`. Also turn the
" Join code copied to clipboard." endings into " The join code is in your clipboard.", so the note reads well in
the dialog. Keep the log's meaning; no e2e script greps for these lines. `end_host` clears it: `S.hostNote[0] = '\0';`.

- [ ] **Step 4: Build and run the network tests**

Run: `make && make test && ./tests/e2e_net.sh && TOH_E2E_RELAY=1 ./tests/e2e_net.sh`
Expected: PASS (the log texts the scripts grep for are unchanged, apart from the grep you updated).

### Task 2: The chip

**Files:**
- Create: `src/session_chip.h`, `src/session_chip.c`
- Modify: `src/session_ui.h`, `src/session_ui.c`, `src/question_ui.c`, `src/menu_ui.c`, `src/graphics.c`,
  `Makefile`, `tests/core_stubs.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_stubs.c`, at the end:

```c
/* session.c's status for the chip (session_chip.c) */
int stub_player_count, stub_unhosts;
char stub_end_reason[192], stub_host_note[512];
const char *session_end_reason(void) { return stub_end_reason; }
const char *session_host_note(void) { return stub_host_note; }
int session_player_count(void) { return stub_player_count; }
void session_cmd_unhost(void) {
    stub_unhosts++;
    stub_host = false;
}
```

`tests/core_test.c`: add `#include "session_chip.h"`, the externs
`extern int stub_player_count, stub_unhosts; extern char stub_end_reason[192], stub_host_note[512];`, and:

```c
/* ---- the session chip (C1) ---- */

static void test_session_chip(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    char t[HUD_TEXT_MAX];
    stub_host = stub_client = stub_joining = false;
    CHECK(!session_chip_text(t, sizeof(t)));
    session_chip_update();
    CHECK(!panel_find(SESSION_CHIP_PANEL));
    stub_host = true;
    stub_code_ready = false;
    CHECK(session_chip_text(t, sizeof(t)) && !strcmp(t, "Hosting · connecting…"));
    stub_code_ready = true;
    stub_player_count = 0;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Hosting · no players"));
    stub_player_count = 1;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Hosting · 1 player"));
    stub_player_count = 3;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Hosting · 3 players"));
    session_chip_update();
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(SESSION_CHIP_PANEL, "panel", &r) && r.x + r.w > 760 && r.y < 20); /* top right */
    /* the chip's menu: Stop hosting asks first */
    CHECK(t_click(SESSION_CHIP_PANEL, "chip.btn") && panel_find(SESSION_CHIP_MENU));
    panel_update(false);
    CHECK(t_click(SESSION_CHIP_MENU, "chip.stop") && dialog_is_open() && stub_unhosts == 0);
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_unhosts == 1 && !stub_host);
    session_chip_update(); /* not hosting any more: the chip goes */
    CHECK(!panel_find(SESSION_CHIP_PANEL));
    /* a player */
    stub_client = true;
    stub_player_count = 2;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "At the table as alice · 2 players"));
    stub_client = false;
    stub_joining = true; /* session_is_client, but not ready */
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Joining…"));
    session_chip_update();
    panel_update(false);
    t_click(SESSION_CHIP_PANEL, "chip.btn");
    panel_update(false);
    CHECK(t_click(SESSION_CHIP_MENU, "chip.leave") && dialog_is_open());
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_leaves >= 1 && !stub_joining);
    session_chip_update();
    panel_close_all();
    panel_flush();
    stub_player_count = 0;
}
```

Call it from `main`, after `test_join_dialog();`. The B3 stub `session_ready(n)` returns `stub_client || …`, so a
joining stub (`stub_joining`, not `stub_client`) is "not ready" here: that is what `Joining…` needs.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: session_chip.h: No such file or directory`.

- [ ] **Step 3: Write `src/session_chip.h`**

```c
/* The session chip: a small button in the top right corner while hosting or at a table ("Hosting · 3 players"),
 * a panel (panel.h). A click opens its menu: Show the join code, Stop hosting… / Leave the table…. */
#ifndef TOH_SESSION_CHIP_H
#define TOH_SESSION_CHIP_H

#include <stdbool.h>
#include <stddef.h>

#define SESSION_CHIP_PANEL "session.chip"
#define SESSION_CHIP_MENU "session.chip.menu"

/* Once per frame before panel_update: opens the chip while there is a session, closes it when there is none. */
void session_chip_update(void);
/* The chip's text; false without a session. */
bool session_chip_text(char *out, size_t cap);
/* Stop hosting / leave, after asking (also ☰ → Session). */
void session_chip_stop_hosting(void);
void session_chip_leave(void);
/* The chip's bottom edge, or 0 while it isn't shown (the question card opens below it). */
float session_chip_bottom(void);

#endif
```

- [ ] **Step 4: Write `src/session_chip.c`**

```c
/* The session chip (see session_chip.h). */
#include "session_chip.h"

#include "app.h"
#include "dialog.h"
#include "panel.h"
#include "session.h"
#include "session_ui.h"

#include <stdio.h>
#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

bool session_chip_text(char *out, size_t cap) {
    char code[JOINCODE_MAX_LEN];
    int n = session_player_count();
    char players[32];
    if (n == 0) snprintf(players, sizeof(players), "no players");
    else snprintf(players, sizeof(players), "%d player%s", n, n == 1 ? "" : "s");
    if (session_is_host()) {
        if (!session_join_code(code, sizeof(code))) snprintf(out, cap, "Hosting · connecting…");
        else snprintf(out, cap, "Hosting · %s", players);
        return true;
    }
    if (!session_is_client()) return false;
    if (!session_ready(0)) snprintf(out, cap, "Joining…");
    else snprintf(out, cap, "At the table as %s · %s", session_my_name(), players);
    return true;
}

/* ---- the confirmations ---- */

static void stop_confirmed(bool ok, void *ctx) {
    if (ok) session_cmd_unhost();
}
void session_chip_stop_hosting(void) {
    dialog_confirm("Stop hosting", "Stop hosting? Everyone leaves the table; they keep a copy of it.",
                   "Stop hosting", "Cancel", stop_confirmed, NULL);
}

static void leave_confirmed(bool ok, void *ctx) {
    if (ok) session_cmd_leave();
}
void session_chip_leave(void) {
    dialog_confirm("Leave the table", "Leave the table? Your table becomes an unsaved copy of the GM's.", "Leave",
                   "Cancel", leave_confirmed, NULL);
}

/* ---- the menu under the chip ---- */

static const HudElement M_CODE[] = {
    { .type = HUD_BUTTON, .key = "chip.code", .accent = HUD_ACCENT_BLUE, .label = "Show the join code", .width = 200 },
};
static const HudElement M_STOP[] = {
    { .type = HUD_BUTTON, .key = "chip.stop", .accent = HUD_ACCENT_RED, .label = "Stop hosting…", .width = 200 },
};
static const HudElement M_LEAVE[] = {
    { .type = HUD_BUTTON, .key = "chip.leave", .accent = HUD_ACCENT_RED, .label = "Leave the table…", .width = 200 },
};
static const HudRow HOST_MENU[] = { ROW(M_CODE), ROW(M_STOP) };
static const HudRow CLIENT_MENU[] = { ROW(M_LEAVE) };

static void menu_publish(Panel *p) {
    char code[JOINCODE_MAX_LEN];
    hud_set_button("chip.code", "Show the join code", session_join_code(code, sizeof(code)), "No join code yet");
    hud_set_button("chip.stop", "Stop hosting…", true, NULL);
    hud_set_button("chip.leave", "Leave the table…", true, NULL);
}

static void menu_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    panel_close(p);
    if (!strcmp(ev->key, "chip.code")) session_ui_host_show_code();
    else if (!strcmp(ev->key, "chip.stop")) session_chip_stop_hosting();
    else if (!strcmp(ev->key, "chip.leave")) session_chip_leave();
}

static void open_menu(void) {
    HudRect chip;
    if (!panel_part_rect(SESSION_CHIP_PANEL, "panel", &chip)) return;
    bool host = session_is_host();
    PanelDef def = { .id = SESSION_CHIP_MENU, .rows = host ? HOST_MENU : CLIENT_MENU, .nrows = host ? 2 : 1,
                     .place = HUD_PLACE_AT, .x = chip.x + chip.w, .y = chip.y + chip.h + 4, /* kept inside */
                     .closeOnOutside = true, .publish = menu_publish, .on_event = menu_event };
    panel_open(&def);
}

/* ---- the chip ---- */

static const HudElement CHIP[] = {
    { .type = HUD_BUTTON, .key = "chip.btn", .accent = HUD_ACCENT_GREY, .label = "", .width = 260 },
};
static const HudRow CHIP_ROWS[] = { ROW(CHIP) };

static void chip_publish(Panel *p) {
    char t[HUD_TEXT_MAX];
    if (!session_chip_text(t, sizeof(t))) t[0] = '\0';
    hud_set_button("chip.btn", t, true, NULL);
}

static void chip_event(Panel *p, const HudEvent *ev) {
    if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "chip.btn")) {
        if (panel_find(SESSION_CHIP_MENU)) panel_close_id(SESSION_CHIP_MENU);
        else open_menu();
    }
}

static const PanelDef CHIP_DEF = {
    .id = SESSION_CHIP_PANEL, .rows = CHIP_ROWS, .nrows = 1, .place = HUD_PLACE_AT, .x = 100000, .y = 0,
    .publish = chip_publish, .on_event = chip_event,
};

void session_chip_update(void) {
    char t[HUD_TEXT_MAX];
    bool shown = session_chip_text(t, sizeof(t));
    Panel *p = panel_find(SESSION_CHIP_PANEL);
    if (shown && !p) panel_open(&CHIP_DEF);
    else if (!shown && p) {
        panel_close(p);
        panel_close_id(SESSION_CHIP_MENU);
    }
}

float session_chip_bottom(void) {
    HudRect r;
    return panel_part_rect(SESSION_CHIP_PANEL, "panel", &r) ? r.y + r.h : 0;
}
```

The chip's panel has no tab and isn't modal. Its button is 260 wide at scale 1, which fits the longest text with a
24-byte name. A second click on the chip while its menu is open reopens the menu: the popup closes on the press, and
the chip's event comes on the release, when the menu is already gone. A click anywhere else closes it.

Add `src/session_chip.c` to `CORE_SRC`.

- [ ] **Step 5: The Host dialog on its code; the texts in both dialogs**

`src/session_ui.h`: add
`void session_ui_host_show_code(void); /* the Host dialog showing our join code (while hosting) */`.

`src/session_ui.c`:
- Add after `session_ui_host_open`:

```c
void session_ui_host_show_code(void) {
    if (!session_is_host()) return;
    session_ui_host_open();
    Panel *p = panel_find(HOST_PANEL);
    if (!p) return;
    H.waiting = true;
    panel_set_rows(p, H_WAIT, 2);
}
```

- In `host_publish`, the code branch becomes:

```c
    else {
        const char *note = session_host_note();
        snprintf(text, sizeof(text), "Players join with this code (it is in your clipboard):\n%s%s%s", code,
                 note[0] ? "\n" : "", note);
    }
```

  `H_STATUS` already allows 7 lines.
- In `join_publish`, the failed text becomes the reason:

```c
    char failed[HUD_LABEL_MAX];
    snprintf(failed, sizeof(failed), "Could not join: %s",
             session_end_reason()[0] ? session_end_reason() : "see the messages.");
    hud_set_label("join.status", J.joining ? "Joining…" : J.failed ? failed : "The GM gives you the code (it starts with toh1-).");
```

  and change `J_STATUS`'s `.lines = 2` to `.lines = 3`.
- In `test_join_dialog` (B3), after the first `session_ui_join_open();` add a failing join:

```c
    stub_join_ok = false;
    snprintf(stub_end_reason, sizeof(stub_end_reason), "That is not a valid join code.");
```

  Then type, click Join, `panel_update(false);`, check that the dialog is still open, and set
  `stub_join_ok = true; stub_end_reason[0] = '\0';` before the successful join that follows. The label's text
  can't be read back through the panel API: this checks the path, not the string.

- [ ] **Step 6: The question card below the chip; the per-frame update**

`src/question_ui.c`: add `#include "session_chip.h"`. In `question_ui_update`, open a copy with the chip's bottom:

```c
    if (asked && !p) {
        PanelDef def = CARD;
        def.y = session_chip_bottom() + (session_chip_bottom() > 0 ? 4 : 0);
        panel_open(&def);
    }
```

`src/graphics.c`, `draw_panels`: add `#include "session_chip.h"` and call `session_chip_update();` before
`question_ui_update();`.

- [ ] **Step 7: ☰ → Session**

`src/menu_ui.c`: add `#include "session_chip.h"` and, in `/* ---- Session ---- */`:

```c
static const char *code_why_not(void) {
    char code[JOINCODE_MAX_LEN];
    if (!session_is_host()) return "You are not hosting";
    return session_join_code(code, sizeof(code)) ? NULL : "No join code yet";
}
static const char *stop_why_not(void) { return session_is_host() ? NULL : "You are not hosting"; }
static const char *leave_why_not(void) { return session_is_client() ? NULL : "You are not at a table"; }
```

and append to `SESSION_ITEMS`:

```c
    { "menu.session.code", "Show the join code", NULL, session_ui_host_show_code, code_why_not },
    { "menu.session.stop", "Stop hosting…", NULL, session_chip_stop_hosting, stop_why_not },
    { "menu.session.leave", "Leave the table…", NULL, session_chip_leave, leave_why_not },
```

- [ ] **Step 8: Run the tests**

Run: `make && make test`
Expected: PASS, no warnings.

### Task 3: e2e, guides, commit

**Files:**
- Modify: `tests/e2e_start.sh`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_start.sh`, part 2. In the host command list, after `--exec "@waitnet 1"`, add
`--exec "@wait 5" --exec "@panelrect session.chip chip.btn $out/host-chip.txt"`. In the client's list, replace
`--exec "@touch $out/client-done"` with:

```bash
    --exec "@panelrect session.chip chip.btn $out/client-chip.txt" --exec "@clickpanel session.chip chip.btn" \
    --exec "@wait 2" --exec "@clickpanel session.chip.menu chip.leave" --exec "@wait 2" \
    --exec "@clickpanel dialog dialog.ok" --exec "@wait 5" --exec "@panelrect session.chip panel $out/client-gone.txt" \
    --exec "@logfile $out/client-log.txt" --exec "@touch $out/client-done" \
```

After `wait "$host"`, add:

```bash
[ -s "$out/host-chip.txt" ] || fail "no session chip on the host"
[ -s "$out/client-chip.txt" ] || fail "no session chip on the client"
[ ! -s "$out/client-gone.txt" ] || fail "the chip stayed after leaving"
grep -q "You left the table." "$out/client-log.txt" || fail "the chip's Leave did not leave"
```

Run: `make && ./tests/e2e_start.sh && make e2e`
Expected: all OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 13, after the Host dialog paragraph (B3):

```markdown
**The session chip.** While you host, a small button in the top right corner shows "Hosting · connecting…", then
"Hosting · 3 players" (players: "At the table as Bob · 3 players"; while joining "Joining…"). Click it for **Show
the join code** (the Host dialog with the code, Copy, and for direct hosting the router result) and **Stop
hosting…**, which asks "Stop hosting? Everyone leaves the table; they keep a copy of it." before `:unhost`. The same
entries are in ☰ → Session (greyed out with "You are not hosting" / "No join code yet" when they can't be used).
A question card opens under the chip.
```

- Section 16's ☰ table: add the rows
  `| Session | Show the join code / Stop hosting… / Leave the table… | the Host dialog / `:unhost` / `:leave` (they ask first) |`.

`playercontrols.md`, section 1, after the Join dialog paragraph (B3):

```markdown
If joining fails, the dialog says why (for example "Could not join: The host runs a different version of ToH.").
At the table, the button in the top right corner ("At the table as Bob · 3 players") has **Leave the table…**,
which asks first; ☰ → Session has it too.
```

`README.md`, Controls table: add
`| Session chip (top right) | while hosting or at a table: the state; click for the join code, Stop hosting… or Leave the table… |`.

- [ ] **Step 3: Commit**

```bash
git add src/session.h src/session.c src/session_chip.h src/session_chip.c src/session_ui.h src/session_ui.c \
        src/question_ui.c src/menu_ui.c src/graphics.c Makefile tests/core_stubs.c tests/core_test.c \
        tests/e2e_start.sh gmcontrols.md playercontrols.md README.md
git commit -m "Session chip: state, join code, stop hosting, leave; join errors in the dialog"
```

Test mode: no new requirement.
