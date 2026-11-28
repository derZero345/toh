# D3 Owners and Claims Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The GM sets a character's owner in the character sheet: type a name, or pick a player from a list, or
**Nobody (GM)**. A player claims an unowned character from its tile menu (**Claim (ask the GM)**) instead of
selecting it and typing `:claim`.

**Architecture:**
- The sheet's draft (D1, `src/sheet.c`) gets an owner field with its own dirty bit. Apply sends the same
  `OP_SET_OWNER` `:c owner` sends.
- The sheet panel (`src/sheet_ui.c`) gets an Owner row (GM only) and a small popup that lists the players
  (`session_players`, C2).
- `session_cmd_claim` is split: the selection check stays in the command, and the request goes to a new
  `session_claim(id)`. The radial menu's new entry calls that.

**Tech Stack:** C11, D1 sheet, C2 `session_players`, A1 panels, the radial menu config, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (D3). Needs D1 and C2.

---

## Behaviour

- **The sheet's Owner row** (GM only):
  - an **Owner** field (empty = nobody, as `:c owner none`) and **Players…**.
  - **Players…** opens a popup below the button with one button per player at the table, up to 11, in the C2
    order (`anna · blue`). Then **Nobody (GM)**.
  - Choosing one fills the field and closes the popup. Like the other fields, it waits for **Apply**.
  - Offline the list holds only **Nobody (GM)** and the line "Nobody else is at the table".
  - Apply checks the name first: "Player names are 1 to 24 bytes long, without spaces".
  - The log shows the usual line (`Mao: owner anna`).
- **A player's sheet** shows the owner in the header, as in D1. Players can't change it.
- **Claim:**
  - A player's tile menu on a character they don't control has **Claim (ask the GM)**. It is greyed out when the
    character has an owner ("It already has an owner"). The GM never sees it.
  - It sends the same request as `:claim`: the log says "Asked the GM for Mao.", and the GM gets the usual y/n
    question.
  - The usual refusals still apply ("Wait for the GM to answer your earlier requests" at 3 waiting requests).

## File structure

| File | Change |
|---|---|
| `src/sheet.h`, `src/sheet.c` | the owner in the draft |
| `src/sheet_ui.c` | the Owner row and the players popup |
| `src/session.h`, `src/session.c` | `session_claim(id)` |
| `src/radial_config.c`, `src/radial_game.c` | `char.claim`; rule `unowned` |
| `tests/core_stubs.c` | `session_claim` |
| `tests/core_test.c` | `test_sheet_draft` (owner), `test_sheet_owner`, `test_claim_entry` |
| `tests/e2e_net.sh` | a claim from the tile menu |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the Owner row, the claim entry |

### Task 1: The owner in the draft

**Files:**
- Modify: `src/sheet.h`, `src/sheet.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`, at the end of `test_sheet_draft` (before `reset_table();`):

```c
    /* the owner: "" = nobody */
    sheet_draft_open(&d, e);
    CHECK(!strcmp(d.owner, ""));
    snprintf(e->owner, sizeof(e->owner), "anna");
    sheet_draft_refresh(&d, e);
    CHECK(!strcmp(d.owner, "anna"));
    sheet_draft_set_owner(&d, "bob smith");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == -1 &&
          !strcmp(err, "Player names are 1 to 24 bytes long, without spaces"));
    sheet_draft_set_owner(&d, "bob");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1);
    CHECK(ops[0].type == OP_SET_OWNER && !strcmp(ops[0].name, "bob") && ops[0].ids.items[0] == e->id);
    op_free(&ops[0]);
    sheet_draft_set_owner(&d, "");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1 && ops[0].name[0] == '\0');
    op_free(&ops[0]);
```

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `'SheetDraft' has no member named 'owner'`.

- [ ] **Step 3: Implement**

`src/sheet.h`:
- `enum { SHEET_DIRTY_NAME = 1, SHEET_DIRTY_SIZE = 2 };` becomes
  `enum { SHEET_DIRTY_NAME = 1, SHEET_DIRTY_SIZE = 2, SHEET_DIRTY_OWNER = 1u << 11 };`
  (bits 2..10 are the attributes and numbers);
