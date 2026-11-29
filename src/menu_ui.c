/* The ☰ menu (see menu_ui.h): its data, and the two popups built from it. */
#include "menu_ui.h"

#include "app.h"
#include "commands.h"
#include "dialog.h"
#include "help_ui.h"
#include "netmsg.h"
#include "panel.h"
#include "parties_ui.h"
#include "players_ui.h"
#include "session.h"
#include "session_chip.h"
#include "session_ui.h"
#include "settings_ui.h"
#include "waypoints_ui.h"
#include "dice_ui.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *key;                          /* "menu.<group>.<entry>" */
    const char *label;                        /* fixed text; NULL: label_fn gives it */
    void (*label_fn)(char *out, size_t cap);
    void (*run)(void);                        /* NULL: a line of text, not a button */
    const char *(*why_not)(void);             /* NULL, or returns NULL when it can be used, else the reason */
} MenuItem;

typedef struct {
    const char *key, *label;
    const MenuItem *items;
    int n;
    bool (*shown)(void); /* NULL: always */
} MenuGroup;

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define ITEM_W 230
#define GROUP_W 150

/* ---- File ---- */

void menu_file_label(char *out, size_t cap) {
    const char *path = save_current_file(), *slash = strrchr(path, '/');
    const char *name = path[0] ? (slash ? slash + 1 : path) : "Unsaved table";
    snprintf(out, cap, "%s%s", name, save_is_modified() ? " · unsaved changes" : "");
}

static void run_save(void) { save_command(NULL); }
static void run_save_as(void) { save_as_command(); }

static void load_confirmed(bool ok, void *ctx) {
    if (ok) load_command(NULL, true);
}
static void run_load(void) {
    if (save_is_modified())
        dialog_confirm("Unsaved changes", "Load another table? Your unsaved changes are lost.", "Load anyway",
                       "Cancel", load_confirmed, NULL);
    else load_command(NULL, false);
}
static const char *load_why_not(void) { return session_is_client() ? "Only the GM can load a table" : NULL; }

static const MenuItem FILE_ITEMS[] = {
    { "menu.file.name", NULL, menu_file_label, NULL, NULL },
    { "menu.file.save", "Save", NULL, run_save, NULL },
    { "menu.file.saveas", "Save as…", NULL, run_save_as, NULL },
    { "menu.file.load", "Load…", NULL, run_load, load_why_not },
};

/* ---- Session ---- */

static const char *host_why_not(void) {
    if (session_is_host()) return "You are already hosting";
    return session_is_client() ? "Leave the table first (:leave)" : NULL;
}
static const char *join_why_not(void) {
    if (session_is_host()) return "Stop hosting first (:unhost)";
    return session_is_client() ? "You are already at a table" : NULL;
}

static const char *code_why_not(void) {
    char code[JOINCODE_MAX_LEN];
    if (!session_is_host()) return "You are not hosting";
    return session_join_code(code, sizeof(code)) ? NULL : "No join code yet";
}
static const char *stop_why_not(void) { return session_is_host() ? NULL : "You are not hosting"; }
static const char *leave_why_not(void) { return session_is_client() ? NULL : "You are not at a table"; }

static const char *players_why_not(void) {
    return session_is_host() || (session_is_client() && session_ready(0)) ? NULL : "You are not at a table";
}

static const MenuItem SESSION_ITEMS[] = {
    { "menu.session.host", "Host a table…", NULL, session_ui_host_open, host_why_not },
    { "menu.session.join", "Join a table…", NULL, session_ui_join_open, join_why_not },
    { "menu.session.players", "Players…", NULL, players_ui_open, players_why_not },
    { "menu.session.code", "Show the join code", NULL, session_ui_host_show_code, code_why_not },
    { "menu.session.stop", "Stop hosting…", NULL, session_chip_stop_hosting, stop_why_not },
    { "menu.session.leave", "Leave the table…", NULL, session_chip_leave, leave_why_not },
};

/* ---- View ---- */

static bool main_hud_visible(void) {
    HudSurface *prev = hud_select(NULL);
    bool v = hud_visible();
    hud_select(prev);
    return v;
}
static void log_label(char *o, size_t c) {
    snprintf(o, c, "%s", gh->console.logView ? "Hide the log" : "Show the log");
}
static void hud_label(char *o, size_t c) {
    snprintf(o, c, "%s", main_hud_visible() ? "Hide the HUD" : "Show the HUD");
}
static void coords_label(char *o, size_t c) {
    snprintf(o, c, "%s", gh->debugMode ? "Hide tile coordinates" : "Show tile coordinates");
}
static void run_log(void) { console_toggle_log_view(); }
static void dice_label(char *o, size_t c) { snprintf(o, c, "%s", dice_ui_open() ? "Close the dice tray" : "Dice tray"); }
static void run_hud(void) { cmd_hud(-1); }
static void run_coords(void) { cmd_debug_toggle(); }
static void levels_label(char *o, size_t c) { snprintf(o, c, "%s", gh->levelView ? "Hide levels" : "Show levels"); }
static void tint_label(char *o, size_t c) {
    snprintf(o, c, "%s", gh->levelTint ? "Hide the height tint" : "Show the height tint");
}
static void run_levels(void) { cmd_level_view(-1); }
static void run_tint(void) { cmd_level_tint(-1); }

