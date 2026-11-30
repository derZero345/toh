/* The character sheet (see sheet_ui.h). */
#include "sheet_ui.h"

#include "app.h"
#include "commands.h"
#include "cond_ui.h"
#include "dialog.h"
#include "hud_create.h"
#include "hud_game.h"
#include "panel.h"
#include "party.h"
#include "quick_ui.h"
#include "session.h"
#include "sheet.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
#define NAME(k, text, w) { .type = HUD_LABEL, .key = (k), .label = (text), .width = (w) }
#define NUMF(k, w) { .type = HUD_TEXTFIELD, .key = (k), .accent = HUD_ACCENT_GOLD, .width = (w), .max_len = 12 }

static const HudElement HEAD[] = {
    { .type = HUD_IMAGE, .key = "sh.pic", .width = 64 },
    { .type = HUD_LABEL, .key = "sh.head", .width = 400, .lines = 3 },
};
static const HudElement NAMEROW[] = {
    NAME("sh.l.name", "Name", 110),
    { .type = HUD_TEXTFIELD, .key = "sh.name", .accent = HUD_ACCENT_GOLD, .label = "Name", .width = 350,
      .max_len = CHAR_NAME_MAX - 1 },
};
static const HudElement OWNERROW[] = {
    NAME("sh.l.owner", "Owner", 110),
    { .type = HUD_TEXTFIELD, .key = "sh.owner", .accent = HUD_ACCENT_GOLD, .label = "nobody", .width = 220,
      .max_len = PLAYER_NAME_MAX - 1 },
    { .type = HUD_BUTTON, .key = "sh.players", .accent = HUD_ACCENT_BLUE, .label = "Players…", .width = 120 },
};
static const HudElement PARTYROW[] = {
    NAME("sh.l.party", "Party", 110),
    { .type = HUD_TEXTFIELD, .key = "sh.party", .accent = HUD_ACCENT_GOLD, .label = "no party", .width = 220,
      .max_len = CHAR_NAME_MAX - 1 },
    { .type = HUD_BUTTON, .key = "sh.parties", .accent = HUD_ACCENT_BLUE, .label = "Parties…", .width = 120 },
};
static const HudElement SIZEROW[] = {
    { .type = HUD_CHOICE, .key = "sh.size", .accent = HUD_ACCENT_BLUE, .width = 476 },
};
static const char *const ATTR_KEYS[ATTR_COUNT] = { "sh.str", "sh.agi", "sh.cog", "sh.spi" };
static const HudElement ATTRS[] = {
    { .type = HUD_STEPPER, .key = "sh.str", .accent = HUD_ACCENT_RED, .width = 112 },
    { .type = HUD_STEPPER, .key = "sh.agi", .accent = HUD_ACCENT_GREEN, .width = 112 },
    { .type = HUD_STEPPER, .key = "sh.cog", .accent = HUD_ACCENT_BLUE, .width = 112 },
    { .type = HUD_STEPPER, .key = "sh.spi", .accent = HUD_ACCENT_VIOLET, .width = 112 },
};
static const char *const NUM_KEYS[SHEET_NUMS] = { "sh.maxhp", "sh.maxst", "sh.speed", "sh.init", "sh.et" };
static const HudElement NUMS1[] = {
    NAME("sh.l.maxhp", "Max HP", 110), NUMF("sh.maxhp", 110),
    NAME("sh.l.maxst", "Max stamina", 110), NUMF("sh.maxst", 110),
};
static const HudElement NUMS2[] = {
    NAME("sh.l.speed", "Speed", 70), NUMF("sh.speed", 70), NAME("sh.l.init", "Initiative", 80),
    NUMF("sh.init", 80), NAME("sh.l.et", "ET", 30), NUMF("sh.et", 60),
};
static const HudElement STATS[] = { { .type = HUD_LABEL, .key = "sh.stats", .width = 476, .lines = 3 } };
static const HudElement CONDROW[] = {
    { .type = HUD_BUTTON, .key = "sh.conds", .accent = HUD_ACCENT_VIOLET, .label = "Conditions…", .width = 150 },
};
static const HudElement OWNER_QUICK[] = { /* the owner's: no Delete… */
    { .type = HUD_BUTTON, .key = "sh.hp", .accent = HUD_ACCENT_RED, .label = "Change HP…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.st", .accent = HUD_ACCENT_GREEN, .label = "Change stamina…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.conds", .accent = HUD_ACCENT_VIOLET, .label = "Conditions…", .width = 150 },
};
static const HudElement QUICK[] = {
    { .type = HUD_BUTTON, .key = "sh.hp", .accent = HUD_ACCENT_RED, .label = "Change HP…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.st", .accent = HUD_ACCENT_GREEN, .label = "Change stamina…", .width = 150 },
    { .type = HUD_BUTTON, .key = "sh.delete", .accent = HUD_ACCENT_RED, .label = "Delete…", .width = 120 },
};
static const HudElement STATUS[] = { { .type = HUD_LABEL, .key = "sh.status", .width = 476, .lines = 2 } };
static const HudElement GM_BUTTONS[] = {
    { .type = HUD_BUTTON, .key = "sh.picture", .accent = HUD_ACCENT_BLUE, .label = "Change picture…", .width = 150 },
    { .type = HUD_LABEL, .key = "sh.gap", .width = 10 },
    { .type = HUD_BUTTON, .key = "sh.revert", .accent = HUD_ACCENT_GREY, .label = "Revert", .width = 100 },
    { .type = HUD_BUTTON, .key = "sh.apply", .accent = HUD_ACCENT_GREEN, .label = "Apply", .width = 100 },
};
static const HudElement OWNER_BUTTONS[] = {
    { .type = HUD_LABEL, .key = "sh.gap", .width = 10 },
    { .type = HUD_BUTTON, .key = "sh.revert", .accent = HUD_ACCENT_GREY, .label = "Revert", .width = 100 },
    { .type = HUD_BUTTON, .key = "sh.apply", .accent = HUD_ACCENT_GREEN, .label = "Apply", .width = 100 },
};
static const HudElement VIEW_BUTTONS[] = {
    { .type = HUD_LABEL, .key = "sh.gap", .width = 10 },
    { .type = HUD_BUTTON, .key = "sh.close", .accent = HUD_ACCENT_GREEN, .label = "Close", .width = 100 },
};
static const HudRow GM_ROWS[] = { ROW(HEAD),    ROW(NAMEROW), ROW(OWNERROW), ROW(PARTYROW),
                                  ROW(SIZEROW), ROW(ATTRS),   ROW(NUMS1),    ROW(NUMS2),
                                  ROW(QUICK),   ROW(CONDROW), ROW(STATUS),   ROW(GM_BUTTONS) };
