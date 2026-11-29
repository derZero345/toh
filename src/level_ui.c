/* The Level tool's strip (see level_ui.h). */
#include "level_ui.h"

#include "app.h"
#include "level_tool.h"
#include "panel.h"

#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const HudElement MODE[] = {
    { .type = HUD_CHOICE, .key = "lt.mode", .accent = HUD_ACCENT_BLUE, .width = 256 },
};
static const HudElement LEVEL[] = {
    { .type = HUD_LABEL, .key = "lt.l.level", .label = "Level", .width = 70 },
    { .type = HUD_STEPPER, .key = "lt.level", .accent = HUD_ACCENT_BLUE, .width = 180 },
};
static const HudElement HELP[] = {
    { .type = HUD_LABEL, .key = "lt.help", .width = 256, .lines = 3 },
};
static const HudRow ROWS[] = { ROW(MODE), ROW(LEVEL), ROW(HELP) };

static void publish(Panel *p) {
    (void)p;
    static const char *const MODES[] = { "Set", "Raise / lower" };
    hud_set_choice("lt.mode", MODES, NULL, 2, level_tool_mode() == LEVEL_TOOL_RAISE ? 1 : 0);
    hud_set_stepper("lt.level", "", level_tool_brush(), LEVEL_MIN, LEVEL_MAX);
    hud_set_label("lt.help", level_tool_mode() == LEVEL_TOOL_SET
                                 ? "Right drag: set to the level\nShift: back to 0\nCtrl + right click: pick a level"
                                 : "Right drag: 1 level up\nShift + right drag: 1 down");
}

void level_ui_event(const HudEvent *ev) {
    if (!ev->key) return;
    if (ev->type == HUD_EV_CHOICE && !strcmp(ev->key, "lt.mode")) {
        level_tool_set_mode(ev->value == 1 ? LEVEL_TOOL_RAISE : LEVEL_TOOL_SET);
    } else if (ev->type == HUD_EV_STEP && !strcmp(ev->key, "lt.level")) {
        level_tool_set_brush(level_tool_brush() + ev->value);
    } else if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "lt.esc")) { /* Esc: the stroke, else the tool */
        if (level_tool_active()) level_tool_cancel();
        else io_select_tool_mode(DRAG_MODE);
    }
}

static void on_event(Panel *p, const HudEvent *ev) {
    (void)p;
    level_ui_event(ev);
}

void level_ui_update(bool shown, float x, float y) {
    bool open = panel_find(LEVEL_STRIP_PANEL) != NULL;
    if (!shown) {
        if (open) panel_close_id(LEVEL_STRIP_PANEL);
        return;
    }
    if (open) return;
    PanelDef def = { .id = LEVEL_STRIP_PANEL, .rows = ROWS, .nrows = 3, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .cancelKey = "lt.esc", .publish = publish, .on_event = on_event };
    panel_open(&def);
}
