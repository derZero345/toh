# C2 Players Panel Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A **Players** panel lists who is at the table with their colors (`:players`). For the GM each player has
**Give selected**, **Kick** and **Ban**, and a **Bans** panel lists the bans with **Unban**.

**Architecture:**
- `session.c` exposes the player list and the ban list as data; the commands stay as they are.
- `commands.c` gets `cmd_give_selected(name)`, the owner change `:c owner <name>` makes for the selection.
- A game-side module `src/players_ui.c` holds two A1 panels with fixed rows, a page at a time.
- Kick and Ban ask with A1's `dialog_confirm`.
- The panel opens from ☰ → Session → Players… and from the session chip's menu (C1).

**Tech Stack:** C11, A1 panels and dialogs, A2 commands, B1 menu, C1 chip, core tests, e2e (two processes).

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (C2). Needs C1.

---

## Behaviour

- **Players** (title), a card at the right edge under the session chip. It doesn't block the map, so the GM can
  select characters while it is open, and it has a ✕.
- One row per person, the GM first:
  - `Anna (GM) · gold`, `Bob (you) · blue`, `Kiri · red`;
  - for the GM, each player also gets **Give selected**, **Kick…** and **Ban…**:
    - **Give selected** gives the selected characters to that player, like `:c owner <name>`. It is greyed out
      with "Select characters first" without a selected character;
    - **Kick…** asks "Remove Kiri from the table? They can join again with the same code." (**Cancel** /
      **Remove**);
    - **Ban…** asks "Ban Kiri? Their name and address are turned away until you unban them or stop hosting."
      (**Cancel** / **Ban**).
- More than 6 people: **<** / **>** with "Page 1 of 2" page through them.
- **Bans…** (GM) opens the **Bans** card: one row per ban, `Kiri · name and address` or `Max · name only`, each
  with **Unban**. With no bans it says "Nobody is banned." Six per page.
- Players see the list without buttons. Offline, Players… is greyed out ("You are not at a table").
- **Opened from:**
  - ☰ → Session → **Players…**;
  - the session chip's menu, a **Players…** entry above the others.

## File structure

| File | Change |
|---|---|
| `src/session.h`, `src/session.c` | `SessionPlayer`, `session_players`, `session_ban_count`, `session_ban` |
| `src/commands.h`, `src/commands.c` | `cmd_give_selected` |
| `src/players_ui.h`, `src/players_ui.c` | new: Players and Bans panels |
| `src/session_chip.c` | Players… in its menu |
| `src/menu_ui.c` | Session → Players… |
| `Makefile` | `src/players_ui.c` in `CORE_SRC` |
| `tests/core_stubs.c` | the list stubs, kick / ban / unban stubs |
| `tests/core_test.c` | `test_give_selected`, `test_players_panel` |
| `tests/e2e_start.sh` | the GM sees the player in the panel and gives a character |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the panels |

### Task 1: The lists as data, give selected

**Files:**
- Modify: `src/session.h`, `src/session.c`, `src/commands.h`, `src/commands.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test for `cmd_give_selected`**

`tests/core_test.c`:

```c
/* ---- give the selection to a player (C2) ---- */

static void test_give_selected(void) {
    reset_table();
    stub_client = false;
    Entity *a = add_character((Hex){ 0, 0 }, 3, ""), *b = add_character((Hex){ 0, 1 }, 3, "");
    add_wall((Hex){ 0, 2 });
    da_clear(&app.selectedEntities);
    CHECK(cmd_give_selected("bob") == 0 && strstr(stub_last_log, "Select characters first"));
    da_push(&app.selectedEntities, a->id);
    da_push(&app.selectedEntities, b->id);
    CHECK(cmd_give_selected("bob") == 2 && !strcmp(a->owner, "bob") && !strcmp(b->owner, "bob"));
    CHECK(strstr(stub_last_log, "2 character(s) now belong to bob"));
    da_clear(&app.selectedEntities);
    reset_table();
}
```

Call it from `main` after `test_commands();` (A2).

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `implicit declaration of function 'cmd_give_selected'`.

- [ ] **Step 3: `cmd_give_selected`**

`src/commands.h`:
`int cmd_give_selected(const char *player); /* :c owner <player> on the selected characters; how many (0: logged why) */`.

`src/commands.c` (add `#include "ops.h"` if missing):