static const HudRow OWNER_ROWS[] = { ROW(HEAD), ROW(NAMEROW), ROW(STATS), ROW(OWNER_QUICK), ROW(STATUS),
                                     ROW(OWNER_BUTTONS) };
static const HudRow VIEW_ROWS[] = { ROW(HEAD), ROW(STATS), ROW(CONDROW), ROW(VIEW_BUTTONS) };
#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

typedef enum { SHEET_GM, SHEET_OWNER, SHEET_VIEW } SheetMode;

static SheetDraft D;
static SheetMode mode;
static char error[HUD_LABEL_MAX]; /* a sheet_draft_ops reason: longer than HUD_TEXT_MAX */
static char title[CHAR_NAME_MAX + 16];

uint32_t sheet_ui_character(void) { return panel_find(SHEET_PANEL) ? D.id : 0; }
bool sheet_ui_dirty(void) { return panel_find(SHEET_PANEL) && D.dirty != 0; }

static bool owns(const Entity *e) {
    return e && e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0;
}
static SheetMode mode_for(const Entity *e) {
    if (!session_is_client()) return SHEET_GM;
    return owns(e) ? SHEET_OWNER : SHEET_VIEW;
}

static void header(const Entity *e, char *out, size_t cap) {
    char name[CHAR_NAME_MAX + 16];
    entity_display_name(e, name, sizeof(name));
    int size = e->size - SIZE_MIN;
    const char *sz = size >= 0 && size < CC_NSIZES ? CC_SIZE_NAMES[size] : "?";
    int n = snprintf(out, cap, "%s · %s\nOwner: %s · %s%s\nHP %d/%d (%s)", name, sz,
                     e->owner[0] ? e->owner : "nobody", e->party[0] ? "Party: " : "No party", e->party,
                     e->health, e->maxHealth, hp_stage_name(hp_stage(e->health, e->maxHealth)));
    if (e->maxStamina > 0 && n > 0 && (size_t)n < cap)
        snprintf(out + n, cap - (size_t)n, " · Stamina %d/%d", e->stamina, e->maxStamina);
}

