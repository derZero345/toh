/* Host and Join dialogs (see session_ui.h). */
#include "session_ui.h"

#include "app.h"
#include "netmsg.h"
#include "panel.h"
#include "session.h"
#include "start_ui.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
#define LBL(k, text) { .type = HUD_LABEL, .key = (k), .label = (text), .width = 100 }
#define GAP(k) { .type = HUD_LABEL, .key = (k), .width = 20 } /* flex and empty: pushes the buttons right */
#define BTN(k, text, acc) { .type = HUD_BUTTON, .key = (k), .accent = (acc), .label = (text), .width = 120 }

/* ---- Host ---- */

static const HudElement H_NAME[] = {
    LBL("host.l.name", "Your name"),
    { .type = HUD_TEXTFIELD, .key = "host.name", .accent = HUD_ACCENT_GOLD, .label = "Your name", .width = 230,
      .max_len = PLAYER_NAME_MAX - 1 },
};
static const HudElement H_HOW[] = {
    LBL("host.l.how", "Players join"),
    { .type = HUD_CHOICE, .key = "host.how", .accent = HUD_ACCENT_BLUE, .width = 230 },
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
    else {
        const char *note = session_host_note();
        snprintf(text, sizeof(text), "Players join with this code (it is in your clipboard):\n%s%s%s", code,
                 note[0] ? "\n" : "", note);
    }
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

void session_ui_host_show_code(void) {
    if (!session_is_host()) return;
    session_ui_host_open();
    Panel *p = panel_find(HOST_PANEL);
    if (!p) return;
    H.waiting = true;
    panel_set_rows(p, H_WAIT, 2);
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
static const HudElement J_STATUS[] = { { .type = HUD_LABEL, .key = "join.status", .width = 408, .lines = 3 } };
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
    char failed[HUD_LABEL_MAX];
    snprintf(failed, sizeof(failed), "Could not join: %s",
             session_end_reason()[0] ? session_end_reason() : "see the messages.");
    hud_set_label("join.status", J.joining  ? "Joining…"
                                 : J.failed ? failed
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
