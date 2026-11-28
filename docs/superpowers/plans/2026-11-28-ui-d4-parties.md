# D4 Parties Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The GM sets a character's party in the character sheet: type a name, or pick an existing party, or **No
party**. Everyone gets a **Parties** panel (☰ → View → Parties…) listing what `:party` lists.

**Architecture:**
- `party_log` is split. The new `party_list(viewer, out, max)` collects the parties (name, members text, count),
  and `party_log` logs its result, with the same lines as today.
- The parties panel (`src/parties_ui.c`) and the sheet's popup both read `party_list`.
- The sheet's draft gets a party field with its own dirty bit. Apply sends the same `OP_SET_PARTY` `:c party`
  sends.

**Tech Stack:** C11, `party.c`, D1 sheet, A1 panels, B1 menu, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (D4). Needs D1 and B1.

---

## Behaviour

- **The sheet's Party row** (GM only):
  - a **Party** field (empty = no party, as a bare `:c party`) and **Parties…**;
  - **Parties…** opens a popup below the button: one button per existing party (up to 11, in creation order),
    then **No party**. Choosing one fills the field.
  - Like the other fields it waits for **Apply**. Apply checks the name: "Names are 1 to 32 bytes long".
  - The log shows the usual line (`Mao: party Heroes`, `Mao: no party`).
  - With no parties yet, the popup holds "No parties yet: type a name" and **No party**.
- **Everyone's sheet header:** the second line becomes `Owner: anna · Party: Heroes` (`· No party` without one).
- **The Parties panel** (☰ → View → **Parties…**, everyone):
  - one line per party, as `:party` logs it: `Heroes: Mao (anna), Kiri (ben), Brann (NPC)`. Long lines wrap.
  - 5 parties per page, with `<` / `Page 1 of 2` / `>` below.
  - Players see only their own characters' parties. With nothing to list it says "No parties" (players: "None of
    your characters is in a party").
  - The panel follows changes while it is open. It closes with ✕, Esc or **Close**.

## File structure

| File | Change |
|---|---|
| `src/party.h`, `src/party.c` | `PartyInfo`, `party_list`; `party_log` on top of it |
| `src/sheet.h`, `src/sheet.c` | the party in the draft |
| `src/sheet_ui.c` | the Party row, its popup, the header |
| `src/parties_ui.h`, `src/parties_ui.c` | new: the Parties panel |
| `src/menu_ui.c` | View → Parties… |
| `Makefile` | `src/parties_ui.c` in `CORE_SRC` |
| `tests/core_test.c` | `test_party_list`, `test_sheet_draft` (party), `test_sheet_party`, `test_parties_panel` |
| `tests/e2e_menu.sh` | the Parties panel opens |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the Party row, the panel |

### Task 1: `party_list`

**Files:**
- Modify: `src/party.h`, `src/party.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`, after `test_parties` (which checks `party_log`):

```c
static void test_party_list(void) {
    reset_table();
    Entity *a = add_character((Hex){ 0, 0 }, 3, "alice");
    Entity *b = add_character((Hex){ 0, 1 }, 3, "");
    Entity *c = add_character((Hex){ 0, 2 }, 3, "bob");
    snprintf(a->name, sizeof(a->name), "Mao");
    snprintf(a->party, sizeof(a->party), "Heroes");
    snprintf(b->party, sizeof(b->party), "heroes"); /* same party */
    snprintf(c->party, sizeof(c->party), "Villains");
    PartyInfo p[4];
    CHECK(party_list(NULL, p, 4) == 2);
    CHECK(!strcmp(p[0].name, "Heroes") && p[0].count == 2 && !strcmp(p[1].name, "Villains") && p[1].count == 1);
    char want[128];
    snprintf(want, sizeof(want), "Mao (alice), Character #%u (NPC)", b->id);
    CHECK(!strcmp(p[0].members, want));
    CHECK(party_list("alice", p, 4) == 1 && !strcmp(p[0].name, "Heroes"));
    CHECK(party_list("dave", p, 4) == 0);
    CHECK(party_list(NULL, p, 1) == 2 && !strcmp(p[0].name, "Heroes")); /* the count, even with less room */
    CHECK(party_list(NULL, NULL, 0) == 2);
    reset_table();
}
```

