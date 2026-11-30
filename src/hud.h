/*
 * Bottom HUD: a panel at the bottom centre with rows of elements, and a tab above it for the character shown.
 *
 * The HUD knows nothing about the game. Each drawn frame the game side (hud_game.c) publishes values under keys;
 * the config (hud_config.c) lists rows of elements, each showing the value with its key; components
 * (hud_widgets.c) draw one element type each; tokens (hud_theme.c) hold every size and colour; icons are looked up
 * by key (hud_icons.c). What the user does comes back as HudEvents to the handler hud_game.c registers.
 *
 * How to ...
 *   Add a stat:            publish it in hud_game.c's publish_character, e.g.
 *                          hud_set_pill("pill.left", "STR", "3"), and make sure a row in hud_config.c has an
 *                          element with that key.
 *   Add / move / remove a row element or a row:
 *                          edit HUD_ROWS in hud_config.c; nothing else changes. hud_config_check (run by make test)
 *                          catches unknown types, repeated keys and too many rows, elements or slots.
 *   Add a hotbar slot:     raise .slots of the hotbar element (at most 10: the number keys) and publish the slot
 *                          with hud_set_slot("hotbar", index, &slot). Unpublished slots are empty.
 *   Add an element type:   add it to HudElementType (before HUD_ELEMENT_COUNT), write its HudComponent in
 *                          hud_widgets.c and put it into HUD_COMPONENTS. If it shows a new kind of value, add the
 *                          struct to HudValue and a hud_set_* function in hud.c.
 *   Swap icons:            change the table in hud_icons.c; everything else refers to icons by key.
 *   Real content:          the stat pills show the character's STR and AGI (publish_character). The placeholders
 *                          (the slot states) are published in hud_game.c's publish_placeholders(); replace them
 *                          with game data there, and react to slot events in hud_game.c's on_event(). A slider
 *                          (HUD_SLIDER) is available but not in the config.
 *   Text fields, buttons and the other controls: see hud_create.c, whose rows hud_game.c swaps in while a
 *                          character is created or the viewer has none.
 *   Floating panels (dialogs, menus): panel.h. They are surfaces of their own (hud_surface_new / hud_select) with
 *                          the same rows and components; dialog.h has ready-made message and confirm dialogs.
 *   Wrapped text:          a label with .lines > 1 wraps over up to that many lines.
 */
#ifndef TOH_HUD_H
#define TOH_HUD_H

#include <stdbool.h>
#include <stddef.h>

#include "hud_theme.h"
#include "vk_renderer.h"

#define HUD_MAX_ROWS 12
#define HUD_MAX_ROW_ELEMENTS 8
#define HUD_MAX_SLOTS 10 /* one per number key */
#define HUD_MAX_VALUES 32
#define HUD_MAX_MARKERS 4
#define HUD_TEXT_MAX 48
#define HUD_KEY_MAX 24
#define HUD_FIELD_MAX 320 /* a text field's text, with the NUL: a join code fits (JOINCODE_MAX_LEN) */
#define HUD_MAX_LABEL_LINES 12 /* a wrapped label's lines */
#define HUD_LINE_HEIGHT 1.4f   /* a wrapped label's line height, times the font size */

typedef struct { float x, y, w, h; } HudRect;

