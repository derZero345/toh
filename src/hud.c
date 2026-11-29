/* The HUD core: published values, the config check, the layout (cached), hit-testing, input and events.
 * No game state here; see hud.h for how the parts fit together. */
#include "hud.h"

#include "draw.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    bool valid;
    /* what it was computed from */
    const HudRow *rows;
    int nrows;
    HudScreen screen;
    HudTarget target;
    HudPlacement place;
    float px, py;
    /* the result */
    float scale;
    HudRect panel, tab, close;
    bool plus;
    HudRect plusRect;
    HudRect elems[HUD_MAX_ROWS][HUD_MAX_ROW_ELEMENTS];
} Layout;

static const HudUiState UI_NONE = { .hover = -1, .press = -1, .hoverSub = -1, .pressSub = -1, .focus = -1,
                                    .keyFocus = -1, .editText = "" };

#define UI_NONE_INIT                                                                                              \
    { .hover = -1, .press = -1, .hoverSub = -1, .pressSub = -1, .focus = -1, .keyFocus = -1, .editText = "" }

struct HudSurface {
    const HudRow *rows;
    int nrows; /* -1: HUD_NROWS (rows is HUD_ROWS) */
    HudValue values[HUD_MAX_VALUES];
    int nvalues;
    HudTarget target;
    bool plus;
    HudScreen screen;
    bool visible;
    HudUiState ui;
    bool pressActive; /* a left press started on this surface and is still held */
    HudPlacement place;
    float px, py;
    Layout layout;
    /* the focused text field: its flat element index, its text and the caret (a byte offset) */
    struct { int idx; char text[HUD_FIELD_MAX]; int caret; } edit;
    bool configChecked, configOk;
    void (*handler)(const HudEvent *ev);
};

static HudSurface main_surface = {
    .rows = HUD_ROWS, .nrows = -1, .screen = { 800, 600, 600, 0, 1 }, .visible = true,
    .ui = UI_NONE_INIT, .edit = { -1, "", 0 }, .place = HUD_PLACE_BOTTOM,
};
static HudSurface *S = &main_surface; /* the selected surface */

HudSurface *hud_main(void) { return &main_surface; }
HudSurface *hud_selected(void) { return S; }

HudSurface *hud_select(HudSurface *s) {
    HudSurface *prev = S;
    S = s ? s : &main_surface;
    return prev;
}

HudSurface *hud_surface_new(const HudRow *r, int n) {
    HudSurface *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->rows = r;
    s->nrows = n;
    s->screen = main_surface.screen;
    s->visible = true;
    s->ui = UI_NONE;
    s->edit.idx = -1;
    s->place = HUD_PLACE_CENTER;
    return s;
}

void hud_surface_free(HudSurface *s) {
    if (!s || s == &main_surface) return;
    if (S == s) S = &main_surface;
    free(s);
}

void hud_set_placement(HudPlacement p, float x, float y) {
    S->place = p;
    S->px = x;
    S->py = y;
}

static int row_count(void) { return S->nrows < 0 ? HUD_NROWS : S->nrows; }

/* ---- config check ---- */

