/* The conditions popups (see cond_ui.h). */
#include "cond_ui.h"

#include "app.h"
#include "cond_request.h"
#include "conditions.h"
#include "ops.h"
#include "panel.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* ---- the Conditions card ---- */

static const char *const L_KEYS[CONDITIONS_MAX] = { "cd.l.0", "cd.l.1", "cd.l.2", "cd.l.3", "cd.l.4",
                                                    "cd.l.5", "cd.l.6", "cd.l.7", "cd.l.8", "cd.l.9" };
static const char *const S_KEYS[CONDITIONS_MAX] = { "cd.s.0", "cd.s.1", "cd.s.2", "cd.s.3", "cd.s.4",
                                                    "cd.s.5", "cd.s.6", "cd.s.7", "cd.s.8", "cd.s.9" };
static const char *const X_KEYS[CONDITIONS_MAX] = { "cd.x.0", "cd.x.1", "cd.x.2", "cd.x.3", "cd.x.4",
                                                    "cd.x.5", "cd.x.6", "cd.x.7", "cd.x.8", "cd.x.9" };
_Static_assert(CONDITIONS_MAX == 10, "one key per row");

static const HudElement HEAD[] = { { .type = HUD_LABEL, .key = "cd.head", .width = 400, .lines = 2 } };
static HudElement cond_el[CONDITIONS_MAX][3];
static HudElement foot_el[3];
static HudRow rows[CONDITIONS_MAX + 2]; /* the header, a row per condition, the buttons: HUD_MAX_ROWS */

static struct {
    uint32_t id;
    int n, defs[CONDITIONS_MAX]; /* what the rows were built for */
    bool can;
} U;

static void add_open(float x, float y);

static int build(const Entity *e, bool can) {
    int r = 0;
    rows[r++] = (HudRow){ HEAD, 1 };
    U.n = e->conds.count;
    U.can = can;
    for (int i = 0; i < U.n; i++) {
        const ConditionDef *d = cond_def(e->conds.items[i].def);
        bool value = d && d->kind == COND_VALUE;
        U.defs[i] = e->conds.items[i].def;
        int k = 0;
        cond_el[i][k++] = (HudElement){ .type = HUD_LABEL, .key = L_KEYS[i], .width = 190 };
        if (can && value)
            cond_el[i][k++] = (HudElement){ .type = HUD_STEPPER, .key = S_KEYS[i], .accent = HUD_ACCENT_VIOLET,
                                            .width = 112 };
        if (can)
            cond_el[i][k++] = (HudElement){ .type = HUD_BUTTON, .key = X_KEYS[i], .accent = HUD_ACCENT_RED,
                                            .label = "Remove", .width = 82 };
        rows[r++] = (HudRow){ cond_el[i], k };
    }
    int k = 0;
    if (can)
        foot_el[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cd.add", .accent = HUD_ACCENT_VIOLET,
                                     .label = "Add…", .width = 120 };
    foot_el[k++] = (HudElement){ .type = HUD_LABEL, .key = "cd.gap", .width = 10 };
    foot_el[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cd.close", .accent = HUD_ACCENT_GREEN,
                                 .label = "Close", .width = 90 };
    rows[r++] = (HudRow){ foot_el, k };
    return r;
}

static bool changed(const Entity *e, bool can) {
    if (U.n != e->conds.count || U.can != can) return true;
    for (int i = 0; i < U.n; i++)
        if (U.defs[i] != e->conds.items[i].def) return true;
    return false;
}

static void publish(Panel *p) {
    Entity *e = entity_by_id(U.id);
    if (!e || e->type != ENTITY_CHARACTER) {
        panel_close(p);
        return;
    }
    bool can = cond_may_change(e);
    if (changed(e, can)) panel_set_rows(p, rows, build(e, can));
    char t[HUD_LABEL_MAX];
    cond_list_text(e, t, sizeof(t));
    hud_set_label("cd.head", t);
    for (int i = 0; i < e->conds.count; i++) {
        const Condition *c = &e->conds.items[i];
        cond_text(c, t, sizeof(t));
        hud_set_label(L_KEYS[i], t);
        hud_set_stepper(S_KEYS[i], "", c->value, 1, COND_VALUE_MAX);
        hud_set_button(X_KEYS[i], "Remove", true, NULL);
    }
    const char *why = cond_def_count() == 0                 ? "There are no conditions to add"
                      : e->conds.count >= CONDITIONS_MAX ? ops_result_text(OPR_TOO_MANY_CONDITIONS)
                                                         : NULL;
    hud_set_button("cd.add", "Add…", why == NULL, why);
    hud_set_button("cd.close", "Close", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    (void)p;
    const char *k = ev->key ? ev->key : "";
    Entity *e = entity_by_id(U.id);
    if (!e) return;
    for (int i = 0; i < e->conds.count; i++) {
        Condition c = e->conds.items[i];
        if (ev->type == HUD_EV_STEP && !strcmp(k, S_KEYS[i])) {
            int v = c.value + ev->value;
            if (v >= 1 && v <= COND_VALUE_MAX) cond_set_request(U.id, c.def, v, c.target);
            return;
        }
        if (ev->type == HUD_EV_BUTTON && !strcmp(k, X_KEYS[i])) {
            cond_set_request(U.id, c.def, 0, c.target);
            return;
        }
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "cd.add")) {
        HudRect r;
        if (panel_part_rect(COND_PANEL, "cd.add", &r)) add_open(r.x, r.y + r.h + 4);
    } else if (!strcmp(k, "cd.close")) {
        panel_close_id(COND_PANEL);
    }
}