```c
int cmd_give_selected(const char *player) {
    Op own = { .type = OP_SET_OWNER };
    snprintf(own.name, sizeof(own.name), "%s", player ? player : "");
    for (int i = 0; i < gh->selectedEntities.count; i++) {
        const Entity *e = entity_by_id(gh->selectedEntities.items[i]);
        bool dup = false;
        for (int j = 0; j < own.ids.count && !dup; j++) dup = own.ids.items[j] == gh->selectedEntities.items[i];
        if (e && e->type == ENTITY_CHARACTER && !dup) da_push(&own.ids, e->id);
    }
    int n = own.ids.count;
    if (n == 0) console_log("Select characters first");
    else if (ops_submit(&own) != OPR_OK) n = 0; /* ops_submit logged why */
    else if (own.name[0]) console_log("%d character(s) now belong to %s", n, own.name);
    else console_log("%d character(s) no longer have an owner", n);
    op_free(&own);
    return n;
}
```

The texts are those of `:c owner` in `console.c`'s `cmd_character`.

- [ ] **Step 4: The lists**

`src/session.h`, after `session_player_count` (C1):

```c
typedef struct {
    char name[PLAYER_NAME_MAX];
    uint32_t color; /* 0xRRGGBB */
    const char *colorName; /* "gold", "blue", … */
    bool gm, me;
} SessionPlayer;
/* Who is at the table, the GM first, then in joining order; at most max. 0 offline or while joining. */
int session_players(SessionPlayer *out, int max);
/* Host: the bans in the order made. */
int session_ban_count(void);
bool session_ban(int i, char *name, size_t cap, bool *by_address); /* false outside 0..count-1 */
```

`src/session.c` (`color_name` already returns "gold" for `SESSION_GM_COLOR` and the palette names otherwise):

```c
int session_players(SessionPlayer *out, int max) {
    if (S.role != ROLE_HOST && S.role != ROLE_CLIENT) return 0;
    int n = 0;
    for (int pass = 0; pass < 2; pass++) /* the GM first */
        for (int i = 0; i < MAX_PLAYERS && n < max; i++) {
            const Player *p = &S.players[i];
            if (!p->used || !p->welcomed || p->leaving || (p->role == NET_ROLE_GM) != (pass == 0)) continue;
            SessionPlayer *o = &out[n++];
            snprintf(o->name, sizeof(o->name), "%s", p->name);
            o->color = p->color;
            o->colorName = color_name(p->color);
            o->gm = p->role == NET_ROLE_GM;
            o->me = S.role == ROLE_HOST ? i == 0 : p->id == S.myId;
        }
    return n;
}

int session_ban_count(void) { return S.role == ROLE_HOST ? S.bans.count : 0; }

bool session_ban(int i, char *name, size_t cap, bool *by_address) {
    if (i < 0 || i >= session_ban_count()) return false;
    snprintf(name, cap, "%s", S.bans.items[i].name);
    *by_address = S.bans.items[i].addr[0] != '\0';
    return true;
}
```

`session_cmd_players` can use `session_players` now: rewrite its loop over the result (same log lines), so the two
can't drift apart.

- [ ] **Step 5: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 2: The panels

**Files:**
- Create: `src/players_ui.h`, `src/players_ui.c`
- Modify: `src/session_chip.c`, `src/menu_ui.c`, `Makefile`, `tests/core_stubs.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_stubs.c`, at the end:

```c
/* session.c's lists and commands for the Players panel (players_ui.c) */
SessionPlayer stub_players[12];
int stub_nplayers, stub_kicks, stub_bans_made, stub_unbans;
char stub_kicked[32], stub_banned[32], stub_unbanned[32];
char stub_ban_names[4][32];
int stub_nbans;
int session_players(SessionPlayer *out, int max) {
    int n = stub_nplayers < max ? stub_nplayers : max;
    memcpy(out, stub_players, sizeof(SessionPlayer) * (size_t)n);
    return n;
}
int session_ban_count(void) { return stub_nbans; }
bool session_ban(int i, char *name, size_t cap, bool *by_address) {
    if (i < 0 || i >= stub_nbans) return false;
    snprintf(name, cap, "%s", stub_ban_names[i]);
    *by_address = i == 0;
    return true;
}
void session_cmd_kick(const char *name) { stub_kicks++; snprintf(stub_kicked, sizeof(stub_kicked), "%s", name); }
void session_cmd_ban(const char *name) {
    stub_bans_made++;
    snprintf(stub_banned, sizeof(stub_banned), "%s", name ? name : "");
}
void session_cmd_unban(const char *name) {
    stub_unbans++;
    snprintf(stub_unbanned, sizeof(stub_unbanned), "%s", name);
}
```

