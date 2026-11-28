/* The Controls help (see help_ui.h). */
#include "help_ui.h"

#include "help_text.h"
#include "panel.h"

#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const HudElement TABS[] = {
    { .type = HUD_CHOICE, .key = "help.tabs", .accent = HUD_ACCENT_BLUE, .width = HELP_WIDTH },
};
static const HudElement TEXT[] = {
    { .type = HUD_LABEL, .key = "help.text", .width = HELP_WIDTH, .lines = HUD_MAX_LABEL_LINES },
};
static const HudElement BUTTONS[] = {
    { .type = HUD_LABEL, .key = "help.gap", .width = 20 }, /* flex: pushes Close to the right */
    { .type = HUD_BUTTON, .key = "help.close", .accent = HUD_ACCENT_GREEN, .label = "Close", .width = 120 },
};
static const HudRow ROWS[] = { ROW(TABS), ROW(TEXT), ROW(BUTTONS) };

static int page;

int help_ui_page(void) { return page; }

static void publish(Panel *p) {
    const char *names[HELP_PAGES];
    for (int i = 0; i < HELP_PAGES; i++) names[i] = help_page_name(i);
    hud_set_choice("help.tabs", names, NULL, HELP_PAGES, page);
    hud_set_label("help.text", help_page_text(page));
    hud_set_button("help.close", "Close", true, NULL);
}

void help_ui_event(const HudEvent *ev) {
    if (ev->type == HUD_EV_CHOICE && ev->key && !strcmp(ev->key, "help.tabs") && ev->value >= 0 &&
        ev->value < HELP_PAGES)
        page = ev->value;
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "help.close")) panel_close(p);
    else help_ui_event(ev);
}

void help_ui_open(void) {
    if (panel_find(HELP_PANEL)) return;
    PanelDef def = { .id = HELP_PANEL, .rows = ROWS, .nrows = 3, .place = HUD_PLACE_CENTER, .modal = true,
                     .title = "Controls", .closable = true, .defaultKey = "help.close", .cancelKey = "help.close",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}