void cond_ui_open(uint32_t id, float x, float y) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER) return;
    U.id = id;
    PanelDef def = { .id = COND_PANEL, .rows = rows, .nrows = build(e, cond_may_change(e)), .place = HUD_PLACE_AT,
                     .x = x, .y = y, .title = "Conditions", .closable = true, .cancelKey = "cd.close",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}

/* ---- the gain popup: the value, or the character it points at ---- */

#define TARGETS_MAX 24 /* 8 rows of 3 */
static const char *const T_KEYS[TARGETS_MAX] = {
    "cg.t.0",  "cg.t.1",  "cg.t.2",  "cg.t.3",  "cg.t.4",  "cg.t.5",  "cg.t.6",  "cg.t.7",
    "cg.t.8",  "cg.t.9",  "cg.t.10", "cg.t.11", "cg.t.12", "cg.t.13", "cg.t.14", "cg.t.15",
    "cg.t.16", "cg.t.17", "cg.t.18", "cg.t.19", "cg.t.20", "cg.t.21", "cg.t.22", "cg.t.23",
};
static const HudElement G_HEAD[] = { { .type = HUD_LABEL, .key = "cg.head", .width = 430 } };
static const HudElement G_VALUE[] = { { .type = HUD_STEPPER, .key = "cg.n", .accent = HUD_ACCENT_VIOLET,
                                        .width = 160 } };
static const HudElement G_AT[] = { { .type = HUD_LABEL, .key = "cg.at", .width = 430 } };
static HudElement g_targets[TARGETS_MAX];
static HudElement g_foot[3];
static HudRow g_rows[HUD_MAX_ROWS];

static struct {
    uint32_t id;
    int def, value, ntargets;
    uint32_t targets[TARGETS_MAX];
} G;

static int by_name(const void *a, const void *b) {
    char na[CHAR_NAME_MAX + 16], nb[CHAR_NAME_MAX + 16];
    entity_display_name(entity_by_id(*(const uint32_t *)a), na, sizeof(na));
    entity_display_name(entity_by_id(*(const uint32_t *)b), nb, sizeof(nb));
    return strcasecmp(na, nb);
}

static void gain_publish(Panel *p) {
    Entity *e = entity_by_id(G.id);
    const ConditionDef *d = cond_def(G.def);
    if (!e || !d) {
        panel_close(p);
        return;
    }
    char name[CHAR_NAME_MAX + 16], t[HUD_LABEL_MAX];
    entity_display_name(e, name, sizeof(name));
    snprintf(t, sizeof(t), "%s gains %s", name, d->name);
    hud_set_label("cg.head", t);
    hud_set_stepper("cg.n", "Value", G.value, 1, COND_VALUE_MAX);
    hud_set_label("cg.at", G.ntargets ? "Pointed at:" : "No other character on the table");
    for (int i = 0; i < G.ntargets; i++) {
        const Entity *te = entity_by_id(G.targets[i]);
        char tn[CHAR_NAME_MAX + 16] = "(deleted)";
        if (te) entity_display_name(te, tn, sizeof(tn));
        hud_set_button(T_KEYS[i], tn, te != NULL, "That character no longer exists");
    }
    hud_set_button("cg.ok", "Add", true, NULL);
    hud_set_button("cg.cancel", "Cancel", true, NULL);
}

static void gain_event(Panel *p, const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_STEP && !strcmp(k, "cg.n")) {
        int v = G.value + ev->value;
        if (v >= 1 && v <= COND_VALUE_MAX) G.value = v;
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(k, "cg.cancel")) {
        panel_close(p);
        return;
    }
    uint32_t target = 0;
    bool go = !strcmp(k, "cg.ok");
    for (int i = 0; i < G.ntargets && !go; i++)
        if (!strcmp(k, T_KEYS[i])) {
            target = G.targets[i];
            go = true;
        }
    if (!go) return;
    uint32_t id = G.id;
    int def = G.def, value = G.value;
    panel_close(p);
    cond_gain_request(id, def, value, target); /* may ask questions first */
}