static void stats_text(const Entity *e, char *out, size_t cap) {
    snprintf(out, cap,
             "STR %d · AGI %d · COG %d · SPI %d\nMax HP %d · Max stamina %d · Speed %d\nInitiative %d · ET %d",
             e->attr[ATTR_STR], e->attr[ATTR_AGI], e->attr[ATTR_COG], e->attr[ATTR_SPI], e->maxHealth, e->maxStamina,
             e->speed, e->initiative, e->evasion);
}

static void publish(Panel *p) {
    Entity *e = entity_by_id(D.id);
    if (!e || e->type != ENTITY_CHARACTER || !hud_can_see(e)) { /* deleted, a new table, or no longer visible */
        panel_close(p);
        return;
    }
    if (mode_for(e) != mode) { /* e.g. the GM gave it away while a player had it open */
        mode = mode_for(e);
        panel_set_rows(p, mode == SHEET_GM ? GM_ROWS : mode == SHEET_OWNER ? OWNER_ROWS : VIEW_ROWS,
                       mode == SHEET_GM ? N(GM_ROWS) : mode == SHEET_OWNER ? N(OWNER_ROWS) : N(VIEW_ROWS));
    }
    sheet_draft_refresh(&D, e);
    char t[HUD_LABEL_MAX];
    hud_set_image("sh.pic", e->image);
    header(e, t, sizeof(t));
    hud_set_label("sh.head", t);
    hud_set_textfield("sh.name", D.name);
    hud_set_textfield("sh.owner", D.owner);
    hud_set_textfield("sh.party", D.party);
    hud_set_button("sh.parties", "Parties…", true, NULL);
    hud_set_button("sh.players", "Players…", true, NULL);
    hud_set_choice("sh.size", CC_SIZE_NAMES, CC_SIZE_HINTS, CC_NSIZES, D.size - SIZE_MIN);
    static const char *const ATTR_LABELS[ATTR_COUNT] = { "STR", "AGI", "COG", "SPI" };
    for (int a = 0; a < ATTR_COUNT; a++) hud_set_stepper(ATTR_KEYS[a], ATTR_LABELS[a], D.attr[a], ATTR_MIN, ATTR_MAX);
    for (int n = 0; n < SHEET_NUMS; n++) hud_set_textfield(NUM_KEYS[n], D.num[n]);
    stats_text(e, t, sizeof(t));
    hud_set_label("sh.stats", t);
    hud_set_label("sh.status", error[0] ? error : D.dirty ? "Changes not applied yet" : "");
    hud_set_button("sh.picture", "Change picture…", true, NULL);
    hud_set_button("sh.revert", "Revert", D.dirty != 0, "Nothing changed");
    hud_set_button("sh.apply", "Apply", D.dirty != 0, "Nothing changed");
    hud_set_button("sh.close", "Close", true, NULL);
    hud_set_button("sh.hp", "Change HP…", true, NULL);
    hud_set_button("sh.st", "Change stamina…", e->maxStamina > 0, "No stamina");
    hud_set_button("sh.delete", "Delete…", true, NULL);
    char ct[HUD_TEXT_MAX];
    snprintf(ct, sizeof(ct), "Conditions (%d)…", e->conds.count);
    hud_set_button("sh.conds", ct, true, NULL);
}

static void apply(void) {
    Op ops[SHEET_OPS_MAX];
    int n = sheet_draft_ops(&D, ops, error, sizeof(error));
    if (n < 0) return;
    error[0] = '\0';
    bool ok = true;
    for (int i = 0; i < n; i++) {
        if (ok) ok = ops_submit(&ops[i]) == OPR_OK; /* stop at the first refusal */
        op_free(&ops[i]);
    }
    if (ok) {
        uint32_t id = D.id;
        sheet_draft_open(&D, entity_by_id(id)); /* applied: the fields follow the character again */
        D.id = id;
    }
    /* refused: ops_submit logged why (a toast shows it); the draft stays */
}

/* ---- leaving with changes ---- */

static uint32_t next_id; /* the sheet to open after "Discard"; 0 = only close */

static void discard_answer(bool ok, void *ctx) {
    if (!ok) return; /* Keep editing */
    D.dirty = 0;
    panel_close_id(SHEET_PANEL);
    if (next_id) sheet_ui_open(next_id);
}