static const MenuItem VIEW[] = {
    { "menu.view.log", NULL, log_label, run_log, NULL },
    { "menu.view.dice", NULL, dice_label, dice_ui_toggle, NULL },
    { "menu.view.hud", NULL, hud_label, run_hud, NULL },
    { "menu.view.coords", NULL, coords_label, run_coords, NULL },
    { "menu.view.levels", NULL, levels_label, run_levels, NULL },
    { "menu.view.tint", NULL, tint_label, run_tint, NULL },
    { "menu.view.parties", "Parties…", NULL, parties_ui_open, NULL },
    { "menu.view.waypoints", "Waypoints…", NULL, waypoints_ui_open, NULL },
    { "menu.view.settings", "Settings…", NULL, settings_ui_open, NULL },
};

/* ---- Help ---- */

static const MenuItem HELP_ITEMS[] = {
    { "menu.help.controls", "Controls…", NULL, help_ui_open, NULL },
};

/* ---- Table (the GM): the table itself ---- */

static bool table_shown(void) { return !session_is_client(); }
static void run_delete_chars(void) { cmd_confirm_delete_all(true); }
static void run_delete_walls(void) { cmd_confirm_delete_all(false); }
static const char *chars_why_not(void) { return cmd_count(true) ? NULL : "No characters"; }
static const char *walls_why_not(void) { return cmd_count(false) ? NULL : "No walls"; }
static void run_background(void) { gfx_request_file(ACTION_BACKGROUND, NULL, 0, 0, 0, 0, 0, NULL, NULL, NULL); }
static const char *nobg_why_not(void) { return gh->backgroundImage ? NULL : "No background"; }
static void grid_label(char *o, size_t c) {
    snprintf(o, c, "%s", gh->isFlat ? "Switch to pointy hexes (unstable)" : "Switch to flat hexes (unstable)");
}
static void gm_label(char *o, size_t c) {
    snprintf(o, c, "%s", gh->gameMaster ? "Turn off GM mode (free moves)" : "Turn on GM mode (free moves)");
}
static void tm_label(char *o, size_t c) { snprintf(o, c, "%s", gh->testMode ? "Turn off test mode" : "Turn on test mode"); }
static void run_tm(void) { cmd_test_mode(-1); }
static void run_init_all(void) { cmd_init_add_all(); }
static void run_init_selected(void) { cmd_init_add_selected(); }
static const char *init_sel_why_not(void) { return gh->selectedEntities.count ? NULL : "Select something first"; }

static const MenuItem TABLE_ITEMS[] = {
    { "menu.table.chars", "Delete all characters…", NULL, run_delete_chars, chars_why_not },
    { "menu.table.walls", "Delete all walls…", NULL, run_delete_walls, walls_why_not },
    { "menu.table.bg", "Background picture…", NULL, run_background, NULL },
    { "menu.table.nobg", "Remove the background", NULL, cmd_background_remove, nobg_why_not },
    { "menu.table.grid", NULL, grid_label, cmd_grid_toggle, NULL },
    { "menu.table.gm", NULL, gm_label, cmd_game_master_toggle, NULL },
    { "menu.table.tm", NULL, tm_label, run_tm, NULL },
    { "menu.table.initall", "Initiative: add everyone", NULL, run_init_all, NULL },
    { "menu.table.initsel", "Initiative: add the selection", NULL, run_init_selected, init_sel_why_not },
};

/* ---- the groups, top to bottom ---- */

static const MenuGroup GROUPS[] = {
    { "menu.file", "File >", FILE_ITEMS, N(FILE_ITEMS), NULL },
    { "menu.session", "Session >", SESSION_ITEMS, N(SESSION_ITEMS), NULL },
    { "menu.table", "Table >", TABLE_ITEMS, N(TABLE_ITEMS), table_shown },
    { "menu.view", "View >", VIEW, N(VIEW), NULL },
    { "menu.help", "Help >", HELP_ITEMS, N(HELP_ITEMS), NULL },
};

/* ---- the panels ---- */

