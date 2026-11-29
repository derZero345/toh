/* The wall tool's strip (see wall_ui.h). */
#include "wall_ui.h"

#include "app.h"
#include "panel.h"
#include "wall_tool.h"

#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const HudElement TOP[] = {
    { .type = HUD_IMAGE, .key = "wt.pic", .width = 48 },
    { .type = HUD_LABEL, .key = "wt.help", .width = 200, .lines = 2 },
};
static const HudElement BUTTON[] = {
    { .type = HUD_BUTTON, .key = "wt.change", .accent = HUD_ACCENT_BLUE, .label = "Change picture…", .width = 256 },
};
static const HudRow ROWS[] = { ROW(TOP), ROW(BUTTON) };

static void publish(Panel *p) {
    hud_set_image("wt.pic", wall_tool_brush());
    hud_set_label("wt.help", wall_tool_brush() ? "Right drag: paint\nShift: erase" : "No picture yet\nRight click: choose one");
    hud_set_button("wt.change", "Change picture…", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    if (!strcmp(ev->key, "wt.change")) gfx_request_wall_picture();
    else if (!strcmp(ev->key, "wt.esc")) { /* Esc: the stroke, else the tool */
        if (wall_tool_active()) wall_tool_cancel();
        else io_select_tool_mode(DRAG_MODE);
    }
}

void wall_ui_update(bool shown, float x, float y) {
    bool open = panel_find(WALL_STRIP_PANEL) != NULL;
    if (!shown) {
        if (open) panel_close_id(WALL_STRIP_PANEL);
        return;
    }
    if (open) return;
    PanelDef def = { .id = WALL_STRIP_PANEL, .rows = ROWS, .nrows = 2, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .cancelKey = "wt.esc", .publish = publish, .on_event = on_event };
    panel_open(&def);
}
