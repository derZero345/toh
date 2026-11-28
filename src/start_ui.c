/* The start screen (see start_ui.h). */
#include "start_ui.h"

#include "app.h"
#include "panel.h"
#include "session_ui.h"
#include "settings_ui.h"

#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
#define BIG(k, text, acc) { .type = HUD_BUTTON, .key = (k), .accent = (acc), .label = (text), .width = 300 }

static const HudElement INTRO[] = { { .type = HUD_LABEL, .key = "start.intro", .width = 300, .lines = 4 } };
static const HudElement PLAY[] = { BIG("start.play", "Play", HUD_ACCENT_GREEN) };
static const HudElement HOST[] = { BIG("start.host", "Host a table…", HUD_ACCENT_BLUE) };
static const HudElement JOIN[] = { BIG("start.join", "Join a table…", HUD_ACCENT_BLUE) };
static const HudElement LOAD[] = { BIG("start.load", "Load a table…", HUD_ACCENT_GREY) };
static const HudElement SETTINGS[] = { BIG("start.settings", "Settings…", HUD_ACCENT_GREY) };
static const HudRow ROWS[] = { ROW(INTRO), ROW(PLAY), ROW(HOST), ROW(JOIN), ROW(LOAD), ROW(SETTINGS) };

static void publish(Panel *p) {
    hud_set_label("start.intro", "Play on this computer, host a table for your players, or join someone's table. "
                                 "To quit, type :q in the console.");
    hud_set_button("start.play", "Play", true, NULL);
    hud_set_button("start.host", "Host a table…", true, NULL);
    hud_set_button("start.join", "Join a table…", true, NULL);
    hud_set_button("start.load", "Load a table…", true, NULL);
    hud_set_button("start.settings", "Settings…", true, NULL);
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
    } else if (!strcmp(ev->key, "start.settings")) {
        settings_ui_open(); /* on top; closing it goes back to the start screen */
    }
}

void start_ui_open(void) {
    PanelDef def = { .id = START_PANEL, .rows = ROWS, .nrows = 6, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Tales of Honor", .defaultKey = "start.play", .cancelKey = "start.play",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}

void start_ui_close(void) { panel_close_id(START_PANEL); }
