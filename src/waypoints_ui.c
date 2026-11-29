/* Waypoints without the console (see waypoints_ui.h). */
#include "waypoints_ui.h"

#include "app.h"
#include "commands.h"
#include "dialog.h"
#include "panel.h"
#include "session.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the list ---- */

static const char *const GO_KEYS[WAYPOINTS_PAGE] = { "wp.0.go", "wp.1.go", "wp.2.go", "wp.3.go",
                                                     "wp.4.go", "wp.5.go", "wp.6.go", "wp.7.go" };
static const char *const DEL_KEYS[WAYPOINTS_PAGE] = { "wp.0.del", "wp.1.del", "wp.2.del", "wp.3.del",
                                                      "wp.4.del", "wp.5.del", "wp.6.del", "wp.7.del" };

static HudElement elems[WAYPOINTS_PAGE + 4][4];
static HudRow rows[WAYPOINTS_PAGE + 4];
static int page, shown = -1; /* shown: the layout_key the rows were built for; -1 = none */
static char row_text[8], col_text[8], status[64];

static bool gm(void) { return !session_is_client(); }
static int pages(void) {
    int n = gh->waypoints.count;
    return n == 0 ? 1 : (n + WAYPOINTS_PAGE - 1) / WAYPOINTS_PAGE;
}
int waypoints_ui_page(void) { return page; }

/* The rows for n entries on this page: the buttons, the page row (more than one page), Go to, the status line. */
static int build(int n, bool with_pages) {
    int r = 0;
    if (n == 0) {
        elems[r][0] = (HudElement){ .type = HUD_LABEL, .key = "wp.none", .width = 420, .lines = 2 };
        rows[r] = (HudRow){ elems[r], 1 };
        r++;
    }
    for (int i = 0; i < n; i++) {
        elems[r][0] = (HudElement){ .type = HUD_BUTTON, .key = GO_KEYS[i], .accent = HUD_ACCENT_BLUE,
                                    .width = gm() ? 320 : 420 };
        int k = 1;
        if (gm())
            elems[r][k++] = (HudElement){ .type = HUD_BUTTON, .key = DEL_KEYS[i], .accent = HUD_ACCENT_RED,
                                          .label = "Delete", .width = 90 };
        rows[r] = (HudRow){ elems[r], k };
        r++;
    }
    if (with_pages) {
        elems[r][0] = (HudElement){ .type = HUD_BUTTON, .key = "wp.prev", .accent = HUD_ACCENT_GREY, .label = "<",
                                    .width = 50 };
        elems[r][1] = (HudElement){ .type = HUD_LABEL, .key = "wp.page", .width = 140 };
        elems[r][2] = (HudElement){ .type = HUD_BUTTON, .key = "wp.next", .accent = HUD_ACCENT_GREY, .label = ">",
                                    .width = 50 };
        rows[r] = (HudRow){ elems[r], 3 };
        r++;
    }
    elems[r][0] = (HudElement){ .type = HUD_LABEL, .key = "wp.l.go", .label = "Go to row", .width = 110 };
    elems[r][1] = (HudElement){ .type = HUD_TEXTFIELD, .key = "wp.row", .accent = HUD_ACCENT_GOLD, .label = "row",
                                .width = 70, .max_len = 6 };
    elems[r][2] = (HudElement){ .type = HUD_TEXTFIELD, .key = "wp.col", .accent = HUD_ACCENT_GOLD,
                                .label = "column", .width = 70, .max_len = 6 };
    elems[r][3] = (HudElement){ .type = HUD_BUTTON, .key = "wp.go", .accent = HUD_ACCENT_GREEN, .label = "Go",
                                .width = 70 };
    rows[r] = (HudRow){ elems[r], 4 };
    r++;
    elems[r][0] = (HudElement){ .type = HUD_LABEL, .key = "wp.status", .width = 420 };
    rows[r] = (HudRow){ elems[r], 1 };
    r++;
    return r;
}