static void ask_discard(uint32_t then_open) {
    char name[CHAR_NAME_MAX + 16], text[HUD_LABEL_MAX];
    Entity *e = entity_by_id(D.id);
    if (e) entity_display_name(e, name, sizeof(name));
    else snprintf(name, sizeof(name), "this character");
    snprintf(text, sizeof(text), "Discard the changes to %s?", name);
    next_id = then_open;
    dialog_confirm("Unapplied changes", text, "Discard", "Keep editing", discard_answer, NULL);
}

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
        snprintf(t, sizeof(t), "%.*s · %.12s", PLAYER_NAME_MAX - 1, owners[i].name, owners[i].colorName);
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
        snprintf(t, sizeof(t), "%.*s (%d)", CHAR_NAME_MAX - 1, parties[i].name, parties[i].count);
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

void sheet_ui_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    switch (ev->type) {
    case HUD_EV_TEXT:
        if (!strcmp(k, "sh.name")) sheet_draft_set_name(&D, ev->text);
        if (!strcmp(k, "sh.owner")) sheet_draft_set_owner(&D, ev->text);
        if (!strcmp(k, "sh.party")) sheet_draft_set_party(&D, ev->text);
        for (int n = 0; n < SHEET_NUMS; n++)
            if (!strcmp(k, NUM_KEYS[n])) sheet_draft_set_num(&D, (SheetNum)n, ev->text);
        error[0] = '\0';
        break;
    case HUD_EV_CHOICE:
        if (!strcmp(k, "sh.size")) sheet_draft_set_size(&D, SIZE_MIN + ev->value);
        break;
    case HUD_EV_STEP:
        for (int a = 0; a < ATTR_COUNT; a++)
            if (!strcmp(k, ATTR_KEYS[a])) sheet_draft_step_attr(&D, a, ev->value);
        break;
    case HUD_EV_BUTTON:
        if (!strcmp(k, "sh.apply")) apply();
        else if (!strcmp(k, "sh.revert")) {
            uint32_t id = D.id;
            sheet_draft_open(&D, entity_by_id(id));
            D.id = id;
            error[0] = '\0';
        } else if (!strcmp(k, "sh.picture")) gfx_request_icon(D.id);
        else if (!strcmp(k, "sh.players")) owners_open();
        else if (!strcmp(k, "sh.parties")) parties_open();
        else if (!strcmp(k, "sh.delete")) cmd_confirm_delete_character(D.id);
        else if (!strcmp(k, "sh.hp") || !strcmp(k, "sh.st")) {
            HudRect r;
            if (panel_part_rect(SHEET_PANEL, k, &r))
                quick_ui_open(D.id, k[4] == 'h' ? QUICK_HP : QUICK_STAMINA, r.x, r.y + r.h + 4);
        }
        else if (!strcmp(k, "sh.conds")) {
            HudRect r;
            if (panel_part_rect(SHEET_PANEL, k, &r)) cond_ui_open(D.id, r.x, r.y + r.h + 4);
        }
        else if (!strcmp(k, "sh.close")) { /* Close, Esc and ✕ */
            if (D.dirty) ask_discard(0);
            else panel_close_id(SHEET_PANEL);
        }
        break;
    default:
        break;
    }
}

static void on_event(Panel *p, const HudEvent *ev) { sheet_ui_event(ev); }

void sheet_ui_open(uint32_t id) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER || !hud_can_see(e)) return;
    if (panel_find(SHEET_PANEL) && D.id != id && D.dirty) {
        ask_discard(id);
        return;
    }
    if (panel_find(SHEET_PANEL) && D.id == id) return; /* already showing it: keep the draft */
    sheet_draft_open(&D, e);
    error[0] = '\0';
    mode = mode_for(e);
    entity_display_name(e, title, sizeof(title));
    PanelDef def = { .id = SHEET_PANEL, .place = HUD_PLACE_AT, .x = 100000, .y = 40, .title = title,
                     .closable = true, .defaultKey = "sh.apply", .cancelKey = "sh.close", .publish = publish,
                     .on_event = on_event };
    def.rows = mode == SHEET_GM ? GM_ROWS : mode == SHEET_OWNER ? OWNER_ROWS : VIEW_ROWS;
    def.nrows = mode == SHEET_GM ? N(GM_ROWS) : mode == SHEET_OWNER ? N(OWNER_ROWS) : N(VIEW_ROWS);
    panel_open(&def);
}
