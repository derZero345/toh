/* The Settings dialog (see settings_ui.h). */
#include "settings_ui.h"

#include "app.h"
#include "commands.h"
#include "panel.h"
#include "settings.h"
#include "toast.h"

#include <stdio.h>
#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
#define NAME(k, text) { .type = HUD_LABEL, .key = (k), .label = (text), .width = 130 }

static const HudElement THEME[] = {
    NAME("set.l.theme", "Theme"), { .type = HUD_CHOICE, .key = "set.theme", .accent = HUD_ACCENT_BLUE, .width = 520 },
};
static const HudElement UI[] = {
    NAME("set.l.ui", "UI size"), { .type = HUD_STEPPER, .key = "set.ui", .accent = HUD_ACCENT_BLUE, .width = 160 },
};
static const HudElement HUDROW[] = {
    NAME("set.l.hud", "HUD"), { .type = HUD_CHOICE, .key = "set.hud", .accent = HUD_ACCENT_BLUE, .width = 220 },
};
static const HudElement TOASTS[] = {
    NAME("set.l.toasts", "Pop-up messages"),
    { .type = HUD_CHOICE, .key = "set.toasts", .accent = HUD_ACCENT_BLUE, .width = 220 },
};
static const HudElement COORDS[] = {
    NAME("set.l.coords", "Tile coordinates"),
    { .type = HUD_CHOICE, .key = "set.coords", .accent = HUD_ACCENT_BLUE, .width = 220 },
};
static const HudElement BUTTONS[] = {
    { .type = HUD_BUTTON, .key = "set.clear", .accent = HUD_ACCENT_GREY, .label = "Clear log", .width = 120 },
    { .type = HUD_LABEL, .key = "set.gap", .width = 20 }, /* flex: pushes Close to the right */
    { .type = HUD_BUTTON, .key = "set.close", .accent = HUD_ACCENT_GREEN, .label = "Close", .width = 120 },
};
static const HudRow ROWS[] = { ROW(THEME), ROW(UI), ROW(HUDROW), ROW(TOASTS), ROW(COORDS), ROW(BUTTONS) };

static bool main_hud_visible(void) {
    HudSurface *prev = hud_select(NULL);
    bool v = hud_visible();
    hud_select(prev);
    return v;
}

static void publish(Panel *p) {
    const char *themes[HUD_MAX_CHOICES];
    char names[HUD_MAX_CHOICES][16];
    int n = gh->nthemes < HUD_MAX_CHOICES ? gh->nthemes : HUD_MAX_CHOICES;
    for (int i = 0; i < n; i++) { /* "dark" → "Dark" */
        snprintf(names[i], sizeof(names[i]), "%s", gh->themes[i].name);
        if (names[i][0] >= 'a' && names[i][0] <= 'z') names[i][0] = (char)(names[i][0] - 32);
        themes[i] = names[i];
    }
    hud_set_choice("set.theme", themes, NULL, n, gh->currentTheme);
    hud_set_stepper("set.ui", "", gfx_ui_scale_steps(), GFX_UI_SCALE_MIN, GFX_UI_SCALE_MAX);
    static const char *const SHOWN[] = { "Shown", "Hidden" }, *const ONOFF[] = { "On", "Off" },
                             *const OFFON[] = { "Off", "On" };
    hud_set_choice("set.hud", SHOWN, NULL, 2, main_hud_visible() ? 0 : 1);
    hud_set_choice("set.toasts", ONOFF, NULL, 2, toast_enabled() ? 0 : 1);
    hud_set_choice("set.coords", OFFON, NULL, 2, gh->debugMode ? 1 : 0);
    hud_set_button("set.clear", "Clear log", true, NULL);
    hud_set_button("set.close", "Close", true, NULL);
}

void settings_ui_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.theme")) {
        if (ev->value >= 0 && ev->value < gh->nthemes) cmd_theme_set(gh->themes[ev->value].name);
    } else if (ev->type == HUD_EV_STEP && !strcmp(k, "set.ui")) {
        gfx_change_ui_scale(ev->value);
    } else if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.hud")) {
        cmd_hud(ev->value == 0);
    } else if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.toasts")) {
        toast_set_enabled(ev->value == 0);
        if (!settings_set("toasts", ev->value == 0 ? "on" : "off"))
            console_log("Could not save the setting to %s", settings_path());
    } else if (ev->type == HUD_EV_CHOICE && !strcmp(k, "set.coords")) {
        if ((ev->value == 1) != gh->debugMode) cmd_debug_toggle();
    } else if (ev->type == HUD_EV_BUTTON && !strcmp(k, "set.clear")) {
        cmd_clear();
    }
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "set.close")) panel_close(p);
    else settings_ui_event(ev);
}

void settings_ui_open(void) {
    if (panel_find(SETTINGS_PANEL)) return;
    PanelDef def = { .id = SETTINGS_PANEL, .rows = ROWS, .nrows = 6, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Settings", .closable = true, .defaultKey = "set.close", .cancelKey = "set.close",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}