int hud_config_check(const HudRow *r, int n, char *err, size_t cap) {
    if (n < 1 || n > HUD_MAX_ROWS) {
        snprintf(err, cap, "%d rows (1 to %d)", n, HUD_MAX_ROWS);
        return -1;
    }
    int hotbars = 0;
    for (int i = 0; i < n; i++) {
        if (r[i].count < 1 || r[i].count > HUD_MAX_ROW_ELEMENTS) {
            snprintf(err, cap, "row %d has %d elements (1 to %d)", i + 1, r[i].count, HUD_MAX_ROW_ELEMENTS);
            return -1;
        }
        for (int k = 0; k < r[i].count; k++) {
            const HudElement *e = &r[i].elements[k];
            if ((int)e->type < 0 || e->type >= HUD_ELEMENT_COUNT || !HUD_COMPONENTS[e->type]) {
                snprintf(err, cap, "row %d element %d: unknown type", i + 1, k + 1);
                return -1;
            }
            if ((int)e->accent < 0 || e->accent >= HUD_ACCENT_COUNT) {
                snprintf(err, cap, "row %d element %d: unknown accent", i + 1, k + 1);
                return -1;
            }
            if (!e->key || !e->key[0] || strlen(e->key) >= HUD_KEY_MAX) {
                snprintf(err, cap, "row %d element %d: key missing or longer than %d", i + 1, k + 1,
                         HUD_KEY_MAX - 1);
                return -1;
            }
            bool sized = e->type == HUD_BUTTON || e->type == HUD_TEXTFIELD || e->type == HUD_STEPPER ||
                         e->type == HUD_CHOICE || e->type == HUD_LABEL || e->type == HUD_IMAGE;
            if (sized && !(e->width > 0)) {
                snprintf(err, cap, "row %d element %d: needs a width", i + 1, k + 1);
                return -1;
            }
            if (e->type == HUD_TEXTFIELD && (e->max_len < 0 || e->max_len > HUD_FIELD_MAX - 1)) {
                snprintf(err, cap, "row %d element %d: max_len 0 to %d", i + 1, k + 1, HUD_FIELD_MAX - 1);
                return -1;
            }
            if (e->lines < 0 || e->lines > HUD_MAX_LABEL_LINES || (e->lines > 1 && e->type != HUD_LABEL)) {
                snprintf(err, cap, "row %d element %d: lines 0 to %d, only on labels", i + 1, k + 1,
                         HUD_MAX_LABEL_LINES);
                return -1;
            }
            if (strcmp(e->key, "panel") == 0 || strcmp(e->key, "tab") == 0 || strcmp(e->key, "tab.close") == 0 ||
                strcmp(e->key, "plus") == 0) {
                snprintf(err, cap, "key \"%s\" is reserved", e->key);
                return -1;
            }
            for (int pi = 0; pi <= i; pi++)
                for (int pk = 0; pk < (pi < i ? r[pi].count : k); pk++)
                    if (strcmp(r[pi].elements[pk].key, e->key) == 0) {
                        snprintf(err, cap, "key \"%s\" is used twice", e->key);
                        return -1;
                    }
            if (e->type == HUD_HOTBAR) {
                hotbars++;
                if (e->slots < 1 || e->slots > HUD_MAX_SLOTS) {
                    snprintf(err, cap, "hotbar \"%s\" has %d slots (1 to %d)", e->key, e->slots, HUD_MAX_SLOTS);
                    return -1;
                }
            }
        }
    }
    /* "<hotbar key>.<digits>" names a slot part */
    for (int i = 0; i < n; i++)
        for (int k = 0; k < r[i].count; k++) {
            const char *key = r[i].elements[k].key;
            const char *dot = strrchr(key, '.');
            if (!dot || !dot[1] || strspn(dot + 1, "0123456789") != strlen(dot + 1)) continue;
            for (int pi = 0; pi < n; pi++)
                for (int pk = 0; pk < r[pi].count; pk++) {
                    const HudElement *hb = &r[pi].elements[pk];
                    if (hb->type == HUD_HOTBAR && strlen(hb->key) == (size_t)(dot - key) &&
                        strncmp(hb->key, key, (size_t)(dot - key)) == 0) {
                        snprintf(err, cap, "key \"%s\" is reserved", key);
                        return -1;
                    }
                }
        }
    if (hotbars > 1) {
        snprintf(err, cap, "%d hotbars (at most one: it owns the number keys)", hotbars);
        return -1;
    }
    return 0;
}

/* ---- values ---- */

void hud_begin_frame(void) {
    S->nvalues = 0;
    memset(&S->target, 0, sizeof(S->target));
    S->plus = false;
}

static HudValue *find_value(const char *key) {
    for (int i = 0; i < S->nvalues; i++)
        if (strcmp(S->values[i].key, key) == 0) return &S->values[i];
    return NULL;
}

const HudValue *hud_value(const char *key) { return find_value(key); }

/* The value under key with this type: the existing one, a cleared one if the type differs, or a new one. */
static HudValue *value_for(const char *key, HudElementType type) {
    HudValue *v = find_value(key);
    if (v && v->type == type) return v;
    if (!v) {
        if (S->nvalues == HUD_MAX_VALUES) return NULL;
        v = &S->values[S->nvalues++];
    }
    memset(v, 0, sizeof(*v));
    snprintf(v->key, sizeof(v->key), "%s", key);
    v->type = type;
    return v;
}

void hud_set_target(const char *name, const char *extra, bool can_close) {
    S->target.shown = true;
    snprintf(S->target.name, sizeof(S->target.name), "%s", name ? name : "");
    snprintf(S->target.extra, sizeof(S->target.extra), "%s", extra ? extra : "");
    S->target.canClose = can_close;
}

void hud_set_target_tip(const char *tip) { snprintf(S->target.tip, sizeof(S->target.tip), "%s", tip ? tip : ""); }
void hud_set_plus(bool shown) { S->plus = shown; }

const HudTarget *hud_target(void) { return &S->target; }

void hud_set_bar(const char *key, const HudBar *bar) {
    HudValue *v = value_for(key, HUD_BAR);
    if (v) v->bar = *bar;
}

void hud_set_pill(const char *key, const char *label, const char *value) {
    HudValue *v = value_for(key, HUD_PILL);
    if (!v) return;
    snprintf(v->pill.label, sizeof(v->pill.label), "%s", label ? label : "");
    snprintf(v->pill.value, sizeof(v->pill.value), "%s", value ? value : "");
}

void hud_set_slider(const char *key, const char *label, int value, int min, int max) {
    HudValue *v = value_for(key, HUD_SLIDER);
    if (!v) return;
    snprintf(v->slider.label, sizeof(v->slider.label), "%s", label ? label : "");
    v->slider.value = value;
    v->slider.min = min;
    v->slider.max = max;
}

void hud_set_slot(const char *key, int index, const HudSlot *slot) {
    if (index < 0 || index >= HUD_MAX_SLOTS) return;
    HudValue *v = value_for(key, HUD_HOTBAR);
    if (v) v->slots[index] = *slot;
}