`tests/core_test.c`: add `#include "players_ui.h"`, the externs
`extern SessionPlayer stub_players[12]; extern int stub_nplayers, stub_kicks, stub_bans_made, stub_unbans, stub_nbans;`
`extern char stub_kicked[32], stub_banned[32], stub_unbanned[32], stub_ban_names[4][32];`, and:

```c
/* ---- the Players panel (C2) ---- */

static void t_player(int i, const char *name, bool gm, bool me) {
    stub_players[i] = (SessionPlayer){ .color = 0x3A7BFF, .colorName = gm ? "gold" : "blue", .gm = gm, .me = me };
    snprintf(stub_players[i].name, sizeof(stub_players[i].name), "%s", name);
}

static void test_players_panel(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_host = true;
    stub_client = false;
    stub_kicks = stub_bans_made = stub_unbans = 0;
    t_player(0, "anna", true, true);
    t_player(1, "bob", false, false);
    t_player(2, "kiri", false, false);
    stub_nplayers = 3;
    char line[HUD_TEXT_MAX];
    players_ui_line(&stub_players[0], line, sizeof(line));
    CHECK(!strcmp(line, "anna (GM, you) · gold"));
    players_ui_line(&stub_players[1], line, sizeof(line));
    CHECK(!strcmp(line, "bob · blue"));
    players_ui_open();
    CHECK(panel_find(PLAYERS_PANEL) && !panel_any_modal());
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(PLAYERS_PANEL, "pl.0.kick", &r)); /* not for the GM's own row */
    CHECK(panel_part_rect(PLAYERS_PANEL, "pl.1.kick", &r) && panel_part_rect(PLAYERS_PANEL, "pl.2.ban", &r));
    /* Give selected: greyed out without a selection, then gives */
    Entity *c = add_character((Hex){ 0, 0 }, 3, "");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, c->id);
    panel_update(false);
    CHECK(t_click(PLAYERS_PANEL, "pl.1.give") && !strcmp(c->owner, "bob"));
    /* Kick asks, then kicks the player of that row */
    CHECK(t_click(PLAYERS_PANEL, "pl.2.kick") && dialog_is_open() && stub_kicks == 0);
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_kicks == 1 && !strcmp(stub_kicked, "kiri"));
    panel_update(false);
    CHECK(t_click(PLAYERS_PANEL, "pl.1.ban"));
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_bans_made == 1 && !strcmp(stub_banned, "bob"));
    /* pages: 8 people are two pages of 6 */
    for (int i = 3; i < 8; i++) t_player(i, "p", false, false);
    stub_nplayers = 8;
    panel_update(false);
    CHECK(t_click(PLAYERS_PANEL, "pl.next") && players_ui_page() == 1);
    panel_update(false);
    CHECK(!panel_part_rect(PLAYERS_PANEL, "pl.2.kick", &r)); /* page 2 has rows 0 and 1 only */
    /* the bans */
    stub_nbans = 1;
    snprintf(stub_ban_names[0], sizeof(stub_ban_names[0]), "max");
    CHECK(t_click(PLAYERS_PANEL, "pl.bans") && panel_find(BANS_PANEL));
    panel_update(false);
    CHECK(t_click(BANS_PANEL, "ban.0.unban") && stub_unbans == 1 && !strcmp(stub_unbanned, "max"));
    /* a player sees no buttons */
    panel_close_all();
    panel_flush();
    stub_host = false;
    stub_client = true;
    stub_nplayers = 3;
    players_ui_open();
    panel_update(false);
    CHECK(!panel_part_rect(PLAYERS_PANEL, "pl.1.kick", &r) && !panel_part_rect(PLAYERS_PANEL, "pl.bans", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    stub_nplayers = stub_nbans = 0;
    da_clear(&app.selectedEntities);
    reset_table();
}
```