An unnamed character shows as `Character #<id>`, as in `test_parties`. Call it from `main` after `test_parties();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `unknown type name 'PartyInfo'`.

- [ ] **Step 3: Implement**

`src/party.h`, before `party_log`:

```c
/* One party: its name (spelled as on its oldest member), its members as :party lists them ("Mao (anna), Character
 * #7 (NPC)", cut at the end of the buffer) and how many there are. */
typedef struct {
    char name[CHAR_NAME_MAX];
    char members[1024];
    int count;
} PartyInfo;
/* The parties in creation order, for viewer as party_log shows them (NULL: all). Fills up to max of them and
 * returns how many there are (out may be NULL with max 0). */
int party_list(const char *viewer, PartyInfo *out, int max);
```

`src/party.c`: replace `party_log` with:

```c
int party_list(const char *viewer, PartyInfo *out, int max) {
    int n = gh->entities.count, found = 0;
    Entity **es = malloc(sizeof(Entity *) * (size_t)(n ? n : 1));
    if (!es) abort();
    if (n) memcpy(es, gh->entities.items, sizeof(Entity *) * (size_t)n);
    qsort(es, (size_t)n, sizeof(Entity *), by_id);
    for (int i = 0; i < n; i++) {
        Entity *first = es[i];
        if (!is_character(first) || !first->party[0]) continue;
        bool listed = false; /* an older member came first */
        for (int j = 0; j < i && !listed; j++) listed = party_shared(es[j], first);
        if (listed || (viewer && !party_visible(first, viewer))) continue;
        if (found < max) {
            PartyInfo *p = &out[found];
            snprintf(p->name, sizeof(p->name), "%s", first->party);
            p->count = 0;
            int len = 0;
            p->members[0] = '\0';
            for (int j = i; j < n; j++) {
                if (!party_shared(es[j], first)) continue;
                char name[CHAR_NAME_MAX + 16];
                entity_display_name(es[j], name, sizeof(name));
                if (len < (int)sizeof(p->members))
                    len += snprintf(p->members + len, sizeof(p->members) - (size_t)len, "%s%s (%s)",
                                    p->count ? ", " : "", name, es[j]->owner[0] ? es[j]->owner : "NPC");
                p->count++;
            }
        }
        found++;
    }
    free(es);
    return found;
}

void party_log(const char *viewer) {
    int n = party_list(viewer, NULL, 0);
    if (n == 0) {
        console_log("%s", viewer ? "None of your characters is in a party" : "No parties");
        return;
    }
    PartyInfo *p = malloc(sizeof(PartyInfo) * (size_t)n);
    if (!p) abort();
    party_list(viewer, p, n);
    for (int i = 0; i < n; i++) console_log("%s: %s", p[i].name, p[i].members);
    free(p);
}
```

The old line was `"%s:"` followed by `"%s %s (%s)"` with `""` or `","` before each name. The text is the same:
`Heroes: Mao (anna), Kiri (ben)`. The `party_log` test checks it.

- [ ] **Step 4: Run the tests**

Run: `make test`
Expected: PASS, `test_parties` (the `party_log` lines) included.

### Task 2: The party in the sheet

**Files:**
- Modify: `src/sheet.h`, `src/sheet.c`, `src/sheet_ui.h`, `src/sheet_ui.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing tests**

`tests/core_test.c`, at the end of `test_sheet_draft` (before `reset_table();`):

```c
    /* the party: "" = none */
    sheet_draft_open(&d, e);
    sheet_draft_set_party(&d, "Silver Hand");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1);
    CHECK(ops[0].type == OP_SET_PARTY && !strcmp(ops[0].party, "Silver Hand") && ops[0].ids.items[0] == e->id);
    op_free(&ops[0]);
    sheet_draft_set_party(&d, "");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1 && ops[0].party[0] == '\0');
    op_free(&ops[0]);
```

and after `test_sheet_owner` (D3):