bool hud_get_slot(const char *key, int index, HudSlot *out) {
    if (index < 0 || index >= HUD_MAX_SLOTS) return false;
    HudValue *v = find_value(key);
    if (!v || v->type != HUD_HOTBAR) return false;
    *out = v->slots[index];
    return true;
}

void hud_set_button(const char *key, const char *label, bool enabled, const char *why) {
    HudValue *v = value_for(key, HUD_BUTTON);
    if (!v) return;
    snprintf(v->button.label, sizeof(v->button.label), "%s", label ? label : "");
    v->button.enabled = enabled;
    snprintf(v->button.why, sizeof(v->button.why), "%s", why ? why : "");
    v->button.accent = -1;
    v->button.tip[0] = '\0';
}

void hud_set_button_accent(const char *key, HudAccent accent) {
    HudValue *v = find_value(key);
    if (v && v->type == HUD_BUTTON) v->button.accent = (int)accent;
}

void hud_set_tip(const char *key, const char *text) {
    HudValue *v = find_value(key);
    if (v && v->type == HUD_BUTTON) snprintf(v->button.tip, sizeof(v->button.tip), "%s", text ? text : "");
}

void hud_set_textfield(const char *key, const char *text) {
    HudValue *v = value_for(key, HUD_TEXTFIELD);
    if (v) snprintf(v->text.text, sizeof(v->text.text), "%s", text ? text : "");
}

void hud_set_stepper(const char *key, const char *label, int value, int min, int max) {
    HudValue *v = value_for(key, HUD_STEPPER);
    if (!v) return;
    snprintf(v->stepper.label, sizeof(v->stepper.label), "%s", label ? label : "");
    v->stepper.value = value;
    v->stepper.min = min;
    v->stepper.max = max;
}

void hud_set_choice(const char *key, const char *const *options, const char *const *hints, int n, int selected) {
    HudValue *v = value_for(key, HUD_CHOICE);
    if (!v) return;
    if (n > HUD_MAX_CHOICES) n = HUD_MAX_CHOICES;
    v->choice.count = n < 0 ? 0 : n;
    v->choice.selected = selected;
    for (int i = 0; i < v->choice.count; i++) {
        snprintf(v->choice.options[i], sizeof(v->choice.options[i]), "%s", options[i] ? options[i] : "");
        snprintf(v->choice.hints[i], sizeof(v->choice.hints[i]), "%s", hints && hints[i] ? hints[i] : "");
    }
}

void hud_set_label(const char *key, const char *text) {
    HudValue *v = value_for(key, HUD_LABEL);
    if (v) snprintf(v->label.text, sizeof(v->label.text), "%s", text ? text : "");
}

void hud_set_image(const char *key, Texture *tex) {
    HudValue *v = value_for(key, HUD_IMAGE);
    if (v) v->image.tex = tex;
}

/* ---- screen, visibility and layout ---- */

static Color border;
static bool border_set;

static int layout_count;

static void ui_reset(void) {
    S->ui = UI_NONE;
    S->pressActive = false;
    S->edit.idx = -1;
}

void hud_use_config(const HudRow *r, int n) {
    S->rows = r ? r : HUD_ROWS;
    S->nrows = r ? n : -1;
    S->configChecked = false;
    S->layout.valid = false;
    ui_reset();
}

/* Checks the config once per change; an invalid one is reported on stderr and the HUD then has no rows. */
static bool cfg(void) {
    if (!S->configChecked) {
        char err[160];
        S->configOk = hud_config_check(S->rows, row_count(), err, sizeof(err)) == 0;
        if (!S->configOk) fprintf(stderr, "HUD config: %s\n", err);
        S->configChecked = true;
    }
    return S->configOk;
}

/* the HUD takes part: shown and its config is valid */
static bool active(void) { return S->visible && cfg(); }

void hud_set_screen(const HudScreen *s) { S->screen = *s; }
bool hud_visible(void) { return S->visible; }

void hud_set_border(Color c) {
    border = c;
    border_set = true;
}

Color hud_border(void) { return border_set ? border : HUD_THEME.border; }

void hud_set_visible(bool on) {
    S->visible = on;
    ui_reset();
}

static const HudElement *element(int idx) {
    return &S->rows[idx / HUD_MAX_ROW_ELEMENTS].elements[idx % HUD_MAX_ROW_ELEMENTS];
}
static HudRect element_rect(int idx) {
    return S->layout.elems[idx / HUD_MAX_ROW_ELEMENTS][idx % HUD_MAX_ROW_ELEMENTS];
}
static const HudComponent *component(const HudElement *e) { return HUD_COMPONENTS[e->type]; }

static float row_min_width(const HudRow *row, float s) {
    float w = 0;
    for (int k = 0; k < row->count; k++) w += component(&row->elements[k])->min_width(&row->elements[k], s);
    return w + (float)(row->count - 1) * HUD_THEME.elemGap * s;
}

