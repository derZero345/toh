/* Panels (see panel.h): a stack of HUD surfaces, their events and their input. No game state. */
#include "panel.h"

#include "draw.h"

#include <stdio.h>
#include <string.h>

struct Panel {
    bool used; /* the slot holds a panel */
    bool open; /* in the stack; a closed panel is freed by panel_flush */
    PanelDef def;
    char id[PANEL_ID_MAX], title[HUD_TEXT_MAX];
    HudSurface *surface;
};

static Panel slots[PANEL_MAX];
static Panel *stack[PANEL_MAX]; /* bottom to top */
static int depth;
static HudScreen screen = { 800, 600, 600, 0, 1 };
static Panel *pressed; /* got the left press that is still held */

/* the events surfaces sent while selected, for panel_flush */
typedef struct {
    Panel *p;
    HudEvent ev;
    char text[HUD_FIELD_MAX];
} Queued;
static Queued queue[PANEL_QUEUE];
static int nqueue;
static Panel *routing; /* the panel whose surface is selected while it takes input */

static void on_surface_event(const HudEvent *ev) {
    if (!routing || nqueue == PANEL_QUEUE) return;
    Queued *q = &queue[nqueue++];
    q->p = routing;
    q->ev = *ev;
    if (ev->text) {
        snprintf(q->text, sizeof(q->text), "%s", ev->text);
        q->ev.text = q->text;
    }
}

/* Selects p's surface (its events are queued for p) until leave. */
typedef struct {
    HudSurface *prev;
    Panel *routing;
} Sel;
static Sel enter(Panel *p) {
    Sel s = { hud_select(p->surface), routing };
    routing = p;
    return s;
}
static void leave(Sel s) {
    hud_select(s.prev);
    routing = s.routing;
}

/* the stack as it is now, for loops whose handlers may change it */
static int snapshot(Panel *out[PANEL_MAX]) {
    memcpy(out, stack, sizeof(stack[0]) * (size_t)depth);
    return depth;
}

Panel *panel_find(const char *id) {
    for (int i = 0; id && i < depth; i++)
        if (strcmp(stack[i]->id, id) == 0) return stack[i];
    return NULL;
}

const char *panel_id(const Panel *p) { return p ? p->id : ""; }
void *panel_ctx(const Panel *p) { return p ? p->def.ctx : NULL; }
bool panel_any_open(void) { return depth > 0; }

bool panel_any_modal(void) {
    for (int i = 0; i < depth; i++)
        if (stack[i]->def.modal) return true;
    return false;
}

void panel_close(Panel *p) {
    if (!p || !p->open) return;
    p->open = false;
    for (int i = 0; i < depth; i++)
        if (stack[i] == p) {
            memmove(&stack[i], &stack[i + 1], sizeof(stack[0]) * (size_t)(depth - i - 1));
            depth--;
            break;
        }
    if (pressed == p) pressed = NULL;
    if (p->def.on_close) p->def.on_close(p);
}

void panel_close_id(const char *id) { panel_close(panel_find(id)); }

void panel_close_all(void) {
    while (depth > 0) panel_close(stack[depth - 1]);
}

Panel *panel_open(const PanelDef *def) {
    panel_close(panel_find(def->id));
    Panel *p = NULL;
    for (int i = 0; i < PANEL_MAX && !p; i++)
        if (!slots[i].used) p = &slots[i];
    if (!p || depth == PANEL_MAX) return NULL;
    HudSurface *s = hud_surface_new(def->rows, def->nrows);
    if (!s) return NULL;
    *p = (Panel){ .used = true, .open = true, .def = *def, .surface = s };
    snprintf(p->id, sizeof(p->id), "%s", def->id ? def->id : "");
    snprintf(p->title, sizeof(p->title), "%s", def->title ? def->title : "");
    p->def.id = p->id;
    p->def.title = p->title;
    HudSurface *prev = hud_select(s);
    hud_set_event_handler(on_surface_event);
    hud_set_placement(def->place, def->x, def->y);
    hud_set_screen(&screen);
    hud_select(prev);
    stack[depth++] = p;
    return p;
}