```c
static void test_sheet_party(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    Entity *f = add_character((Hex){ 0, 1 }, 3, "");
    snprintf(f->party, sizeof(f->party), "Heroes");
    sheet_ui_open(e->id);
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.parties") && panel_find(SHEET_PARTIES_PANEL));
    panel_update(false);
    CHECK(t_click(SHEET_PARTIES_PANEL, "ptl.0") && !panel_find(SHEET_PARTIES_PANEL));
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.apply") && !strcmp(e->party, "Heroes"));
    t_click(SHEET_PANEL, "sh.parties");
    panel_update(false);
    t_click(SHEET_PARTIES_PANEL, "ptl.none");
    panel_update(false);
    t_click(SHEET_PANEL, "sh.apply");
    CHECK(e->party[0] == '\0');
    panel_close_all();
    panel_flush();
    reset_table();
}
```

Call `test_sheet_party();` from `main` after `test_sheet_owner();`.

- [ ] **Step 2: Run them to make sure they fail**

Run: `make build/core_test`
Expected: `implicit declaration of function 'sheet_draft_set_party'`.

- [ ] **Step 3: The draft**

`src/sheet.h`:
- the dirty enum gets `SHEET_DIRTY_PARTY = 1u << 12`;
- `SheetDraft` gets `char party[CHAR_NAME_MAX]; /* "" = none */` after `owner`;
- `void sheet_draft_set_party(SheetDraft *d, const char *party); /* "" = none */`;
- the `sheet_draft_ops` comment ends "…, then OP_SET_PARTY (if the party changed)".

`src/sheet.c`:
- in `sheet_draft_refresh`: `if (!(d->dirty & SHEET_DIRTY_PARTY)) snprintf(d->party, sizeof(d->party), "%s", e->party);`
- add:

```c
void sheet_draft_set_party(SheetDraft *d, const char *party) {
    snprintf(d->party, sizeof(d->party), "%s", party ? party : "");
    d->dirty |= SHEET_DIRTY_PARTY;
}
```

- in `sheet_draft_ops`, with the other checks:

```c
    if ((d->dirty & SHEET_DIRTY_PARTY) && d->party[0] && !savefmt_char_name_valid(d->party)) {
        snprintf(err, cap, "Names are 1 to %d bytes long", CHAR_NAME_MAX - 1);
        return -1;
    }
```

- and after the owner op (D3):

```c
    if (d->dirty & SHEET_DIRTY_PARTY) {
        Op *party = &out[nops++];
        *party = (Op){ .type = OP_SET_PARTY };
        snprintf(party->party, sizeof(party->party), "%s", d->party);
        da_push(&party->ids, d->id);
    }
```

That is the fourth op: `SHEET_OPS_MAX` (4) fits stats, name, owner and party.

- [ ] **Step 4: The panel**

`src/sheet_ui.h`: `#define SHEET_PARTIES_PANEL "sheet.parties"`.

`src/sheet_ui.c`: add `#include "party.h"` and:

```c
static const HudElement PARTYROW[] = {
    NAME("sh.l.party", "Party", 110),
    { .type = HUD_TEXTFIELD, .key = "sh.party", .accent = HUD_ACCENT_GOLD, .label = "no party", .width = 220,
      .max_len = CHAR_NAME_MAX - 1 },
    { .type = HUD_BUTTON, .key = "sh.parties", .accent = HUD_ACCENT_BLUE, .label = "Parties…", .width = 120 },
};
```

In `GM_ROWS`, `ROW(PARTYROW)` after `ROW(OWNERROW)`: the GM's sheet has 11 rows now (A1 allows 12).

In `header`, the second line becomes:

```c
    int n = snprintf(out, cap, "%s · %s\nOwner: %s · %s%s\nHP %d/%d (%s)", name, sz,
                     e->owner[0] ? e->owner : "nobody", e->party[0] ? "Party: " : "No party", e->party,
                     e->health, e->maxHealth, hp_stage_name(hp_stage(e->health, e->maxHealth)));
```

In `publish`: `hud_set_textfield("sh.party", D.party);` and `hud_set_button("sh.parties", "Parties…", true, NULL);`.
In `sheet_ui_event`: in `HUD_EV_TEXT`, `if (!strcmp(k, "sh.party")) sheet_draft_set_party(&D, ev->text);`; in the
button branch, `else if (!strcmp(k, "sh.parties")) parties_open();`.

The popup, built the way D3's players popup is:

```c
/* ---- the parties popup: the existing parties, then No party ---- */

#define PARTIES_MAX 11
static const char *const PTL_KEYS[PARTIES_MAX] = { "ptl.0", "ptl.1", "ptl.2", "ptl.3", "ptl.4", "ptl.5",
                                                   "ptl.6", "ptl.7", "ptl.8", "ptl.9", "ptl.10" };
static HudElement ptl_elems[PARTIES_MAX + 1];
static HudRow ptl_rows[PARTIES_MAX + 1];
static PartyInfo parties[PARTIES_MAX];
static int nparties;

static void parties_publish(Panel *p) {
    for (int i = 0; i < nparties; i++) {
        char t[HUD_TEXT_MAX];
        snprintf(t, sizeof(t), "%s (%d)", parties[i].name, parties[i].count);
        hud_set_button(PTL_KEYS[i], t, true, NULL);
    }
    hud_set_label("ptl.empty", "No parties yet: type a name");
    hud_set_button("ptl.none", "No party", true, NULL);
}

static void parties_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    if (!strcmp(ev->key, "ptl.none")) sheet_draft_set_party(&D, "");
    else
        for (int i = 0; i < nparties; i++)
            if (!strcmp(ev->key, PTL_KEYS[i])) sheet_draft_set_party(&D, parties[i].name);
    error[0] = '\0';
    panel_close(p);
}

static void parties_open(void) {
    nparties = party_list(NULL, parties, PARTIES_MAX);
    if (nparties > PARTIES_MAX) nparties = PARTIES_MAX;
    int n = 0;
    for (int i = 0; i < nparties; i++) {
        ptl_elems[n] = (HudElement){ .type = HUD_BUTTON, .key = PTL_KEYS[i], .accent = HUD_ACCENT_BLUE,
                                     .label = parties[i].name, .width = 220 };
        ptl_rows[n] = (HudRow){ &ptl_elems[n], 1 };
        n++;
    }
    if (n == 0) {
        ptl_elems[n] = (HudElement){ .type = HUD_LABEL, .key = "ptl.empty", .width = 220 };
        ptl_rows[n] = (HudRow){ &ptl_elems[n], 1 };
        n++;
    }
    ptl_elems[n] = (HudElement){ .type = HUD_BUTTON, .key = "ptl.none", .accent = HUD_ACCENT_GREY,
                                 .label = "No party", .width = 220 };
    ptl_rows[n] = (HudRow){ &ptl_elems[n], 1 };
    n++;
    HudRect b = { 0 };
    panel_part_rect(SHEET_PANEL, "sh.parties", &b);
    PanelDef def = { .id = SHEET_PARTIES_PANEL, .rows = ptl_rows, .nrows = n, .place = HUD_PLACE_AT, .x = b.x,
                     .y = b.y + b.h + 4, .closeOnOutside = true, .publish = parties_publish,
                     .on_event = parties_event };
    panel_open(&def);
}
```

Put a forward declaration `static void parties_open(void);` near the top with D3's `owners_open`. The party names
are copied into `parties` when the popup opens: a party that loses its last member meanwhile still fills the field,
as typing it would.

- [ ] **Step 5: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 3: The Parties panel

**Files:**
- Create: `src/parties_ui.h`, `src/parties_ui.c`
- Modify: `src/menu_ui.c`, `Makefile`, `tests/core_test.c`, `tests/e2e_menu.sh`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "parties_ui.h"` and:

```c
static void test_parties_panel(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    for (int i = 0; i < 7; i++) { /* 7 parties: two pages */
        Entity *e = add_character((Hex){ 0, i }, 3, "");
        snprintf(e->party, sizeof(e->party), "P%d", i);
    }
    parties_ui_open();
    panel_update(false);
    HudRect r;
    CHECK(panel_find(PARTIES_PANEL) && panel_part_rect(PARTIES_PANEL, "pa.4", &r));
    t_click(PARTIES_PANEL, "pa.prev"); /* greyed out on the first page: no change */
    CHECK(parties_ui_page() == 0);
    CHECK(t_click(PARTIES_PANEL, "pa.next") && parties_ui_page() == 1);
    char line[PARTIES_LINE_MAX];
    parties_ui_line(0, line, sizeof(line));
    CHECK(!strncmp(line, "P5: ", 4));
    CHECK(t_click(PARTIES_PANEL, "pa.close") && !panel_find(PARTIES_PANEL));
    panel_flush();
    /* nothing to list */
    reset_table();
    parties_ui_open();
    panel_update(false);
    parties_ui_line(0, line, sizeof(line));
    CHECK(!strcmp(line, "No parties"));
    stub_client = true;
    parties_ui_line(0, line, sizeof(line));
    CHECK(!strcmp(line, "None of your characters is in a party"));
    stub_client = false;
    panel_close_all();
    panel_flush();
}
```

`t_click` (B1) returns true when it found the part, whether or not the button was enabled.

Call it from `main` after `test_sheet_party();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: parties_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/parties_ui.h`**

```c
/* The Parties panel (☰ → View → Parties…): what :party lists, 5 parties per page. */
#ifndef TOH_PARTIES_UI_H
#define TOH_PARTIES_UI_H