static float panel_width(float s) {
    float w = 0;
    for (int i = 0; i < row_count(); i++) {
        float rw = row_min_width(&S->rows[i], s);
        if (rw > w) w = rw;
    }
    return w + 2 * HUD_THEME.padding * s;
}

static void layout_compute(void) {
    const HudTheme *t = &HUD_THEME;
    int n = row_count();
    float s = S->screen.scale > 0 ? S->screen.scale : 1;
    float w = panel_width(s), avail = S->screen.winW - S->screen.left - 2 * t->margin * s;
    if (w > avail) { /* narrow window: shrink, but not below minScale */
        float s2 = avail > 0 ? s * avail / w : 0;
        s = s2 > s * t->minScale ? s2 : s * t->minScale;
        w = panel_width(s);
    }
    float inner = w - 2 * t->padding * s, h = 2 * t->padding * s, rowh[HUD_MAX_ROWS];
    for (int i = 0; i < n; i++) {
        rowh[i] = 0;
        for (int k = 0; k < S->rows[i].count; k++) {
            float eh = component(&S->rows[i].elements[k])->height(&S->rows[i].elements[k], s);
            if (eh > rowh[i]) rowh[i] = eh;
        }
        h += rowh[i] + (i > 0 ? t->rowGap * s : 0);
    }
    float side = t->plusSize * s, gap = t->elemGap * s, lo = S->screen.left + t->margin * s;
    float tab_room = S->target.shown ? (t->tabH + t->tabGap) * s : 0, x, y;
    if (S->place == HUD_PLACE_BOTTOM) {
        x = (S->screen.winW - w) / 2;
        if (x < lo) x = lo;
        if (S->plus && x < lo + side + gap) x = lo + side + gap;
        y = S->screen.bottom - t->margin * s - h;
    } else {
        if (S->place == HUD_PLACE_CENTER) {
            x = S->screen.left + (S->screen.winW - S->screen.left - w) / 2;
            y = (S->screen.bottom - h + tab_room) / 2;
        } else {
            x = S->px;
            y = S->py + tab_room;
        }
        float hi_x = S->screen.winW - t->margin * s - w, hi_y = S->screen.bottom - t->margin * s - h;
        if (x > hi_x) x = hi_x;
        if (x < lo) x = lo;
        if (y > hi_y) y = hi_y;
        if (y < t->margin * s + tab_room) y = t->margin * s + tab_room;
    }
    S->layout.panel = (HudRect){ x, y, w, h };
    S->layout.plusRect = S->plus ? (HudRect){ x - gap - side, y + h - side, side, side } : (HudRect){ 0 };
    S->layout.plus = S->plus;

    float ry = y + t->padding * s;
    for (int i = 0; i < n; i++) {
        const HudRow *row = &S->rows[i];
        float free = inner - row_min_width(row, s);
        int nflex = 0;
        for (int k = 0; k < row->count; k++) nflex += component(&row->elements[k])->flex;
        float ex = x + t->padding * s + (nflex == 0 ? free / 2 : 0); /* rows without flex elements are centred */
        for (int k = 0; k < row->count; k++) {
            const HudElement *e = &row->elements[k];
            const HudComponent *c = component(e);
            float ew = c->min_width(e, s) + (c->flex ? free / (float)nflex : 0), eh = c->height(e, s);
            S->layout.elems[i][k] = (HudRect){ ex, ry + (rowh[i] - eh) / 2, ew, eh };
            ex += ew + t->elemGap * s;
        }
        ry += rowh[i] + t->rowGap * s;
    }

    S->layout.tab = S->layout.close = (HudRect){ 0 };
    if (S->target.shown) {
        float tw = hud_tab_width(&S->target, s), th = t->tabH * s, cs = t->closeSize * s;
        float tx = x + (w - tw) / 2, hi = S->screen.winW - t->margin * s - tw, lo = S->screen.left + t->margin * s;
        if (tx > hi) tx = hi;
        if (tx < lo) tx = lo;
        S->layout.tab = (HudRect){ tx, y - t->tabGap * s - th, tw, th };
        if (S->target.canClose)
            S->layout.close = (HudRect){ S->layout.tab.x + tw - t->tabPad * s - cs, S->layout.tab.y + (th - cs) / 2, cs, cs };
    }
    S->layout.scale = s;
    S->layout.rows = S->rows;
    S->layout.nrows = n;
    S->layout.screen = S->screen;
    S->layout.target = S->target;
    S->layout.place = S->place;
    S->layout.px = S->px;
    S->layout.py = S->py;
    S->layout.valid = true;
    layout_count++;
}

static bool same_target(const HudTarget *a, const HudTarget *b) {
    return a->shown == b->shown && a->canClose == b->canClose && strcmp(a->name, b->name) == 0 &&
           strcmp(a->extra, b->extra) == 0 && strcmp(a->tip, b->tip) == 0;
}

/* Recomputes only when something the layout depends on changed. */
static void ensure_layout(void) {
    if (S->layout.valid && S->layout.rows == S->rows && S->layout.nrows == row_count() && S->layout.plus == S->plus &&
        S->layout.place == S->place && S->layout.px == S->px && S->layout.py == S->py &&
        memcmp(&S->layout.screen, &S->screen, sizeof(S->screen)) == 0 && same_target(&S->layout.target, &S->target))
        return;
    layout_compute();
}