static inline bool hud_rect_contains(HudRect r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

/* ---- config (hud_config.c) ---- */

typedef enum {
    HUD_BAR, HUD_PILL, HUD_SLIDER, HUD_HOTBAR,
    HUD_BUTTON, HUD_TEXTFIELD, HUD_STEPPER, HUD_CHOICE, HUD_LABEL, HUD_IMAGE,
    HUD_ELEMENT_COUNT
} HudElementType;

typedef struct {
    HudElementType type;
    const char *key;   /* which published value it shows; unique */
    HudAccent accent;
    const char *label; /* placeholder text (pill, slider, button, text field when empty, label); bar: clickable, with
                        * this as its hover text; may be NULL */
    int slots;         /* hotbar: 1..HUD_MAX_SLOTS */
    bool two_sided;    /* bar: -max..max; the left half is the zone below 0 */
    bool thin;         /* bar: the thin variant */
    float width;  /* button, text field, stepper, choice, label, image: width in logical pixels (image: also height) */
    int max_len;  /* text field: at most this many bytes (0 = HUD_TEXT_MAX - 1;
                     at most HUD_FIELD_MAX - 1) */
    int lines;    /* label: more than 1 wraps the text over up to this many lines (at most HUD_MAX_LABEL_LINES) */
} HudElement;

typedef struct {
    const HudElement *elements;
    int count;
} HudRow;

extern const HudRow HUD_ROWS[];
extern const int HUD_NROWS;
/* The HUD with a row of condition chips (buttons "cond.0".."cond.3", then "cond.more" for the rest) between the
 * stamina bar and the hotbar, for a character with n conditions; n = 0: HUD_ROWS. Each n gives its own rows, so a
 * changed count changes the config (hud_use_config). */
#define HUD_COND_CHIPS 4
extern const char *const HUD_COND_KEYS[HUD_COND_CHIPS];
void hud_config_conditions(int n, const HudRow **rows, int *count);

/* 0 if rows[0..n) is a valid config, else -1 with the reason in err. */
int hud_config_check(const HudRow *rows, int n, char *err, size_t cap);
/* Uses another config (tests); NULL = HUD_ROWS. */
void hud_use_config(const HudRow *rows, int n);

/* ---- values ---- */

typedef enum { HUD_MARK_LINE, HUD_MARK_TICK } HudMarkerStyle;
typedef struct {
    float at; /* fraction of the frame, like the spans */
    HudMarkerStyle style;
} HudMarker;

/* Spans are fractions of the frame: 0..1 is the frame; a two-sided bar also draws -1..0 left of it. */
typedef struct {
    float solidLo, solidHi; /* the solid fill */
    float lightLo, lightHi; /* the lighter "just lost" part; nothing when lo >= hi */
    HudMarker markers[HUD_MAX_MARKERS];
    int nmarkers;
    char text[HUD_TEXT_MAX];
} HudBar;

typedef struct { char label[HUD_TEXT_MAX], value[HUD_TEXT_MAX]; } HudPill;
typedef struct { char label[HUD_TEXT_MAX]; int value, min, max; } HudSlider;

#define HUD_MAX_CHOICES 8
#define HUD_LABEL_MAX 512
typedef struct {
    char label[HUD_TEXT_MAX];
    bool enabled;
    char why[2 * HUD_TEXT_MAX];
    int accent;              /* -1: the element's (hud_set_button_accent) */
    char tip[2 * HUD_TEXT_MAX]; /* hover text while enabled; "" = none (hud_set_tip) */
} HudButton;
typedef struct { char text[HUD_FIELD_MAX]; } HudText;
typedef struct { char label[HUD_TEXT_MAX]; int value, min, max; } HudStepper;
typedef struct {
    char options[HUD_MAX_CHOICES][16];
    char hints[HUD_MAX_CHOICES][HUD_TEXT_MAX]; /* hover text per option; "" = none */
    int count, selected;
} HudChoice;
typedef struct { char text[HUD_LABEL_MAX]; } HudLabel;
typedef struct { Texture *tex; } HudImage; /* borrowed; must stay alive for the frame */

typedef enum { HUD_SLOT_EMPTY, HUD_SLOT_UNAVAILABLE, HUD_SLOT_AVAILABLE } HudSlotState;
typedef struct {
    HudSlotState state;
    char icon[HUD_KEY_MAX]; /* icon key; "" = none */
    int count;              /* shown when > 0 */
    int cooldown;           /* > 0: shown over the icon, and the slot can't be used */
    char label[8];          /* shown in the middle when there is no icon; "" = none */
    char tip[2 * HUD_TEXT_MAX]; /* the hover text; "" = none */
    bool ownAccent;         /* the border while available: accent, else the hotbar's */
    HudAccent accent;
} HudSlot;

typedef struct {
    char key[HUD_KEY_MAX];
    HudElementType type;
    union {
        HudBar bar;
        HudPill pill;
        HudSlider slider;
        HudSlot slots[HUD_MAX_SLOTS]; /* HUD_HOTBAR */
        HudButton button;
        HudText text;
        HudStepper stepper;
        HudChoice choice;
        HudLabel label;
        HudImage image;
    };
} HudValue;

void hud_begin_frame(void); /* forgets the previous frame's values and target */
void hud_set_target(const char *name, const char *extra, bool can_close);
void hud_set_target_tip(const char *tip);
void hud_set_plus(bool shown); /* this frame: the "+" box at the bottom left of the panel (it sends HUD_EV_PLUS) */
void hud_set_bar(const char *key, const HudBar *bar);
void hud_set_pill(const char *key, const char *label, const char *value);
void hud_set_slider(const char *key, const char *label, int value, int min, int max);
void hud_set_slot(const char *key, int index, const HudSlot *slot); /* other slots of that key stay */
bool hud_get_slot(const char *key, int index, HudSlot *out); /* what was set this frame; false if none */
void hud_set_button(const char *key, const char *label, bool enabled, const char *why); /* why: tooltip when disabled */
void hud_set_button_accent(const char *key, HudAccent accent); /* after hud_set_button; until the next one */
void hud_set_tip(const char *key, const char *text); /* a button's hover text while enabled; after hud_set_button */
void hud_set_textfield(const char *key, const char *text); /* the text while the field has no focus */
void hud_set_stepper(const char *key, const char *label, int value, int min, int max);
void hud_set_choice(const char *key, const char *const *options, const char *const *hints, int n, int selected);
void hud_set_label(const char *key, const char *text);
void hud_set_image(const char *key, Texture *tex);
/* Published this frame under key, or NULL. The pointer is valid until the next hud_begin_frame. */
const HudValue *hud_value(const char *key);

typedef struct {
    bool shown;
    char name[HUD_TEXT_MAX], extra[HUD_TEXT_MAX]; /* extra: e.g. "+2 (exhausted)" */
    bool canClose;
    char tip[HUD_TEXT_MAX]; /* tooltip while the pointer is over the tab; "" = none */
} HudTarget;
const HudTarget *hud_target(void);

/* ---- surfaces ---- */

/* The HUD engine draws one surface at a time: its rows, published values, tab, layout, hover, press and focus. The
 * bottom HUD is the main surface; panels (panel.h) have their own. Every other hud_* function works on the selected
 * surface, which is the main one unless hud_select chose another. */
typedef struct HudSurface HudSurface;
HudSurface *hud_main(void);
HudSurface *hud_selected(void);
/* Selects s (NULL: the main surface) and returns the surface selected before. */
HudSurface *hud_select(HudSurface *s);
/* A new surface showing rows[0..n): centred (HUD_PLACE_CENTER), visible, without an event handler. NULL if out of
 * memory. */
HudSurface *hud_surface_new(const HudRow *rows, int n);
/* Frees s; the main surface is never freed. If s was selected, the main surface is selected. */
void hud_surface_free(HudSurface *s);
/* Where the selected surface goes: the bottom centre (the HUD), the centre of the map area (right of the toolbox,
 * above the console), or with the top left corner of its tab (of the panel when it has no tab) at x, y. It is kept
 * inside the window in every case. */
typedef enum { HUD_PLACE_BOTTOM, HUD_PLACE_CENTER, HUD_PLACE_AT } HudPlacement;
void hud_set_placement(HudPlacement p, float x, float y);

/* ---- screen and layout ---- */

typedef struct {
    float winW, winH;
    float bottom; /* the HUD stays above this y: the window height, or the top of the open console */
    float left;   /* and right of this x: the toolbox */
    float scale;  /* 1 = the token sizes */
} HudScreen;

void hud_set_screen(const HudScreen *s);
bool hud_visible(void);
void hud_set_visible(bool on);
/* The outline of the panel and tab; HUD_THEME.border until set. The game sets its colour theme's border colour. */
void hud_set_border(Color c);
Color hud_border(void);
/* A part of the current layout: an element key, "<hotbar key>.<1..slots>", "<stepper key>.minus" / ".plus",
 * "panel", "plus" (only while published with hud_set_plus), "tab" or "tab.close".
 * False if the HUD is hidden, there is no such part, or the tab (or its close button) is not shown. */
bool hud_part_rect(const char *part, HudRect *out);
bool hud_contains(float x, float y); /* over the panel or the tab; false while hidden */
float hud_layout_scale(void);        /* the scale the current layout uses */
int hud_layout_count(void);          /* how often the layout was computed (tests) */
void hud_draw(void);

/* ---- input and events ---- */

typedef enum {
    HUD_EV_TARGET_CLOSED,
    HUD_EV_TARGET_CLICKED, /* a click on the tab itself, not its ✕ (the game: the character sheet) */
    HUD_EV_SLOT_USED, HUD_EV_SLIDER_CHANGED,
    HUD_EV_BUTTON, HUD_EV_TEXT, HUD_EV_SUBMIT, HUD_EV_STEP, HUD_EV_CHOICE, HUD_EV_PLUS
} HudEventType;
typedef struct {
    HudEventType type;
    const char *key;  /* the config's static key string (compare with strcmp); NULL for HUD_EV_TARGET_* */
    int slot;         /* HUD_EV_SLOT_USED: 0..9 */
    int value;        /* SLIDER_CHANGED; STEP: -1 or +1; CHOICE: the option */
    const char *text; /* TEXT: the field's new text, valid during the handler */
} HudEvent;

/* The handler runs in the middle of input handling: it must not call hud_set_visible, hud_use_config or
 * hud_cancel_press. */
void hud_set_event_handler(void (*fn)(const HudEvent *ev));
/* Left button. True when the HUD used the press: the map must ignore it. */
bool hud_mouse_down(float x, float y);
/* Updates hover; true only while a press that started on the HUD is held (the map must ignore the motion). */
bool hud_mouse_move(float x, float y);
/* Left button. True if the press had started on the HUD. */
bool hud_mouse_up(float x, float y);
/* Forgets a held press, e.g. when the window loses focus. Visibility is untouched. */
void hud_cancel_press(void);
/* Forgets the hover (the pointer left the window); a held press stays. */
void hud_clear_hover(void);
/* Number key for slot 0..9 (keys 1..9, 0). True if the slot was used. */
bool hud_key(int slot);

/* Text fields: a left press on one focuses it, a press anywhere else (or Esc) takes the focus away. While a field
 * has the focus, the game sends it text and editing keys; it sends HUD_EV_TEXT on every change, HUD_EV_SUBMIT on
 * Enter. Changing the config or hiding the HUD drops the focus. */
typedef enum { HUD_EDIT_LEFT, HUD_EDIT_RIGHT, HUD_EDIT_HOME, HUD_EDIT_END, HUD_EDIT_BACKSPACE, HUD_EDIT_DELETE,
               HUD_EDIT_ENTER, HUD_EDIT_ESCAPE } HudEditKey;
/* Focuses that text field with the text published for it this frame, so call it after hud_set_textfield; false if
 * there is no such field. */
bool hud_focus(const char *key);
void hud_blur(void);
/* Tab: focuses the next text field in row order (the first if none has the focus), wrapping around. False if the
 * surface has no text field. */
bool hud_focus_next(void);
/* The keyboard focus over buttons, text fields, steppers and choices, in row order (G2). True = used. */
typedef enum { HUD_NAV_NEXT, HUD_NAV_PREV, HUD_NAV_LEFT, HUD_NAV_RIGHT, HUD_NAV_PRESS } HudNav;
/* NEXT / PREV: the next / previous control, wrapping (from nothing: the first / last); a text field gets the text
 * focus. LEFT / RIGHT: a focused stepper steps, a choice changes its option, others move like PREV / NEXT; false
 * with nothing focused. PRESS: a focused enabled button sends HUD_EV_BUTTON; false otherwise. */
bool hud_nav(HudNav n);
const char *hud_nav_key(void); /* the focused control's key, NULL = none */
void hud_nav_clear(void);
bool hud_focused(void);
bool hud_text_input(const char *utf8); /* true = used (the field has the focus); NULL: false */
bool hud_text_key(HudEditKey k);       /* true = used */
/* The hovered element's or tab's tooltip, or NULL (tests; hud_draw draws it). */
const char *hud_tooltip(void);

/* ---- components (hud_widgets.c) ---- */

typedef struct {
    int hover, press;            /* flat element index row * HUD_MAX_ROW_ELEMENTS + element, -1 = none */
    int hoverSub, pressSub;      /* inside it, e.g. the hotbar slot; -1 = none */
    bool hoverClose, pressClose; /* the tab's close button */
    int focus;                   /* the focused text field's flat index, -1 = none */
    int keyFocus;                /* the keyboard focus (hud_nav): a flat index, -1 = none; a focused text field also has focus */
    const char *editText;        /* its text while focused */
    int caret;                   /* in editText, a byte offset */
    bool hoverTab, hoverPlus, pressPlus, pressTab; /* the tab itself and the "+" box */
} HudUiState;

typedef enum { HUD_MOUSE_DOWN, HUD_MOUSE_MOVE, HUD_MOUSE_UP } HudMouseKind;
typedef struct {
    HudMouseKind kind;
    float x, y;
} HudMouse;

typedef struct {
    bool flex; /* shares the row's free width */
    float (*min_width)(const HudElement *e, float scale);
    float (*height)(const HudElement *e, float scale);
    /* v is NULL when nothing (or a value of another type) is published under the key: draw the empty state.
     * self is the element's flat index, to compare with ui->hover / ui->press. */
    void (*draw)(const HudElement *e, HudRect r, const HudValue *v, const HudUiState *ui, int self, float scale);
    /* Optional (NULL = no mouse handling). DOWN and UP come to the element the press started on; MOVE comes to it
     * while the press is held, otherwise to the element under the pointer. Returns true after filling *ev (type,
     * slot, value; hud.c adds the key) to send an event. v may be NULL. */
    bool (*mouse)(const HudElement *e, HudRect r, HudValue *v, HudMouse m, HudUiState *ui, int self, float scale,
                  HudEvent *ev);
    /* Optional: the tooltip while the pointer is over the element (ui->hoverSub says where inside), or NULL. */
    const char *(*tooltip)(const HudElement *e, const HudValue *v, const HudUiState *ui, int self);
} HudComponent;

extern const HudComponent *const HUD_COMPONENTS[HUD_ELEMENT_COUNT];

/* fixed parts */
void hud_draw_panel(HudRect r, float scale);
float hud_tab_width(const HudTarget *t, float scale);
void hud_draw_tab(HudRect r, HudRect close, const HudTarget *t, const HudUiState *ui, float scale);
/* hotbar geometry, shared by drawing, input and hud_part_rect */
HudRect hud_slot_rect(HudRect hotbar, int i, float scale);
int hud_slot_at(const HudElement *e, HudRect hotbar, float x, float y, float scale); /* -1 = none */
bool hud_slot_usable(const HudSlot *s);
/* a stepper's - or + button, shared by drawing, input and hud_part_rect */
HudRect hud_stepper_button(HudRect stepper, bool plus, float scale);
void hud_draw_tooltip(HudRect r, float scale, const char *text); /* a small panel with the text */
void hud_draw_focus(HudRect r, float scale); /* the keyboard focus ring */

/* ---- icons (hud_icons.c) ---- */

void hud_icons_init(const char *resource_dir);
void hud_icons_free(void);
Texture *hud_icon(const char *key); /* NULL if the key is unknown or the icon isn't loaded */

#endif