static HudElement root_elems[N(GROUPS)];
static HudRow root_rows[N(GROUPS)];
static const MenuGroup *root_groups[N(GROUPS)];
static int nroot;
static HudElement sub_elems[HUD_MAX_ROWS];
static HudRow sub_rows[HUD_MAX_ROWS];
static const MenuGroup *open_group;

static const MenuItem *item_of(const MenuGroup *g, const char *key) {
    for (int i = 0; g && i < g->n; i++)
        if (!strcmp(g->items[i].key, key)) return &g->items[i];
    return NULL;
}

static void publish_sub(Panel *p) {
    for (int i = 0; open_group && i < open_group->n && i < HUD_MAX_ROWS; i++) {
        const MenuItem *it = &open_group->items[i];
        char text[HUD_TEXT_MAX];
        if (it->label_fn) it->label_fn(text, sizeof(text));
        else snprintf(text, sizeof(text), "%s", it->label ? it->label : "");
        if (!it->run) {
            hud_set_label(it->key, text);
            continue;
        }
        const char *why = it->why_not ? it->why_not() : NULL;
        hud_set_button(it->key, text, why == NULL, why);
    }
}

static void on_sub_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    const MenuItem *it = item_of(open_group, ev->key);
    if (!it || !it->run) return;
    menu_ui_close(); /* first: the entry may open a dialog */
    it->run();
}

static void open_sub(const MenuGroup *g) {
    HudRect root, btn;
    if (!panel_part_rect(MENU_PANEL, "panel", &root) || !panel_part_rect(MENU_PANEL, g->key, &btn)) return;
    open_group = g;
    int n = g->n < HUD_MAX_ROWS ? g->n : HUD_MAX_ROWS;
    for (int i = 0; i < n; i++) {
        const MenuItem *it = &g->items[i];
        sub_elems[i] = it->run ? (HudElement){ .type = HUD_BUTTON, .key = it->key, .accent = HUD_ACCENT_BLUE,
                                               .label = it->label, .width = ITEM_W }
                               : (HudElement){ .type = HUD_LABEL, .key = it->key, .label = it->label, .width = ITEM_W };
        sub_rows[i] = (HudRow){ &sub_elems[i], 1 };
    }
    PanelDef def = { .id = MENU_SUB_PANEL, .rows = sub_rows, .nrows = n, .place = HUD_PLACE_AT,
                     .x = root.x + root.w + 4, .y = btn.y - HUD_THEME.padding * hud_layout_scale(),
                     .closeOnOutside = true, .publish = publish_sub, .on_event = on_sub_event };
    panel_open(&def);
}

static void publish_root(Panel *p) {
    for (int i = 0; i < nroot; i++) hud_set_button(root_groups[i]->key, root_groups[i]->label, true, NULL);
}

static void on_root_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    for (int i = 0; i < nroot; i++)
        if (!strcmp(root_groups[i]->key, ev->key)) open_sub(root_groups[i]);
}

static void on_root_close(Panel *p) { panel_close_id(MENU_SUB_PANEL); }

void menu_ui_toggle(float x, float y) {
    if (menu_ui_is_open()) {
        menu_ui_close();
        return;
    }
    nroot = 0;
    for (int i = 0; i < N(GROUPS); i++) {
        if (GROUPS[i].shown && !GROUPS[i].shown()) continue;
        root_groups[nroot] = &GROUPS[i];
        root_elems[nroot] = (HudElement){ .type = HUD_BUTTON, .key = GROUPS[i].key, .accent = HUD_ACCENT_GREY,
                                          .label = GROUPS[i].label, .width = GROUP_W };
        root_rows[nroot] = (HudRow){ &root_elems[nroot], 1 };
        nroot++;
    }
    PanelDef def = { .id = MENU_PANEL, .rows = root_rows, .nrows = nroot, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .closeOnOutside = true, .publish = publish_root, .on_event = on_root_event,
                     .on_close = on_root_close };
    panel_open(&def);
}

bool menu_ui_is_open(void) { return panel_find(MENU_PANEL) != NULL; }

void menu_ui_close(void) {
    panel_close_id(MENU_SUB_PANEL);
    panel_close_id(MENU_PANEL);
}

void menu_ui_item_label(const char *key, char *out, size_t cap) {
    out[0] = '\0';
    for (int g = 0; g < N(GROUPS); g++)
        for (int i = 0; i < GROUPS[g].n; i++) {
            const MenuItem *it = &GROUPS[g].items[i];
            if (strcmp(it->key, key)) continue;
            if (it->label_fn) it->label_fn(out, cap);
            else snprintf(out, cap, "%s", it->label ? it->label : "");
            return;
        }
}