static void gain_open(int def, float x, float y) {
    const ConditionDef *d = cond_def(def);
    if (!d) return;
    G.id = U.id;
    G.def = def;
    G.value = 1;
    G.ntargets = 0;
    if (d->pointed) { /* every other character, by name; the first TARGETS_MAX */
        DA(uint32_t) all = { 0 };
        for (int i = 0; i < gh->entities.count; i++) {
            const Entity *t = gh->entities.items[i];
            if (t->type == ENTITY_CHARACTER && t->id != G.id) da_push(&all, t->id);
        }
        if (all.count > 1) qsort(all.items, (size_t)all.count, sizeof(uint32_t), by_name);
        for (int i = 0; i < all.count && G.ntargets < TARGETS_MAX; i++) G.targets[G.ntargets++] = all.items[i];
        da_free(&all);
    }
    int r = 0, k = 0;
    g_rows[r++] = (HudRow){ G_HEAD, 1 };
    if (d->kind == COND_VALUE) g_rows[r++] = (HudRow){ G_VALUE, 1 };
    if (d->pointed) {
        g_rows[r++] = (HudRow){ G_AT, 1 };
        for (int i = 0; i < G.ntargets; i++)
            g_targets[i] = (HudElement){ .type = HUD_BUTTON, .key = T_KEYS[i], .accent = HUD_ACCENT_BLUE,
                                         .label = "", .width = 140 };
        for (int i = 0; i < G.ntargets; i += 3)
            g_rows[r++] = (HudRow){ &g_targets[i], G.ntargets - i < 3 ? G.ntargets - i : 3 };
    } else {
        g_foot[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cg.ok", .accent = HUD_ACCENT_GREEN, .label = "Add",
                                    .width = 90 };
    }
    g_foot[k++] = (HudElement){ .type = HUD_LABEL, .key = "cg.gap", .width = 10 };
    g_foot[k++] = (HudElement){ .type = HUD_BUTTON, .key = "cg.cancel", .accent = HUD_ACCENT_GREY,
                                .label = "Cancel", .width = 90 };
    g_rows[r++] = (HudRow){ g_foot, k };
    PanelDef pd = { .id = COND_GAIN_PANEL, .rows = g_rows, .nrows = r, .place = HUD_PLACE_AT, .x = x, .y = y,
                    .title = "Add a condition", .closeOnOutside = true,
                    .defaultKey = d->pointed ? NULL : "cg.ok", .cancelKey = "cg.cancel",
                    .publish = gain_publish, .on_event = gain_event };
    panel_open(&pd);
}

/* ---- the Add popup: one button per condition, 3 per row ---- */

#define ADD_COLS 3
static const char *const A_KEYS[COND_DEFS_MAX] = {
    "ca.0",  "ca.1",  "ca.2",  "ca.3",  "ca.4",  "ca.5",  "ca.6",  "ca.7",  "ca.8",  "ca.9",  "ca.10",
    "ca.11", "ca.12", "ca.13", "ca.14", "ca.15", "ca.16", "ca.17", "ca.18", "ca.19", "ca.20", "ca.21",
    "ca.22", "ca.23", "ca.24", "ca.25", "ca.26", "ca.27", "ca.28", "ca.29", "ca.30", "ca.31", "ca.32",
};
_Static_assert(COND_DEFS_MAX == 33, "one key per condition");
static HudElement add_el[COND_DEFS_MAX];
static HudRow add_rows[(COND_DEFS_MAX + ADD_COLS - 1) / ADD_COLS];

static void add_publish(Panel *p) {
    (void)p;
    for (int i = 0; i < cond_def_count() && i < COND_DEFS_MAX; i++)
        hud_set_button(A_KEYS[i], cond_def(i)->name, true, NULL);
}

static void add_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    for (int i = 0; i < cond_def_count() && i < COND_DEFS_MAX; i++)
        if (!strcmp(ev->key, A_KEYS[i])) {
            HudRect r = { 0 };
            panel_part_rect(COND_ADD_PANEL, "panel", &r);
            panel_close(p);
            gain_open(i, r.x, r.y);
            return;
        }
}

static void add_open(float x, float y) {
    int n = cond_def_count() < COND_DEFS_MAX ? cond_def_count() : COND_DEFS_MAX;
    if (n == 0) return;
    for (int i = 0; i < n; i++)
        add_el[i] = (HudElement){ .type = HUD_BUTTON, .key = A_KEYS[i], .accent = HUD_ACCENT_VIOLET,
                                  .label = cond_def(i)->name, .width = 140 };
    int nr = 0;
    for (int i = 0; i < n; i += ADD_COLS) add_rows[nr++] = (HudRow){ &add_el[i], n - i < ADD_COLS ? n - i : ADD_COLS };
    PanelDef def = { .id = COND_ADD_PANEL, .rows = add_rows, .nrows = nr, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .title = "Add a condition", .closeOnOutside = true, .publish = add_publish,
                     .on_event = add_event };
    panel_open(&def);
}