float hud_layout_scale(void) {
    if (!cfg()) return S->screen.scale > 0 ? S->screen.scale : 1;
    ensure_layout();
    return S->layout.scale;
}

int hud_layout_count(void) { return layout_count; }

bool hud_part_rect(const char *part, HudRect *out) {
    if (!active()) return false;
    ensure_layout();
    if (strcmp(part, "panel") == 0) {
        *out = S->layout.panel;
        return true;
    }
    if (strcmp(part, "tab") == 0 || strcmp(part, "tab.close") == 0) {
        if (!S->target.shown || (part[3] == '.' && !S->target.canClose)) return false;
        *out = part[3] == '.' ? S->layout.close : S->layout.tab;
        return true;
    }
    if (strcmp(part, "plus") == 0) {
        if (!S->plus) return false;
        *out = S->layout.plusRect;
        return true;
    }
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++)
            if (strcmp(S->rows[i].elements[k].key, part) == 0) {
                *out = S->layout.elems[i][k];
                return true;
            }
    /* "<stepper key>.minus" / ".plus" */
    const char *sdot = strrchr(part, '.');
    if (sdot && (strcmp(sdot, ".minus") == 0 || strcmp(sdot, ".plus") == 0))
        for (int i = 0; i < row_count(); i++)
            for (int k = 0; k < S->rows[i].count; k++) {
                const HudElement *e = &S->rows[i].elements[k];
                if (e->type == HUD_STEPPER && strlen(e->key) == (size_t)(sdot - part) &&
                    strncmp(e->key, part, (size_t)(sdot - part)) == 0) {
                    *out = hud_stepper_button(S->layout.elems[i][k], sdot[1] == 'p', S->layout.scale);
                    return true;
                }
            }
    /* "<hotbar key>.<slot>" with slot 1..slots */
    const char *dot = strrchr(part, '.');
    if (!dot || !dot[1]) return false;
    char *end;
    if (dot[1] == '0') return false;
    for (const char *p = dot + 1; *p; p++)
        if (!isdigit((unsigned char)*p)) return false;
    long slot = strtol(dot + 1, &end, 10);
    if (*end) return false;
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++) {
            const HudElement *e = &S->rows[i].elements[k];
            if (e->type != HUD_HOTBAR || strncmp(e->key, part, (size_t)(dot - part)) != 0 ||
                e->key[dot - part] != '\0')
                continue;
            if (slot < 1 || slot > e->slots) return false;
            *out = hud_slot_rect(S->layout.elems[i][k], (int)slot - 1, S->layout.scale);
            return true;
        }
    return false;
}

bool hud_contains(float x, float y) {
    if (!active()) return false;
    ensure_layout();
    return hud_rect_contains(S->layout.panel, x, y) || (S->target.shown && hud_rect_contains(S->layout.tab, x, y)) ||
           (S->plus && hud_rect_contains(S->layout.plusRect, x, y));
}

/* ---- input and events ---- */

void hud_set_event_handler(void (*fn)(const HudEvent *ev)) { S->handler = fn; }

static void send(const HudEvent *ev) {
    if (S->handler) S->handler(ev);
}

static int element_at(float x, float y) {
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++)
            if (hud_rect_contains(S->layout.elems[i][k], x, y)) return i * HUD_MAX_ROW_ELEMENTS + k;
    return -1;
}

/* the value an element shows: published under its key with its type, else NULL */
static HudValue *element_value(const HudElement *e) {
    HudValue *v = find_value(e->key);
    return v && v->type == e->type ? v : NULL;
}

static void element_mouse(int idx, HudMouseKind kind, float x, float y) {
    const HudElement *e = element(idx);
    const HudComponent *c = component(e);
    if (!c->mouse) return;
    HudEvent ev = { 0 };
    if (c->mouse(e, element_rect(idx), element_value(e), (HudMouse){ kind, x, y }, &S->ui, idx, S->layout.scale, &ev)) {
        ev.key = e->key;
        send(&ev);
    }
}

/* ---- text fields: focus and editing ---- */

static void sync_edit(void) {
    S->ui.focus = S->edit.idx;
    S->ui.editText = S->edit.text;
    S->ui.caret = S->edit.caret;
}

static void focus_index(int idx) {
    HudValue *v = element_value(element(idx));
    S->edit.idx = idx;
    snprintf(S->edit.text, sizeof(S->edit.text), "%s", v ? v->text.text : "");
    S->edit.caret = (int)strlen(S->edit.text);
    sync_edit();
}

bool hud_focus(const char *key) {
    if (!active()) return false;
    ensure_layout();
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++)
            if (S->rows[i].elements[k].type == HUD_TEXTFIELD && strcmp(S->rows[i].elements[k].key, key) == 0) {
                focus_index(i * HUD_MAX_ROW_ELEMENTS + k);
                return true;
            }
    return false;
}

void hud_blur(void) {
    S->edit.idx = -1;
    sync_edit();
}