#include <stdbool.h>
#include <stddef.h>

#define PARTIES_PANEL "parties"
#define PARTIES_PAGE 5
#define PARTIES_LINE_MAX 1100

void parties_ui_open(void);
int parties_ui_page(void); /* 0-based */
/* Line i (0..PARTIES_PAGE-1) of the current page: "Heroes: Mao (anna), …"; line 0 says "No parties" when there is
 * nothing to list; "" past the end. */
void parties_ui_line(int i, char *out, size_t cap);

#endif
```

- [ ] **Step 4: Write `src/parties_ui.c`**

```c
/* The Parties panel (see parties_ui.h). */
#include "parties_ui.h"

#include "app.h"
#include "panel.h"
#include "party.h"
#include "session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const char *const LINE_KEYS[PARTIES_PAGE] = { "pa.0", "pa.1", "pa.2", "pa.3", "pa.4" };
static const HudElement L0[] = { { .type = HUD_LABEL, .key = "pa.0", .width = 560, .lines = 3 } };
static const HudElement L1[] = { { .type = HUD_LABEL, .key = "pa.1", .width = 560, .lines = 3 } };
static const HudElement L2[] = { { .type = HUD_LABEL, .key = "pa.2", .width = 560, .lines = 3 } };
static const HudElement L3[] = { { .type = HUD_LABEL, .key = "pa.3", .width = 560, .lines = 3 } };
static const HudElement L4[] = { { .type = HUD_LABEL, .key = "pa.4", .width = 560, .lines = 3 } };
static const HudElement NAV[] = {
    { .type = HUD_BUTTON, .key = "pa.prev", .accent = HUD_ACCENT_GREY, .label = "<", .width = 50 },
    { .type = HUD_LABEL, .key = "pa.page", .width = 140 },
    { .type = HUD_BUTTON, .key = "pa.next", .accent = HUD_ACCENT_GREY, .label = ">", .width = 50 },
    { .type = HUD_LABEL, .key = "pa.gap", .width = 200 },
    { .type = HUD_BUTTON, .key = "pa.close", .accent = HUD_ACCENT_GREEN, .label = "Close", .width = 100 },
};
static const HudRow ROWS[] = { ROW(L0), ROW(L1), ROW(L2), ROW(L3), ROW(L4), ROW(NAV) };

static int page;

static const char *viewer(void) { return session_is_client() ? session_my_name() : NULL; }

int parties_ui_page(void) { return page; }

/* party_list fills from the first party: line i needs the first page * PARTIES_PAGE + i + 1 of them */
void parties_ui_line(int i, char *out, size_t cap) {
    out[0] = '\0';
    int n = party_list(viewer(), NULL, 0);
    if (n == 0) {
        if (i == 0) snprintf(out, cap, "%s", viewer() ? "None of your characters is in a party" : "No parties");
        return;
    }
    int at = page * PARTIES_PAGE + i;
    if (i < 0 || i >= PARTIES_PAGE || at >= n) return;
    PartyInfo *p = malloc(sizeof(PartyInfo) * (size_t)(at + 1));
    if (!p) abort();
    party_list(viewer(), p, at + 1);
    snprintf(out, cap, "%s: %s", p[at].name, p[at].members);
    free(p);
}