static int on_page(void) {
    int n = gh->waypoints.count - page * WAYPOINTS_PAGE;
    return n < 0 ? 0 : n > WAYPOINTS_PAGE ? WAYPOINTS_PAGE : n;
}

/* what the rows depend on, as one number: the entries on the page, the GM's Delete column, the page row */
static int layout_key(void) { return on_page() + (gm() ? 100 : 0) + (pages() > 1 ? 1000 : 0); }

static void publish(Panel *p) {
    if (page >= pages()) page = pages() - 1;
    int n = on_page();
    if (layout_key() != shown) { /* a waypoint came or went, or the GM role changed: other rows */
        shown = layout_key();
        panel_set_rows(p, rows, build(n, pages() > 1));
    }
    hud_set_label("wp.none",
                  gm() ? "No waypoints yet: right click a tile, then Make a waypoint here" : "No waypoints yet");
    for (int i = 0; i < n; i++) {
        const Waypoint *w = &gh->waypoints.items[page * WAYPOINTS_PAGE + i];
        char t[HUD_TEXT_MAX];
        snprintf(t, sizeof(t), "%s [%d|%d]", w->name, w->tile.row, w->tile.col);
        hud_set_button(GO_KEYS[i], t, true, NULL);
        hud_set_button(DEL_KEYS[i], "Delete", true, NULL);
    }
    char t[32];
    snprintf(t, sizeof(t), "Page %d of %d", page + 1, pages());
    hud_set_label("wp.page", t);
    hud_set_button("wp.prev", "<", page > 0, "First page");
    hud_set_button("wp.next", ">", page + 1 < pages(), "Last page");
    hud_set_textfield("wp.row", row_text);
    hud_set_textfield("wp.col", col_text);
    hud_set_button("wp.go", "Go", true, NULL);
    hud_set_label("wp.status", status);
}

static bool whole(const char *s, int *out) {
    while (isspace((unsigned char)*s)) s++;
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s) return false;
    while (isspace((unsigned char)*end)) end++;
    if (*end || v < -100000 || v > 100000) return false;
    *out = (int)v;
    return true;
}

static char deleting[WAYPOINT_NAME_MAX];

static void delete_answer(bool ok, void *ctx) {
    if (ok) cmd_waypoint_delete(deleting);
}

void waypoints_ui_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_TEXT) {
        if (!strcmp(k, "wp.row")) snprintf(row_text, sizeof(row_text), "%s", ev->text);
        else if (!strcmp(k, "wp.col")) snprintf(col_text, sizeof(col_text), "%s", ev->text);
        status[0] = '\0';
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "wp.prev") && page > 0) page--;
    else if (!strcmp(k, "wp.next") && page + 1 < pages()) page++;
    else if (!strcmp(k, "wp.go")) {
        int r, c;
        if (whole(row_text, &r) && whole(col_text, &c)) gfx_center_on((Hex){ r, c });
        else snprintf(status, sizeof(status), "Row and column are whole numbers");
    } else
        for (int i = 0; i < on_page(); i++) {
            const Waypoint *w = &gh->waypoints.items[page * WAYPOINTS_PAGE + i];
            if (!strcmp(k, GO_KEYS[i])) gfx_center_on(w->tile);
            else if (!strcmp(k, DEL_KEYS[i]) && gm()) {
                char text[WAYPOINT_NAME_MAX + 32];
                snprintf(deleting, sizeof(deleting), "%s", w->name);
                snprintf(text, sizeof(text), "Delete the waypoint %s?", w->name);
                dialog_confirm("Delete a waypoint", text, "Delete", "Cancel", delete_answer, NULL);
            }
        }
}

static void on_event(Panel *p, const HudEvent *ev) { waypoints_ui_event(ev); }
static void on_close(Panel *p) { shown = -1; }