bool hud_focus_next(void) {
    if (!active()) return false;
    ensure_layout();
    int fields[HUD_MAX_ROWS * HUD_MAX_ROW_ELEMENTS], nf = 0, at = -1;
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++) {
            if (S->rows[i].elements[k].type != HUD_TEXTFIELD) continue;
            int idx = i * HUD_MAX_ROW_ELEMENTS + k;
            if (idx == S->edit.idx) at = nf;
            fields[nf++] = idx;
        }
    if (nf == 0) return false;
    focus_index(fields[(at + 1) % nf]);
    return true;
}

bool hud_focused(void) { return S->edit.idx >= 0 && active(); }

/* ---- the keyboard focus (G2) ---- */

static bool navigable(const HudElement *e) {
    return e->type == HUD_BUTTON || e->type == HUD_TEXTFIELD || e->type == HUD_STEPPER || e->type == HUD_CHOICE;
}

/* the flat indexes of the navigable controls in row order; *at = the focused one's place or -1 */
static int nav_list(int *out, int *at) {
    int n = 0;
    *at = -1;
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++) {
            if (!navigable(&S->rows[i].elements[k])) continue;
            int idx = i * HUD_MAX_ROW_ELEMENTS + k;
            if (idx == S->ui.keyFocus) *at = n;
            out[n++] = idx;
        }
    return n;
}

static void nav_to(int idx) {
    S->ui.keyFocus = idx;
    if (element(idx)->type == HUD_TEXTFIELD) focus_index(idx);
    else hud_blur();
}

bool hud_nav(HudNav nav) {
    if (!active()) return false;
    ensure_layout();
    if ((nav == HUD_NAV_NEXT || nav == HUD_NAV_PREV) && S->ui.keyFocus < 0 && S->edit.idx >= 0)
        S->ui.keyFocus = S->edit.idx; /* Tab from a field the mouse (or the panel) focused: the control after it */
    int list[HUD_MAX_ROWS * HUD_MAX_ROW_ELEMENTS], at;
    int n = nav_list(list, &at);
    if (n == 0) return false;
    const HudElement *e = at >= 0 ? element(S->ui.keyFocus) : NULL;
    HudValue *v = e ? element_value(e) : NULL;
    switch (nav) {
    case HUD_NAV_LEFT: case HUD_NAV_RIGHT: {
        if (!e) return false;
        int d = nav == HUD_NAV_RIGHT ? 1 : -1;
        if (e->type == HUD_STEPPER) {
            send(&(HudEvent){ .type = HUD_EV_STEP, .key = e->key, .value = d });
            return true;
        }
        if (e->type == HUD_CHOICE && v) {
            int to = v->choice.selected + d;
            if (to >= 0 && to < v->choice.count) send(&(HudEvent){ .type = HUD_EV_CHOICE, .key = e->key, .value = to });
            return true;
        }
        nav_to(list[(at + (d > 0 ? 1 : n - 1)) % n]);
        return true;
    }
    case HUD_NAV_NEXT:
        nav_to(list[at < 0 ? 0 : (at + 1) % n]);
        return true;
    case HUD_NAV_PREV:
        nav_to(list[at < 0 ? n - 1 : (at + n - 1) % n]);
        return true;
    case HUD_NAV_PRESS:
        if (!e || e->type != HUD_BUTTON || !v || !v->button.enabled) return false;
        send(&(HudEvent){ .type = HUD_EV_BUTTON, .key = e->key });
        return true;
    }
    return false;
}

const char *hud_nav_key(void) {
    if (!active() || S->ui.keyFocus < 0) return NULL;
    ensure_layout();
    int list[HUD_MAX_ROWS * HUD_MAX_ROW_ELEMENTS], at;
    nav_list(list, &at);
    return at >= 0 ? element(S->ui.keyFocus)->key : NULL; /* the rows may have changed under it */
}

void hud_nav_clear(void) {
    if (!active()) return;
    if (S->ui.keyFocus >= 0 && S->ui.focus == S->ui.keyFocus) hud_blur();
    S->ui.keyFocus = -1;
}

static int field_max(const HudElement *e) { return e->max_len > 0 ? e->max_len : HUD_TEXT_MAX - 1; }

static void text_changed(void) {
    sync_edit();
    send(&(HudEvent){ .type = HUD_EV_TEXT, .key = element(S->edit.idx)->key, .text = S->edit.text });
}

bool hud_text_input(const char *s) {
    if (!s || !hud_focused()) return false;
    size_t n = strlen(s), len = strlen(S->edit.text);
    if (n == 0 || len + n > (size_t)field_max(element(S->edit.idx))) return true; /* too long: ignored */
    memmove(S->edit.text + S->edit.caret + n, S->edit.text + S->edit.caret, len - (size_t)S->edit.caret + 1);
    memcpy(S->edit.text + S->edit.caret, s, n);
    S->edit.caret += (int)n;
    text_changed();
    return true;
}