Call it from `main` after `test_session_chip();` (C1).

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: players_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/players_ui.h`**

```c
/* The Players and Bans panels (panel.h): who is at the table with their colors; for the GM per player Give
 * selected, Kick… and Ban…, and the bans with Unban. A page of PLAYERS_PAGE at a time. */
#ifndef TOH_PLAYERS_UI_H
#define TOH_PLAYERS_UI_H

#include "session.h"

#define PLAYERS_PANEL "players"
#define BANS_PANEL "bans"
#define PLAYERS_PAGE 6

void players_ui_open(void);
int players_ui_page(void);
/* "anna (GM, you) · gold" */
void players_ui_line(const SessionPlayer *p, char *out, size_t cap);

#endif
```

- [ ] **Step 4: Write `src/players_ui.c`**

```c
/* The Players and Bans panels (see players_ui.h). */
#include "players_ui.h"

#include "app.h"
#include "commands.h"
#include "dialog.h"
#include "panel.h"
#include "session_chip.h"

#include <stdio.h>
#include <string.h>

#define MAXP 64 /* NETMSG_MAX_PLAYERS: more than can be at a table */

void players_ui_line(const SessionPlayer *p, char *out, size_t cap) {
    const char *tag = p->gm && p->me ? " (GM, you)" : p->gm ? " (GM)" : p->me ? " (you)" : "";
    snprintf(out, cap, "%s%s · %s", p->name, tag, p->colorName ? p->colorName : "");
}

/* ---- rows: fixed keys per row, so the rows can be static ---- */

static const char *const NAME_KEYS[PLAYERS_PAGE] = { "pl.0.name", "pl.1.name", "pl.2.name",
                                                      "pl.3.name", "pl.4.name", "pl.5.name" };
static const char *const GIVE_KEYS[PLAYERS_PAGE] = { "pl.0.give", "pl.1.give", "pl.2.give",
                                                      "pl.3.give", "pl.4.give", "pl.5.give" };
static const char *const KICK_KEYS[PLAYERS_PAGE] = { "pl.0.kick", "pl.1.kick", "pl.2.kick",
                                                      "pl.3.kick", "pl.4.kick", "pl.5.kick" };
static const char *const BAN_KEYS[PLAYERS_PAGE] = { "pl.0.ban", "pl.1.ban", "pl.2.ban",
                                                     "pl.3.ban", "pl.4.ban", "pl.5.ban" };

/* built for what the page shows (open and on every change of page or people) */
static HudElement elems[PLAYERS_PAGE + 2][5];
static HudRow rows[PLAYERS_PAGE + 2];
static int nrows;
static SessionPlayer shown[PLAYERS_PAGE];
static int nshown, page, last_total = -1, last_page = -1;
static bool last_gm;

int players_ui_page(void) { return page; }

static void build(bool gm, int total) {
    nrows = 0;
    for (int i = 0; i < nshown; i++) {
        HudElement *e = elems[nrows];
        int k = 0;
        e[k++] = (HudElement){ .type = HUD_LABEL, .key = NAME_KEYS[i], .width = 220 };
        if (gm && !shown[i].gm) {
            e[k++] = (HudElement){ .type = HUD_BUTTON, .key = GIVE_KEYS[i], .accent = HUD_ACCENT_GREEN,
                                   .label = "Give selected", .width = 130 };
            e[k++] = (HudElement){ .type = HUD_BUTTON, .key = KICK_KEYS[i], .accent = HUD_ACCENT_GREY,
                                   .label = "Kick…", .width = 70 };
            e[k++] = (HudElement){ .type = HUD_BUTTON, .key = BAN_KEYS[i], .accent = HUD_ACCENT_RED,
                                   .label = "Ban…", .width = 70 };
        }
        rows[nrows++] = (HudRow){ e, k };
    }
    HudElement *e = elems[nrows];
    int k = 0;
    if (total > PLAYERS_PAGE) {
        e[k++] = (HudElement){ .type = HUD_BUTTON, .key = "pl.prev", .accent = HUD_ACCENT_GREY, .label = "<", .width = 40 };
        e[k++] = (HudElement){ .type = HUD_LABEL, .key = "pl.page", .width = 120 };
        e[k++] = (HudElement){ .type = HUD_BUTTON, .key = "pl.next", .accent = HUD_ACCENT_GREY, .label = ">", .width = 40 };
    } else {
        e[k++] = (HudElement){ .type = HUD_LABEL, .key = "pl.gap", .width = 20 };
    }
    if (gm) e[k++] = (HudElement){ .type = HUD_BUTTON, .key = "pl.bans", .accent = HUD_ACCENT_GREY, .label = "Bans…", .width = 100 };
    rows[nrows++] = (HudRow){ e, k };
}