static int pages(void) {
    int n = party_list(viewer(), NULL, 0);
    return n == 0 ? 1 : (n + PARTIES_PAGE - 1) / PARTIES_PAGE;
}

static void publish(Panel *pn) {
    int np = pages();
    if (page >= np) page = np - 1;
    char t[PARTIES_LINE_MAX];
    for (int i = 0; i < PARTIES_PAGE; i++) {
        parties_ui_line(i, t, sizeof(t));
        hud_set_label(LINE_KEYS[i], t);
    }
    snprintf(t, sizeof(t), "Page %d of %d", page + 1, np);
    hud_set_label("pa.page", t);
    hud_set_button("pa.prev", "<", page > 0, "First page");
    hud_set_button("pa.next", ">", page + 1 < np, "Last page");
    hud_set_button("pa.close", "Close", true, NULL);
}

static void on_event(Panel *pn, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    if (!strcmp(ev->key, "pa.prev") && page > 0) page--;
    else if (!strcmp(ev->key, "pa.next") && page + 1 < pages()) page++;
    else if (!strcmp(ev->key, "pa.close")) panel_close(pn);
}

void parties_ui_open(void) {
    page = 0;
    PanelDef def = { .id = PARTIES_PANEL, .rows = ROWS, .nrows = (int)(sizeof(ROWS) / sizeof(ROWS[0])),
                     .place = HUD_PLACE_CENTER, .title = "Parties", .closable = true, .cancelKey = "pa.close",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}
```

`parties_ui_line` runs 5 times per drawn frame while the panel is open, each a pass over the table's characters:
cheap for a table's size.

Add `src/parties_ui.c` to `CORE_SRC`.

- [ ] **Step 5: The menu entry**

`src/menu_ui.c`: add `#include "parties_ui.h"` and, in `VIEW[]` after the coordinates entry:
`{ "menu.view.parties", "Parties…", NULL, parties_ui_open, NULL },`.

- [ ] **Step 6: Run the tests**

Run: `make && make test`
Expected: PASS.

- [ ] **Step 7: e2e**

`tests/e2e_menu.sh` (B1), before its final `echo`:

```bash
# View → Parties… opens the Parties panel
run --exec "@click 16 16" --exec "@wait 2" --exec "@clickpanel menu menu.view" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.view.parties" --exec "@wait 2" --exec "@panelrect parties pa.0 $out/parties.txt"
[ -s "$out/parties.txt" ] || fail "View → Parties… did not open the panel (see $out/toh.log)"
```

(`run` and the ☰ click at 16 16 are B1's script's.)

Run: `make && ./tests/e2e_menu.sh && make e2e`
Expected: all OK.

### Task 4: Guides, commit

**Files:**
- Modify: `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: Guides**

`gmcontrols.md`, section 4, **Parties**: after the table add:

```markdown
**Without typing:** the character sheet's **Party** field (empty = no party) and **Parties…**, which lists the
existing parties (up to 11) and **No party**; like the other fields it waits for **Apply**. ☰ → View →
**Parties…** shows what `:party` lists, 5 parties per page (`<` / `>`); it follows changes while it is open.
```

- The character sheet's table (D1): add `| Party (**Parties…**: the existing parties and **No party**) | `:c party` |`.
- The sheet's header line in section 4: `Owner: anna · Party: Heroes`.

`playercontrols.md`, the party paragraph (section 3): "`:party` lists your parties and who is in them." → "☰ →
View → **Parties…** (or `:party`) lists your parties and who is in them."

`README.md`: the `:party` mention in the multiplayer paragraph: "`:party` lists them" → "`:party` or ☰ → View →
Parties… lists them".

- [ ] **Step 2: Commit**

```bash
git add src/party.h src/party.c src/sheet.h src/sheet.c src/sheet_ui.h src/sheet_ui.c src/parties_ui.h \
        src/parties_ui.c src/menu_ui.c Makefile tests/core_test.c tests/e2e_menu.sh gmcontrols.md \
        playercontrols.md README.md
git commit -m "Parties: a Party row with the existing parties in the sheet, View → Parties… panel"
```

Test mode: no new requirement (parties have no turn, cost or cooldown).
