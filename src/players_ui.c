/* The Players and Bans panels (see players_ui.h). */
#include "players_ui.h"

#include "app.h"
#include "commands.h"
#include "dialog.h"
#include "panel.h"
#include "session_chip.h"

#include <stdio.h>
#include <string.h>

#define MAXP 64 /* more than can be at a table */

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

static HudElement small_button(const char *key, const char *label, int width) {
    return (HudElement){ .type = HUD_BUTTON, .key = key, .accent = HUD_ACCENT_GREY, .label = label, .width = width };
}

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
        e[k++] = small_button("pl.prev", "<", 40);
        e[k++] = (HudElement){ .type = HUD_LABEL, .key = "pl.page", .width = 120 };
        e[k++] = small_button("pl.next", ">", 40);
    } else {
        e[k++] = (HudElement){ .type = HUD_LABEL, .key = "pl.gap", .width = 20 };
    }
    if (gm) e[k++] = small_button("pl.bans", "Bans…", 100);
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
        belems[nbrows][k++] = small_button("ban.prev", "<", 40);
        belems[nbrows][k++] = small_button("ban.next", ">", 40);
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