/* The people on this page; true when the rows must be built again. */
static bool refresh(void) {
    SessionPlayer all[MAXP];
    int total = session_players(all, MAXP);
    int pages = total > 0 ? (total + PLAYERS_PAGE - 1) / PLAYERS_PAGE : 1;
    if (page >= pages) page = pages - 1;
    if (page < 0) page = 0;
    nshown = total - page * PLAYERS_PAGE;
    if (nshown > PLAYERS_PAGE) nshown = PLAYERS_PAGE;
    if (nshown < 0) nshown = 0;
    memcpy(shown, all + page * PLAYERS_PAGE, sizeof(SessionPlayer) * (size_t)nshown);
    bool gm = session_is_host();
    bool changed = total != last_total || page != last_page || gm != last_gm;
    last_total = total;
    last_page = page;
    last_gm = gm;
    if (changed) build(gm, total);
    return changed;
}

static void publish(Panel *p) {
    if (refresh()) panel_set_rows(p, rows, nrows); /* the next frame shows the new rows */
    char t[HUD_TEXT_MAX];
    bool any = false;
    for (int i = 0; i < gh->selectedEntities.count && !any; i++) {
        const Entity *e = entity_by_id(gh->selectedEntities.items[i]);
        any = e && e->type == ENTITY_CHARACTER;
    }
    for (int i = 0; i < nshown; i++) {
        players_ui_line(&shown[i], t, sizeof(t));
        hud_set_label(NAME_KEYS[i], t);
        hud_set_button(GIVE_KEYS[i], "Give selected", any, "Select characters first");
        hud_set_button(KICK_KEYS[i], "Kick…", true, NULL);
        hud_set_button(BAN_KEYS[i], "Ban…", true, NULL);
    }
    int pages = last_total > 0 ? (last_total + PLAYERS_PAGE - 1) / PLAYERS_PAGE : 1;
    snprintf(t, sizeof(t), "Page %d of %d", page + 1, pages);
    hud_set_label("pl.page", t);
    hud_set_button("pl.prev", "<", page > 0, NULL);
    hud_set_button("pl.next", ">", page + 1 < pages, NULL);
    hud_set_button("pl.bans", "Bans…", true, NULL);
}

/* the name a confirm dialog is about (copied: the list can change while it is open) */
static char asked[PLAYER_NAME_MAX];

static void kick_confirmed(bool ok, void *ctx) {
    if (ok) session_cmd_kick(asked);
}
static void ban_confirmed(bool ok, void *ctx) {
    if (ok) session_cmd_ban(asked);
}

static int row_of(const char *key, const char *const *keys) {
    for (int i = 0; i < nshown; i++)
        if (!strcmp(key, keys[i])) return i;
    return -1;
}

static void open_bans(void);

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    char text[HUD_LABEL_MAX];
    int i;
    if ((i = row_of(ev->key, GIVE_KEYS)) >= 0) {
        cmd_give_selected(shown[i].name);
    } else if ((i = row_of(ev->key, KICK_KEYS)) >= 0) {
        snprintf(asked, sizeof(asked), "%s", shown[i].name);
        snprintf(text, sizeof(text), "Remove %s from the table? They can join again with the same code.", asked);
        dialog_confirm("Kick", text, "Remove", "Cancel", kick_confirmed, NULL);
    } else if ((i = row_of(ev->key, BAN_KEYS)) >= 0) {
        snprintf(asked, sizeof(asked), "%s", shown[i].name);
        snprintf(text, sizeof(text),
                 "Ban %s? Their name and address are turned away until you unban them or stop hosting.", asked);
        dialog_confirm("Ban", text, "Ban", "Cancel", ban_confirmed, NULL);
    } else if (!strcmp(ev->key, "pl.prev")) {
        page--;
    } else if (!strcmp(ev->key, "pl.next")) {
        page++;
    } else if (!strcmp(ev->key, "pl.bans")) {
        open_bans();
    }
}