void panel_set_rows(Panel *p, const HudRow *rows, int n) {
    if (!p || !p->open) return;
    p->def.rows = rows;
    p->def.nrows = n;
    Sel s = enter(p);
    hud_use_config(rows, n);
    leave(s);
}

void panel_set_screen(const HudScreen *s) { screen = *s; }

/* ---- events ---- */

static bool button_enabled(Panel *p, const char *key) {
    Sel s = enter(p);
    const HudValue *v = hud_value(key);
    bool on = v && v->type == HUD_BUTTON && v->button.enabled;
    leave(s);
    return on;
}

static void press(Panel *p, const char *key) {
    HudEvent ev = { .type = HUD_EV_BUTTON, .key = key };
    if (p->def.on_event) p->def.on_event(p, &ev);
}

static void cancel(Panel *p) {
    if (p->def.cancelKey) press(p, p->def.cancelKey);
    else panel_close(p);
}

static void dispatch(Panel *p, const HudEvent *ev) {
    if (ev->type == HUD_EV_TARGET_CLOSED) { /* the tab's ✕ */
        cancel(p);
        return;
    }
    if (ev->type == HUD_EV_SUBMIT && p->def.defaultKey) { /* Enter in a text field */
        if (button_enabled(p, p->def.defaultKey)) press(p, p->def.defaultKey);
        return;
    }
    if (p->def.on_event) p->def.on_event(p, ev);
}

void panel_flush(void) {
    for (int i = 0; i < nqueue; i++) /* handlers run with no panel selected, so nothing is queued meanwhile */
        if (queue[i].p->open) dispatch(queue[i].p, &queue[i].ev);
    nqueue = 0;
    for (int i = 0; i < PANEL_MAX; i++)
        if (slots[i].used && !slots[i].open) {
            hud_surface_free(slots[i].surface);
            slots[i] = (Panel){ 0 };
        }
}

/* ---- frame ---- */

void panel_update(bool blur) {
    Panel *list[PANEL_MAX];
    int n = snapshot(list);
    for (int i = 0; i < n; i++) {
        Panel *p = list[i];
        if (!p->open) continue; /* a publish before it closed it */
        Sel s = enter(p);
        hud_set_screen(&screen);
        hud_begin_frame();
        if (p->title[0]) hud_set_target(p->title, "", p->def.closable);
        if (blur || i != n - 1) hud_blur(); /* only the top panel keeps a focused field */
        if (p->def.publish) p->def.publish(p);
        leave(s);
    }
    panel_flush();
}

void panel_draw(void) {
    for (int i = 0; i < depth; i++) {
        Panel *p = stack[i];
        if (p->def.modal) dr_fill_rect(0, 0, screen.winW, screen.winH, HUD_THEME.modalDim);
        Sel s = enter(p);
        hud_draw();
        leave(s);
    }
}

bool panel_part_rect(const char *id, const char *part, HudRect *out) {
    Panel *p = panel_find(id);
    if (!p) return false;
    Sel s = enter(p);
    bool ok = hud_part_rect(part, out);
    leave(s);
    return ok;
}

/* ---- input ---- */

bool panel_mouse_down(float x, float y) {
    Panel *list[PANEL_MAX];
    int n = snapshot(list);
    pressed = NULL;
    for (int i = n - 1; i >= 0; i--) {
        Sel s = enter(list[i]);
        bool took = hud_mouse_down(x, y);
        leave(s);
        if (took) {
            pressed = list[i];
            break;
        }
    }
    panel_flush();
    return pressed != NULL;
}

bool panel_mouse_up(float x, float y) {
    Panel *p = pressed;
    pressed = NULL;
    if (!p || !p->open) return false;
    Sel s = enter(p);
    hud_mouse_up(x, y);
    leave(s);
    panel_flush();
    return true;
}