- in `SheetDraft`, after `name`: `char owner[PLAYER_NAME_MAX]; /* "" = nobody */`;
- after `sheet_draft_set_name`:
  `void sheet_draft_set_owner(SheetDraft *d, const char *owner); /* "" = nobody; checked by sheet_draft_ops */`;
- the `sheet_draft_ops` comment: "then OP_SET_NAME (if the name changed), then OP_SET_OWNER (if the owner
  changed)".

`src/sheet.c`:
- in `sheet_draft_refresh`, after the name line:
  `if (!(d->dirty & SHEET_DIRTY_OWNER)) snprintf(d->owner, sizeof(d->owner), "%s", e->owner);`
- add:

```c
void sheet_draft_set_owner(SheetDraft *d, const char *owner) {
    snprintf(d->owner, sizeof(d->owner), "%s", owner ? owner : "");
    d->dirty |= SHEET_DIRTY_OWNER;
}
```

- in `sheet_draft_ops`, with the other checks before anything is filled in:

```c
    if ((d->dirty & SHEET_DIRTY_OWNER) && d->owner[0] && !savefmt_owner_valid(d->owner)) {
        snprintf(err, cap, "Player names are 1 to %d bytes long, without spaces", PLAYER_NAME_MAX - 1);
        return -1;
    }
```

- and before `return nops;`:

```c
    if (d->dirty & SHEET_DIRTY_OWNER) {
        Op *owner = &out[nops++];
        *owner = (Op){ .type = OP_SET_OWNER };
        snprintf(owner->name, sizeof(owner->name), "%s", d->owner);
        da_push(&owner->ids, d->id);
    }
```

`savefmt_owner_valid` is the check `:c owner` uses. `Op.name` holds `WAYPOINT_NAME_MAX` (32) bytes, more than
`PLAYER_NAME_MAX` (25). Check `apply` for `OP_SET_OWNER` in `ops.c`: it copies `op->name` into `e->owner`.

- [ ] **Step 4: Run the tests**

Run: `make test`
Expected: PASS.

### Task 2: The Owner row and the players popup

**Files:**
- Modify: `src/sheet_ui.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c` (after `test_sheet_panel`; uses C2's `stub_players` / `stub_nplayers` and its helper that
fills a row, here written out):

```c
static void test_sheet_owner(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    stub_nplayers = 2;
    stub_players[0] = (SessionPlayer){ .colorName = "gold", .gm = true, .me = true };
    snprintf(stub_players[0].name, sizeof(stub_players[0].name), "gm");
    stub_players[1] = (SessionPlayer){ .colorName = "blue" };
    snprintf(stub_players[1].name, sizeof(stub_players[1].name), "anna");
    sheet_ui_open(e->id);
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(SHEET_PANEL, "sh.owner", &r));
    CHECK(t_click(SHEET_PANEL, "sh.players") && panel_find(SHEET_OWNERS_PANEL));
    panel_update(false);
    CHECK(panel_part_rect(SHEET_OWNERS_PANEL, "own.1", &r) && !panel_part_rect(SHEET_OWNERS_PANEL, "own.0", &r));
    CHECK(t_click(SHEET_OWNERS_PANEL, "own.1") && !panel_find(SHEET_OWNERS_PANEL)); /* anna; the GM isn't listed */
    CHECK(sheet_ui_dirty() && e->owner[0] == '\0');                                  /* waits for Apply */
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.apply") && !strcmp(e->owner, "anna"));
    t_click(SHEET_PANEL, "sh.players");
    panel_update(false);
    CHECK(t_click(SHEET_OWNERS_PANEL, "own.none"));
    panel_update(false);
    t_click(SHEET_PANEL, "sh.apply");
    CHECK(e->owner[0] == '\0');
    /* a player's sheet has no Owner row */
    panel_close_all();
    panel_flush();
    snprintf(e->owner, sizeof(e->owner), "alice");
    stub_client = true;
    sheet_ui_open(e->id);
    panel_update(false);
    CHECK(!panel_part_rect(SHEET_PANEL, "sh.owner", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    stub_nplayers = 0;
    reset_table();
}
```