void players_ui_open(void) {
    page = 0;
    last_total = last_page = -1;
    refresh();
    PanelDef def = { .id = PLAYERS_PANEL, .rows = rows, .nrows = nrows, .place = HUD_PLACE_AT, .x = 100000,
                     .y = session_chip_bottom() + 4, .title = "Players", .closable = true, .publish = publish,
                     .on_event = on_event };
    panel_open(&def);
}

/* ---- Bans ---- */

static const char *const BNAME_KEYS[PLAYERS_PAGE] = { "ban.0.name", "ban.1.name", "ban.2.name",
                                                       "ban.3.name", "ban.4.name", "ban.5.name" };
static const char *const UNBAN_KEYS[PLAYERS_PAGE] = { "ban.0.unban", "ban.1.unban", "ban.2.unban",
                                                       "ban.3.unban", "ban.4.unban", "ban.5.unban" };
static HudElement belems[PLAYERS_PAGE + 1][3];
static HudRow brows[PLAYERS_PAGE + 1];
static int nbrows, bpage, bshown, blast = -1, blast_page = -1;

static bool bans_refresh(void) {
    int total = session_ban_count(), pages = total > 0 ? (total + PLAYERS_PAGE - 1) / PLAYERS_PAGE : 1;
    if (bpage >= pages) bpage = pages - 1;
    if (bpage < 0) bpage = 0;
    bshown = total - bpage * PLAYERS_PAGE;
    if (bshown > PLAYERS_PAGE) bshown = PLAYERS_PAGE;
    if (bshown < 0) bshown = 0;
    bool changed = total != blast || bpage != blast_page;
    blast = total;
    blast_page = bpage;
    if (!changed) return false;
    nbrows = 0;
    for (int i = 0; i < bshown; i++) {
        belems[nbrows][0] = (HudElement){ .type = HUD_LABEL, .key = BNAME_KEYS[i], .width = 260 };
        belems[nbrows][1] = (HudElement){ .type = HUD_BUTTON, .key = UNBAN_KEYS[i], .accent = HUD_ACCENT_GREEN,
                                          .label = "Unban", .width = 90 };
        brows[nbrows] = (HudRow){ belems[nbrows], 2 };
        nbrows++;
    }
    int k = 0;
    if (bshown == 0) belems[nbrows][k++] = (HudElement){ .type = HUD_LABEL, .key = "ban.none", .width = 260 };
    if (total > PLAYERS_PAGE) {
        belems[nbrows][k++] = (HudElement){ .type = HUD_BUTTON, .key = "ban.prev", .accent = HUD_ACCENT_GREY, .label = "<", .width = 40 };
        belems[nbrows][k++] = (HudElement){ .type = HUD_BUTTON, .key = "ban.next", .accent = HUD_ACCENT_GREY, .label = ">", .width = 40 };
    }
    if (k > 0) {
        brows[nbrows] = (HudRow){ belems[nbrows], k };
        nbrows++;
    }
    return true;
}

static void bans_publish(Panel *p) {
    if (bans_refresh()) panel_set_rows(p, brows, nbrows);
    char name[PLAYER_NAME_MAX], t[HUD_TEXT_MAX];
    for (int i = 0; i < bshown; i++) {
        bool addr = false;
        if (!session_ban(bpage * PLAYERS_PAGE + i, name, sizeof(name), &addr)) continue;
        snprintf(t, sizeof(t), "%s · %s", name, addr ? "name and address" : "name only");
        hud_set_label(BNAME_KEYS[i], t);
        hud_set_button(UNBAN_KEYS[i], "Unban", true, NULL);
    }
    hud_set_label("ban.none", "Nobody is banned.");
    hud_set_button("ban.prev", "<", bpage > 0, NULL);
    hud_set_button("ban.next", ">", (bpage + 1) * PLAYERS_PAGE < blast, NULL);
}

static void bans_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    for (int i = 0; i < bshown; i++) {
        if (strcmp(ev->key, UNBAN_KEYS[i])) continue;
        char name[PLAYER_NAME_MAX];
        bool addr;
        if (session_ban(bpage * PLAYERS_PAGE + i, name, sizeof(name), &addr)) session_cmd_unban(name);
        return;
    }
    if (!strcmp(ev->key, "ban.prev")) bpage--;
    else if (!strcmp(ev->key, "ban.next")) bpage++;
}

