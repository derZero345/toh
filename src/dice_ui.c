/* The dice tray (see dice_ui.h). */
#include "dice_ui.h"

#include "app.h"
#include "commands.h"
#include "panel.h"

#include <stdio.h>
#include <string.h>

static const int SIDES[] = { 4, 6, 8, 10, 12, 20, 100 };
#define NDICE ((int)(sizeof(SIDES) / sizeof(SIDES[0])))
static const char *const DIE_KEYS[NDICE] = { "dt.d4", "dt.d6", "dt.d8", "dt.d10", "dt.d12", "dt.d20", "dt.d100" };
static const char *const DIE_LABELS[NDICE] = { "d4", "d6", "d8", "d10", "d12", "d20", "d100" };
static const char *const RECENT_KEYS[DICE_HISTORY_MAX] = { "dt.r0", "dt.r1", "dt.r2", "dt.r3", "dt.r4" };

static int count = 1, mod;
static char text[64], status[96];

#define B(k, l, w) { .type = HUD_BUTTON, .key = k, .accent = HUD_ACCENT_BLUE, .label = l, .width = w }
static const HudElement STEPS[] = { /* a label, then the stepper (as in the Settings dialog) */
    { .type = HUD_LABEL, .key = "dt.l.count", .label = "Count", .width = 60 },
    { .type = HUD_STEPPER, .key = "dt.count", .accent = HUD_ACCENT_BLUE, .width = 100 },
    { .type = HUD_LABEL, .key = "dt.l.mod", .label = "Modifier", .width = 80 },
    { .type = HUD_STEPPER, .key = "dt.mod", .accent = HUD_ACCENT_BLUE, .width = 100 },
};
static const HudElement DICE[] = { B("dt.d4", "d4", 46),   B("dt.d6", "d6", 46),   B("dt.d8", "d8", 46),
                                   B("dt.d10", "d10", 50), B("dt.d12", "d12", 50), B("dt.d20", "d20", 50),
                                   B("dt.d100", "d100", 58) };
static const HudElement FREE[] = {
    { .type = HUD_TEXTFIELD, .key = "dt.text", .label = "e.g. 3d6+2", .width = 260, .max_len = 30 },
    B("dt.roll", "Roll", 70),
};
static const HudElement STATUS[] = { { .type = HUD_LABEL, .key = "dt.status", .width = 340 } };
static const HudElement RECENT_TITLE[] = { { .type = HUD_LABEL, .key = "dt.recent", .width = 340 } };
static const HudElement R0[] = { { .type = HUD_LABEL, .key = "dt.r0", .width = 340 } };
static const HudElement R1[] = { { .type = HUD_LABEL, .key = "dt.r1", .width = 340 } };
static const HudElement R2[] = { { .type = HUD_LABEL, .key = "dt.r2", .width = 340 } };
static const HudElement R3[] = { { .type = HUD_LABEL, .key = "dt.r3", .width = 340 } };
static const HudElement R4[] = { { .type = HUD_LABEL, .key = "dt.r4", .width = 340 } };
static const HudRow ROWS[] = { { STEPS, 4 }, { DICE, NDICE }, { FREE, 2 }, { STATUS, 1 }, { RECENT_TITLE, 1 },
                               { R0, 1 },    { R1, 1 },       { R2, 1 },  { R3, 1 },     { R4, 1 } };

static void roll(const char *spec) {
    snprintf(status, sizeof(status), "%s", cmd_roll(spec) ? "" : CMD_ROLL_SYNTAX);
}

static void publish(Panel *p) {
    (void)p;
    hud_set_stepper("dt.count", "", count, 1, 20);
    hud_set_stepper("dt.mod", "", mod, -20, 20);
    for (int i = 0; i < NDICE; i++) hud_set_button(DIE_KEYS[i], DIE_LABELS[i], true, NULL);
    hud_set_textfield("dt.text", text);
    hud_set_button("dt.roll", "Roll", true, NULL);
    hud_set_label("dt.status", status);
    hud_set_label("dt.recent", dice_history_count() ? "Recent" : "No rolls yet");
    for (int i = 0; i < DICE_HISTORY_MAX; i++) {
        const char *l = dice_history_get(i);
        hud_set_label(RECENT_KEYS[i], l ? l : "");
    }
}

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

void dice_ui_event(const HudEvent *ev) {
    if (!ev->key) return;
    if (ev->type == HUD_EV_STEP) {
        if (!strcmp(ev->key, "dt.count")) count = clamp(count + ev->value, 1, 20);
        if (!strcmp(ev->key, "dt.mod")) mod = clamp(mod + ev->value, -20, 20);
    } else if (ev->type == HUD_EV_TEXT && !strcmp(ev->key, "dt.text")) {
        snprintf(text, sizeof(text), "%s", ev->text);
    } else if (ev->type == HUD_EV_SUBMIT && !strcmp(ev->key, "dt.text")) {
        roll(text);
    } else if (ev->type == HUD_EV_BUTTON) {
        if (!strcmp(ev->key, "dt.roll")) roll(text);
        for (int i = 0; i < NDICE; i++)
            if (!strcmp(ev->key, DIE_KEYS[i])) {
                char spec[32];
                if (mod) snprintf(spec, sizeof(spec), "%dd%d%+d", count, SIDES[i], mod);
                else snprintf(spec, sizeof(spec), "%dd%d", count, SIDES[i]);
                roll(spec);
            }
    }
}

static void on_event(Panel *p, const HudEvent *ev) {
    (void)p;
    dice_ui_event(ev);
}

bool dice_ui_open(void) { return panel_find(DICE_PANEL) != NULL; }

const char *dice_ui_status(void) { return status; }

void dice_ui_toggle(void) {
    if (dice_ui_open()) {
        panel_close_id(DICE_PANEL);
        return;
    }
    status[0] = '\0';
    int strip_h = gh->winH - console_panel_rect().h;
    Rect r = toolbox_dice_rect(&gh->toolbox, strip_h);
    PanelDef def = { .id = DICE_PANEL, .rows = ROWS, .nrows = (int)(sizeof(ROWS) / sizeof(ROWS[0])),
                     .place = HUD_PLACE_AT, .x = (float)gh->toolbox.size + 8, .y = (float)r.y,
                     .title = "Dice", .closable = true, .publish = publish, .on_event = on_event };
    panel_open(&def);
}