Call it from `main` after `test_sheet_panel();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `'SHEET_OWNERS_PANEL' undeclared`.

- [ ] **Step 3: Implement**

`src/sheet_ui.h`: `#define SHEET_OWNERS_PANEL "sheet.owners"`.

`src/sheet_ui.c`:

```c
static const HudElement OWNERROW[] = {
    NAME("sh.l.owner", "Owner", 110),
    { .type = HUD_TEXTFIELD, .key = "sh.owner", .accent = HUD_ACCENT_GOLD, .label = "nobody", .width = 220,
      .max_len = PLAYER_NAME_MAX - 1 },
    { .type = HUD_BUTTON, .key = "sh.players", .accent = HUD_ACCENT_BLUE, .label = "Players…", .width = 120 },
};
```

In `GM_ROWS`, put `ROW(OWNERROW)` after `ROW(NAMEROW)`.

In `publish`: `hud_set_textfield("sh.owner", D.owner);` and `hud_set_button("sh.players", "Players…", true, NULL);`.

In `sheet_ui_event`:
- in the `HUD_EV_TEXT` case: `if (!strcmp(k, "sh.owner")) sheet_draft_set_owner(&D, ev->text);`;
- in the button branch: `else if (!strcmp(k, "sh.players")) owners_open();`.

The popup, above `sheet_ui_event` (with a forward declaration `static void owners_open(void);` at the top if
needed):

```c
/* ---- the players popup: one button per player (not the GM), then Nobody (GM) ---- */

#define OWNERS_MAX 11
static const char *const OWN_KEYS[OWNERS_MAX + 1] = { "own.0", "own.1", "own.2", "own.3", "own.4", "own.5",
                                                      "own.6", "own.7", "own.8", "own.9", "own.10", "own.11" };
static HudElement own_elems[OWNERS_MAX + 2];
static HudRow own_rows[OWNERS_MAX + 2];
static SessionPlayer owners[OWNERS_MAX + 1];
static int nowners;

static void owners_publish(Panel *p) {
    for (int i = 0; i < nowners; i++) {
        if (owners[i].gm) continue;
        char t[HUD_TEXT_MAX];
        snprintf(t, sizeof(t), "%s · %s", owners[i].name, owners[i].colorName);
        hud_set_button(OWN_KEYS[i], t, true, NULL);
    }
    hud_set_label("own.alone", "Nobody else is at the table");
    hud_set_button("own.none", "Nobody (GM)", true, NULL);
}

static void owners_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    if (!strcmp(ev->key, "own.none")) sheet_draft_set_owner(&D, "");
    else
        for (int i = 0; i < nowners; i++)
            if (!strcmp(ev->key, OWN_KEYS[i])) sheet_draft_set_owner(&D, owners[i].name);
    error[0] = '\0';
    panel_close(p);
}

static void owners_open(void) {
    nowners = session_players(owners, OWNERS_MAX + 1); /* the GM and up to 11 players */
    int n = 0;
    for (int i = 0; i < nowners; i++) {
        if (owners[i].gm) continue;
        own_elems[n] = (HudElement){ .type = HUD_BUTTON, .key = OWN_KEYS[i], .accent = HUD_ACCENT_BLUE,
                                     .label = owners[i].name, .width = 220 };
        own_rows[n] = (HudRow){ &own_elems[n], 1 };
        n++;
    }
    if (n == 0) {
        own_elems[n] = (HudElement){ .type = HUD_LABEL, .key = "own.alone", .width = 220 };
        own_rows[n] = (HudRow){ &own_elems[n], 1 };
        n++;
    }
    own_elems[n] = (HudElement){ .type = HUD_BUTTON, .key = "own.none", .accent = HUD_ACCENT_GREY,
                                 .label = "Nobody (GM)", .width = 220 };
    own_rows[n] = (HudRow){ &own_elems[n], 1 };
    n++;
    HudRect b = { 0 };
    panel_part_rect(SHEET_PANEL, "sh.players", &b);
    PanelDef def = { .id = SHEET_OWNERS_PANEL, .rows = own_rows, .nrows = n, .place = HUD_PLACE_AT, .x = b.x,
                     .y = b.y + b.h + 4, .closeOnOutside = true, .publish = owners_publish,
                     .on_event = owners_event };
    panel_open(&def);
}
```