static void open_bans(void) {
    bpage = 0;
    blast = blast_page = -1;
    bans_refresh();
    PanelDef def = { .id = BANS_PANEL, .rows = brows, .nrows = nbrows, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Bans", .closable = true, .publish = bans_publish, .on_event = bans_event };
    panel_open(&def);
}
```

The panels keep pointers to `rows` / `brows`. `panel_set_rows` gives them the rebuilt arrays, and the rows'
strings are all static, as A1 requires. The page buttons are "<" and ">": the game's font (Arial through
fontconfig, no fallback) has no arrow glyphs.

Add `src/players_ui.c` to `CORE_SRC`.

- [ ] **Step 5: Open it from the chip and the menu**

`src/session_chip.c`: add `#include "players_ui.h"`, a row
`static const HudElement M_PLAYERS[] = { { .type = HUD_BUTTON, .key = "chip.players", .accent = HUD_ACCENT_BLUE, .label = "Players…", .width = 200 } };`,
`ROW(M_PLAYERS)` as the first row of both `HOST_MENU` and `CLIENT_MENU` (`.nrows` 3 and 2), the button in
`menu_publish` (`hud_set_button("chip.players", "Players…", true, NULL);`) and in `menu_event`
`if (!strcmp(ev->key, "chip.players")) players_ui_open();`.

`src/menu_ui.c`: add `#include "players_ui.h"` and as the first `SESSION_ITEMS` entry after Join:

```c
static const char *players_why_not(void) {
    return session_is_host() || (session_is_client() && session_ready(0)) ? NULL : "You are not at a table";
}
```

`{ "menu.session.players", "Players…", NULL, players_ui_open, players_why_not },`.

- [ ] **Step 6: Run the tests**

Run: `make && make test`
Expected: PASS, no warnings.

### Task 3: e2e, guides, commit

**Files:**
- Modify: `tests/e2e_start.sh`, `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_start.sh`, the host's list: after `--exec "@waitnet 1"` and the chip check (C1), add

```bash
    --exec "@clickpanel session.chip chip.btn" --exec "@wait 2" --exec "@clickpanel session.chip.menu chip.players" \
    --exec "@wait 2" --exec "@panelrect players pl.1.kick $out/host-players.txt" \
```

and after the `wait "$host"` checks:

```bash
[ -s "$out/host-players.txt" ] || fail "the Players panel did not list the player with Kick"
```

Run: `make && ./tests/e2e_start.sh && make e2e`
Expected: all OK.

- [ ] **Step 2: Guides**

`gmcontrols.md`, section 14, before the table:

```markdown
**The Players panel.** ☰ → Session → **Players…** (or the session chip's **Players…**) lists everyone at the table,
you first: `anna (GM, you) · gold`, `bob · blue`. It doesn't block the map. Each player has:
- **Give selected**: the selected characters become theirs, like `:c owner <name>` (greyed out: "Select characters
  first");
- **Kick…**: asks "Remove bob from the table? They can join again with the same code." (`:kick`);
- **Ban…**: asks "Ban bob? Their name and address are turned away until you unban them or stop hosting." (`:ban`).

With more than six people, < / > page through them. **Bans…** opens the list of bans (`bob · name and address` or
`max · name only`) with **Unban** (`:unban`); with none it says "Nobody is banned."
```

- Section 16's ☰ table: `| Session | Players… | the Players panel (section 14) |`.

`playercontrols.md`, section 10 (Other useful commands): add a row
`| ☰ → Session → Players… | Who is at the table, with their colors (also `:players`) |`.

`README.md`, the session-chip row of the Controls table: add `Players…` to the chip's menu, and to "Playing
together" one sentence: `☰ → Session → Players… lists the table; the GM can give the selected characters to a
player, kick and ban from there.`

- [ ] **Step 3: Commit**

```bash
git add src/session.h src/session.c src/commands.h src/commands.c src/players_ui.h src/players_ui.c \
        src/session_chip.c src/menu_ui.c Makefile tests/core_stubs.c tests/core_test.c tests/e2e_start.sh \
        gmcontrols.md playercontrols.md README.md
git commit -m "Players panel: the table with colors; give selected, kick, ban, unban"
```

Test mode: no new requirement.