/* UTF-8: the start of the character before / after byte i */
static int char_before(const char *t, int i) {
    if (i <= 0) return 0;
    do i--; while (i > 0 && ((unsigned char)t[i] & 0xC0) == 0x80);
    return i;
}
static int char_after(const char *t, int i) {
    int n = (int)strlen(t);
    if (i >= n) return n;
    do i++; while (i < n && ((unsigned char)t[i] & 0xC0) == 0x80);
    return i;
}

bool hud_text_key(HudEditKey k) {
    if (!hud_focused()) return false;
    int len = (int)strlen(S->edit.text);
    switch (k) {
    case HUD_EDIT_LEFT: S->edit.caret = char_before(S->edit.text, S->edit.caret); break;
    case HUD_EDIT_RIGHT: S->edit.caret = char_after(S->edit.text, S->edit.caret); break;
    case HUD_EDIT_HOME: S->edit.caret = 0; break;
    case HUD_EDIT_END: S->edit.caret = len; break;
    case HUD_EDIT_BACKSPACE:
        if (S->edit.caret > 0) {
            int p = char_before(S->edit.text, S->edit.caret);
            memmove(S->edit.text + p, S->edit.text + S->edit.caret, (size_t)(len - S->edit.caret + 1));
            S->edit.caret = p;
            text_changed();
            return true;
        }
        break;
    case HUD_EDIT_DELETE:
        if (S->edit.caret < len) {
            int nx = char_after(S->edit.text, S->edit.caret);
            memmove(S->edit.text + S->edit.caret, S->edit.text + nx, (size_t)(len - nx + 1));
            text_changed();
            return true;
        }
        break;
    case HUD_EDIT_ENTER:
        send(&(HudEvent){ .type = HUD_EV_SUBMIT, .key = element(S->edit.idx)->key });
        return true;
    case HUD_EDIT_ESCAPE:
        if (S->ui.keyFocus == S->edit.idx) S->ui.keyFocus = -1; /* one Esc drops both focuses */
        hud_blur();
        return true;
    }
    sync_edit();
    return true;
}

/* ---- pointer ---- */

/* hover as if the pointer moved to x, y with no press held */
static void refresh_hover(float x, float y) {
    S->ui.hoverClose = S->target.shown && S->target.canClose && hud_rect_contains(S->layout.close, x, y);
    S->ui.hoverTab = S->target.shown && hud_rect_contains(S->layout.tab, x, y);
    S->ui.hoverPlus = S->plus && hud_rect_contains(S->layout.plusRect, x, y);
    int idx = element_at(x, y);
    if (idx != S->ui.hover) {
        S->ui.hover = idx;
        S->ui.hoverSub = -1;
    }
    if (idx >= 0) element_mouse(idx, HUD_MOUSE_MOVE, x, y);
}

void hud_clear_hover(void) {
    S->ui.hover = S->ui.hoverSub = -1;
    S->ui.hoverClose = S->ui.hoverTab = S->ui.hoverPlus = false;
}

void hud_cancel_press(void) {
    S->ui.press = S->ui.pressSub = -1;
    S->ui.pressClose = S->ui.pressPlus = S->ui.pressTab = false;
    S->pressActive = false;
}

bool hud_mouse_down(float x, float y) {
    hud_cancel_press(); /* a press whose release was lost must not stay captured */
    if (!active()) return false;
    S->ui.keyFocus = -1; /* a mouse press drops the keyboard focus */
    ensure_layout();
    refresh_hover(x, y); /* the pressed element is the hovered one, so its hoverSub follows the held press */
    if (S->plus && hud_rect_contains(S->layout.plusRect, x, y)) {
        hud_blur();
        S->ui.pressPlus = true;
        S->pressActive = true;
        return true;
    }
    if (S->target.shown && hud_rect_contains(S->layout.tab, x, y)) {
        S->ui.pressClose = S->target.canClose && hud_rect_contains(S->layout.close, x, y);
        S->ui.pressTab = !S->ui.pressClose;
        S->pressActive = true;
        hud_blur();
        return true;
    }
    if (!hud_rect_contains(S->layout.panel, x, y)) {
        hud_blur();
        return false;
    }
    S->pressActive = true;
    S->ui.press = element_at(x, y);
    if (S->ui.press >= 0 && element(S->ui.press)->type == HUD_TEXTFIELD) {
        if (S->edit.idx != S->ui.press) focus_index(S->ui.press);
    } else {
        hud_blur();
    }
    if (S->ui.press >= 0) element_mouse(S->ui.press, HUD_MOUSE_DOWN, x, y);
    return true;
}

bool hud_mouse_move(float x, float y) {
    if (!active()) return false;
    ensure_layout();
    if (S->pressActive) {
        S->ui.hoverClose = S->target.shown && S->target.canClose && hud_rect_contains(S->layout.close, x, y);
        S->ui.hoverPlus = S->plus && hud_rect_contains(S->layout.plusRect, x, y);
        if (S->ui.press >= 0) element_mouse(S->ui.press, HUD_MOUSE_MOVE, x, y);
        return true;
    }
    refresh_hover(x, y);
    return false;
}