The rows are static arrays, as A1 requires (it keeps pointers to them). Each player keeps the key of their place
in `owners`, so the GM's index is skipped, not reused. `session_players` lists the GM first, so 11 players and
**Nobody (GM)** are 12 rows, A1's `HUD_MAX_ROWS`. With more players at the table, the first 11 are listed; type the
others' names in the field.

The GM's sheet has 10 rows with this one (D1's 8, D2's Change HP row, the Owner row); D4 adds the 11th.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 3: Claim from the tile menu

**Files:**
- Modify: `src/session.h`, `src/session.c`, `src/radial_config.c`, `src/radial_game.c`, `tests/core_stubs.c`,
  `tests/core_test.c`, `tests/e2e_net.sh`

- [ ] **Step 1: Write the failing test**

`tests/core_stubs.c`: `uint32_t stub_claimed; void session_claim(uint32_t id) { stub_claimed = id; }`.

`tests/core_test.c`: `extern uint32_t stub_claimed;` and:

```c
static void test_claim_entry(void) {
    reset_table();
    stub_client = true; /* "alice" */
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    Entity *e = add_character((Hex){ 4, 4 }, 3, "");
    CHECK(!strcmp(radial_game_menu_for(e->tile), "character")); /* not hers: the character menu */
    /* the rule */
    int nr;
    const RadialRule *rules = radial_game_rules(&nr), *unowned = NULL;
    for (int k = 0; k < nr; k++)
        if (!strcmp(rules[k].key, "unowned")) unowned = &rules[k];
    RadialTarget t = { 4, 4 };
    CHECK(unowned && unowned->fn && unowned->fn(&t));
    snprintf(e->owner, sizeof(e->owner), "bob");
    CHECK(!unowned->fn(&t));
    e->owner[0] = '\0';
    /* the entry: the second one a player sees (Character sheet, Claim, …) */
    stub_claimed = 0;
    CHECK(radial_game_open(hex_center(e->tile)) && !strcmp(radial_menu_id(), "character"));
    rad_settle();
    CHECK(rad_click("ring.2") && stub_claimed == e->id);
    radial_close();
    rad_settle();
    /* the GM doesn't get it: her menu on a character is the action menu */
    stub_client = false;
    CHECK(!strcmp(radial_game_menu_for(e->tile), "actions"));
    radial_game_shutdown();
    reset_table();
}
```

