/* The session chip (see session_chip.h). */
#include "session_chip.h"

#include "app.h"
#include "dialog.h"
#include "netmsg.h"
#include "panel.h"
#include "players_ui.h"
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

static const HudElement M_PLAYERS[] = {
    { .type = HUD_BUTTON, .key = "chip.players", .accent = HUD_ACCENT_BLUE, .label = "Players…", .width = 200 },
};
static const HudElement M_CODE[] = {
    { .type = HUD_BUTTON, .key = "chip.code", .accent = HUD_ACCENT_BLUE, .label = "Show the join code", .width = 200 },
};
static const HudElement M_STOP[] = {
    { .type = HUD_BUTTON, .key = "chip.stop", .accent = HUD_ACCENT_RED, .label = "Stop hosting…", .width = 200 },
};
static const HudElement M_LEAVE[] = {
    { .type = HUD_BUTTON, .key = "chip.leave", .accent = HUD_ACCENT_RED, .label = "Leave the table…", .width = 200 },
};
static const HudRow HOST_MENU[] = { ROW(M_PLAYERS), ROW(M_CODE), ROW(M_STOP) };
static const HudRow CLIENT_MENU[] = { ROW(M_PLAYERS), ROW(M_LEAVE) };

static void menu_publish(Panel *p) {
    char code[JOINCODE_MAX_LEN];
    hud_set_button("chip.players", "Players…", true, NULL);
    hud_set_button("chip.code", "Show the join code", session_join_code(code, sizeof(code)), "No join code yet");
    hud_set_button("chip.stop", "Stop hosting…", true, NULL);
    hud_set_button("chip.leave", "Leave the table…", true, NULL);
}

static void menu_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    panel_close(p);
    if (!strcmp(ev->key, "chip.players")) players_ui_open();
    else if (!strcmp(ev->key, "chip.code")) session_ui_host_show_code();
    else if (!strcmp(ev->key, "chip.stop")) session_chip_stop_hosting();
    else if (!strcmp(ev->key, "chip.leave")) session_chip_leave();
}

static void open_menu(void) {
    HudRect chip;
    if (!panel_part_rect(SESSION_CHIP_PANEL, "panel", &chip)) return;
    bool host = session_is_host();
    PanelDef def = { .id = SESSION_CHIP_MENU, .rows = host ? HOST_MENU : CLIENT_MENU, .nrows = host ? 3 : 2,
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
    .id = SESSION_CHIP_PANEL, .rows = CHIP_ROWS, .nrows = 1, .place = HUD_PLACE_AT, .x = 100000, .y = 0, .passive = true,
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