bool hud_mouse_up(float x, float y) {
    if (!S->pressActive) return false;
    bool close = S->ui.pressClose, plusPressed = S->ui.pressPlus, tab = S->ui.pressTab;
    S->pressActive = false;
    S->ui.pressClose = S->ui.pressPlus = S->ui.pressTab = false;
    if (active()) {
        ensure_layout();
        if (close && S->target.shown && S->target.canClose && hud_rect_contains(S->layout.close, x, y))
            send(&(HudEvent){ .type = HUD_EV_TARGET_CLOSED });
        if (tab && S->target.shown && hud_rect_contains(S->layout.tab, x, y) &&
            !(S->target.canClose && hud_rect_contains(S->layout.close, x, y)))
            send(&(HudEvent){ .type = HUD_EV_TARGET_CLICKED });
        if (plusPressed && S->plus && hud_rect_contains(S->layout.plusRect, x, y)) send(&(HudEvent){ .type = HUD_EV_PLUS });
        if (S->ui.press >= 0) element_mouse(S->ui.press, HUD_MOUSE_UP, x, y);
        S->ui.press = S->ui.pressSub = -1;
        refresh_hover(x, y);
    }
    S->ui.press = S->ui.pressSub = -1;
    return true;
}

bool hud_key(int slot) {
    if (!active() || slot < 0 || slot >= HUD_MAX_SLOTS) return false;
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++) {
            const HudElement *e = &S->rows[i].elements[k];
            if (e->type != HUD_HOTBAR) continue;
            HudValue *v = element_value(e);
            if (slot >= e->slots || !v || !hud_slot_usable(&v->slots[slot])) return false;
            send(&(HudEvent){ .type = HUD_EV_SLOT_USED, .key = e->key, .slot = slot });
            return true;
        }
    return false;
}

/* ---- tooltips and drawing ---- */

const char *hud_tooltip(void) {
    if (!active()) return NULL;
    ensure_layout();
    if (S->ui.hoverTab && S->target.shown && S->target.tip[0]) return S->target.tip;
    int at = S->ui.hover >= 0 ? S->ui.hover : S->ui.keyFocus; /* the keyboard focus when nothing is hovered */
    if (at < 0) return NULL;
    const HudElement *e = element(at);
    const HudComponent *c = component(e);
    return c->tooltip ? c->tooltip(e, element_value(e), &S->ui, at) : NULL;
}

void hud_draw(void) {
    if (!active()) return;
    ensure_layout();
    float s = S->layout.scale;
    hud_draw_panel(S->layout.panel, s);
    for (int i = 0; i < row_count(); i++)
        for (int k = 0; k < S->rows[i].count; k++) {
            const HudElement *e = &S->rows[i].elements[k];
            component(e)->draw(e, S->layout.elems[i][k], element_value(e), &S->ui, i * HUD_MAX_ROW_ELEMENTS + k, s);
        }
    if (S->ui.keyFocus >= 0 && hud_nav_key()) hud_draw_focus(element_rect(S->ui.keyFocus), s);
    hud_draw_tab(S->layout.tab, S->layout.close, &S->target, &S->ui, s);
    if (S->plus) {
        HudRect p = S->layout.plusRect;
        hud_draw_panel(p, s);
        Color c = S->ui.pressPlus && S->ui.hoverPlus ? HUD_THEME.pressed : S->ui.hoverPlus ? HUD_THEME.hover : HUD_THEME.text;
        float fs = HUD_THEME.font * 2 * s, a, d;
        dr_font_metrics(FONT_BOLD, fs, &a, &d);
        dr_text(FONT_BOLD, fs, p.x + (p.w - dr_text_width(FONT_BOLD, fs, "+")) / 2, p.y + (p.h + a - d) / 2, c, "+");
    }
    const char *tip = hud_tooltip();
    if (tip) {
        float fs = HUD_THEME.font * s, pad = HUD_THEME.tipPad * s;
        float w = dr_text_width(FONT_PLAIN, fs, tip) + 2 * pad, h = fs + 2 * pad;
        float gap = HUD_THEME.tipGap * s;
        HudRect over = S->ui.hover >= 0      ? element_rect(S->ui.hover)
                       : S->ui.keyFocus >= 0 ? element_rect(S->ui.keyFocus)
                                             : S->layout.tab;
        float x = over.x + over.w / 2 - w / 2;
        /* above the panel, and above the tab when it is shown */
        float top = S->target.shown && S->layout.tab.y < S->layout.panel.y ? S->layout.tab.y : S->layout.panel.y;
        float y = top - gap - h;
        if (S->ui.hoverTab) y = S->layout.tab.y + S->layout.tab.h + gap; /* below the tab, over the panel */
        if (y < 2) y = over.y + over.h + gap;                   /* no room above: below what it belongs to */
        if (y < 2) y = 2;
        /* keep it right of the toolbox; wider than the window: cut at the right, not on the left */
        if (x + w > S->screen.winW - 2) x = S->screen.winW - 2 - w;
        if (x < S->screen.left + 2) x = S->screen.left + 2;
        hud_draw_tooltip((HudRect){ x, y, w, h }, s, tip);
    }
}