`rad_click` and `rad_settle` are the radial tests' helpers (core_test.c, "radial menu"): define this test after
them. Hidden entries (`action.gm` here) take no place on the ring, so `ring.2` is the second entry the player sees.
Call it from `main` after `test_action_menu();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: FAIL (no `char.claim` entry).

- [ ] **Step 3: Implement**

`src/session.h`, after `session_cmd_claim`:

```c
/* Players: ask the GM for character id (no owner yet), as :claim does for the selected character. */
void session_claim(uint32_t id);
```

`src/session.c`: `session_cmd_claim` keeps its role checks and the "Select exactly one character to claim" check
and ends with `session_claim(found->id);`. Move the rest into:

```c
void session_claim(uint32_t id) {
    if (S.role == ROLE_HOST) {
        console_log("As GM, give characters with :c owner <name>");
        return;
    }
    if (S.role != ROLE_CLIENT) {
        console_log("You are not at a table");
        return;
    }
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER) return;
    if (e->owner[0]) {
        console_log("%s", ops_result_text(OPR_ALREADY_OWNED));
        return;
    }
    NetMsg m = { .type = NM_OP, .seq = ++S.seq, .op = { .type = NOP_CLAIM, .id = id } };
    char label[64];
    entity_label(e, label, sizeof(label));
    if (net_send(S.net, 1, &m)) console_log("Asked the GM for %s.", label);
}
```

and `session_cmd_claim` becomes:

```c
void session_cmd_claim(void) {
    if (S.role == ROLE_HOST) {
        console_log("As GM, give characters with :c owner <name>");
        return;
    }
    if (S.role != ROLE_CLIENT) {
        console_log("You are not at a table");
        return;
    }
    Entity *found = NULL;
    int count = 0;
    for (int i = 0; i < gh->selectedEntities.count; i++) {
        Entity *e = entity_by_id(gh->selectedEntities.items[i]);
        if (!e || e == found) continue;
        found = e;
        count++;
    }
    if (count != 1 || found->type != ENTITY_CHARACTER) {
        console_log("Select exactly one character to claim");
        return;
    }
    session_claim(found->id);
}
```

`src/radial_config.c`, in `CHARACTER[]` after `char.sheet` (D1):
`ACTION("char.claim", "Claim (ask the GM)", HUD_ACCENT_GOLD, .visible_if = "!gm", .enabled_if = "unowned"),`.

`src/radial_game.c`:

```c
/* a character on the hex without an owner */
static bool rule_unowned(const RadialTarget *t) {
    Hex h = { t->row, t->col };
    for (int i = 0; i < gh->entities.count; i++) {
        const Entity *e = gh->entities.items[i];
        if (e->type == ENTITY_CHARACTER && entity_occupies(e, h) && !e->owner[0]) return true;
    }
    return false;
}
```

with the table line `{ "unowned", rule_unowned, "It already has an owner", "", NULL, 0 },`, and in `on_event`:

```c
        } else if (strcmp(ev->id, "char.claim") == 0) {
            Hex h = { ev->target.row, ev->target.col };
            for (int i = 0; i < gh->entities.count; i++) {
                Entity *e = gh->entities.items[i];
                if (e->type == ENTITY_CHARACTER && entity_occupies(e, h) && !e->owner[0]) {
                    session_claim(e->id);
                    break;
                }
            }
```

Add `#include "session.h"` if it isn't there.

- [ ] **Step 4: Run the tests**

Run: `make && make test`
Expected: PASS (the `:claim` tests in `tests/e2e_net.sh` still pass with the split).

- [ ] **Step 5: e2e**

`tests/e2e_net.sh`: the client claims character C with `--exec "@click $C" --exec ":claim"`. Replace those two
with the menu:

```bash
    --exec "@rclick $C" --exec "@wait 10" --exec "@clickradial ring.2" \
```

(the line keeps its `--exec "@touch $out/claimed"` after it). The host's `y` answer and the checks after it stay:
the claim works the same way. `:claim` itself keeps its unit tests and the guides.

Run: `make && ./tests/e2e_net.sh && make e2e`
Expected: all OK.

### Task 4: Guides, commit

**Files:**
- Modify: `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: Guides**

`gmcontrols.md`:
- section 4, the character sheet table (D1): add
  `| Owner (**Players…**: a list of the players and **Nobody (GM)**; empty = nobody) | `:c owner` |`
  and after the table: "**Players…** lists up to 11 players at the table (`anna · blue`); choosing one fills the
  field, which waits for Apply like the others."
- the claims paragraph ("**Claims:**", `grep -n "Claims:" gmcontrols.md`): "a player can select an unowned character and type `:claim`" →
  "a player can choose **Claim (ask the GM)** in an unowned character's tile menu, or select it and type `:claim`".
- section 10, the tile menu paragraph: "Players see **Claim (ask the GM)** in the menu of a character they don't
  control (greyed out when it has an owner: "It already has an owner")."

`playercontrols.md`, the claim paragraph: "**Claim one that exists:** right-click a character that has no owner yet
and choose **Claim (ask the GM)** (or select it and type `:claim`). The GM answers yes or …" (keep the rest).

`README.md`, Controls table: the `:claim` row (if there is one) gets "or **Claim (ask the GM)** in the tile menu";
otherwise add `| Right click an unowned character → Claim (ask the GM) | ask the GM for it (players) |`.

- [ ] **Step 2: Commit**

```bash
git add src/sheet.h src/sheet.c src/sheet_ui.h src/sheet_ui.c src/session.h src/session.c src/radial_config.c \
        src/radial_game.c tests/core_stubs.c tests/core_test.c tests/e2e_net.sh gmcontrols.md playercontrols.md \
        README.md
git commit -m "Owners and claims: an Owner row with a players list in the sheet, Claim in the tile menu"
```

Test mode: no new requirement (claims and owners have no turn, cost or cooldown; the 3-request limit is a network
limit, not a game rule, and test mode doesn't lift it, as it doesn't today).