void waypoints_ui_open(void) {
    if (panel_find(WAYPOINTS_PANEL)) return;
    page = 0;
    status[0] = '\0';
    shown = layout_key();
    int nrows = build(on_page(), pages() > 1);
    PanelDef def = { .id = WAYPOINTS_PANEL, .rows = rows, .nrows = nrows, .place = HUD_PLACE_CENTER,
                     .title = "Waypoints", .closable = true, .defaultKey = "wp.go", .publish = publish,
                     .on_event = on_event, .on_close = on_close };
    panel_open(&def);
}

/* ---- the name dialog ---- */

static const HudElement N_FIELD[] = {
    { .type = HUD_LABEL, .key = "wn.l", .label = "Name", .width = 80 },
    { .type = HUD_TEXTFIELD, .key = "wn.name", .accent = HUD_ACCENT_GOLD, .label = "Camp", .width = 260,
      .max_len = WAYPOINT_NAME_MAX - 1 },
};
static const HudElement N_STATUS[] = { { .type = HUD_LABEL, .key = "wn.status", .width = 350 } };
static const HudElement N_BUTTONS[] = {
    { .type = HUD_LABEL, .key = "wn.gap", .width = 130 },
    { .type = HUD_BUTTON, .key = "wn.cancel", .accent = HUD_ACCENT_GREY, .label = "Cancel", .width = 100 },
    { .type = HUD_BUTTON, .key = "wn.ok", .accent = HUD_ACCENT_GREEN, .label = "Create", .width = 100 },
};
static const HudRow N_ROWS[] = { { N_FIELD, 2 }, { N_STATUS, 1 }, { N_BUTTONS, 3 } };

static Hex name_tile;
static char name_text[WAYPOINT_NAME_MAX];
static bool name_focus;

bool waypoints_ui_name_moves(void) { return cmd_find_waypoint(name_text) != NULL; }

static void name_publish(Panel *p) {
    const char *why = cmd_waypoint_name_problem(name_text);
    char t[96];
    if (!name_text[0]) snprintf(t, sizeof(t), "On [%d|%d]", name_tile.row, name_tile.col);
    else if (why) snprintf(t, sizeof(t), "%s", why);
    else if (waypoints_ui_name_moves())
        snprintf(t, sizeof(t), "Moves %s to [%d|%d]", cmd_find_waypoint(name_text)->name, name_tile.row,
                 name_tile.col);
    else snprintf(t, sizeof(t), "A new waypoint on [%d|%d]", name_tile.row, name_tile.col);
    hud_set_label("wn.status", t);
    hud_set_textfield("wn.name", name_text);
    hud_set_button("wn.cancel", "Cancel", true, NULL);
    hud_set_button("wn.ok", waypoints_ui_name_moves() ? "Move" : "Create", why == NULL,
                   name_text[0] ? why : "Type a name");
    if (name_focus) {
        hud_focus("wn.name");
        name_focus = false;
    }
}

void waypoints_ui_name_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_TEXT && !strcmp(k, "wn.name")) {
        snprintf(name_text, sizeof(name_text), "%s", ev->text);
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "wn.cancel")) panel_close_id(WAYPOINT_NAME_PANEL);
    else if (!strcmp(k, "wn.ok") && !cmd_waypoint_name_problem(name_text) && cmd_waypoint_set(name_text, name_tile))
        panel_close_id(WAYPOINT_NAME_PANEL);
}

static void name_on_event(Panel *p, const HudEvent *ev) { waypoints_ui_name_event(ev); }

void waypoints_ui_name_open(Hex tile) {
    name_tile = tile;
    name_text[0] = '\0';
    name_focus = true;
    PanelDef def = { .id = WAYPOINT_NAME_PANEL, .rows = N_ROWS, .nrows = 3, .place = HUD_PLACE_CENTER,
                     .modal = true, .title = "Make a waypoint", .closable = true, .defaultKey = "wn.ok",
                     .cancelKey = "wn.cancel", .publish = name_publish, .on_event = name_on_event };
    panel_open(&def);
}
