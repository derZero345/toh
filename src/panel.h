/*
 * Panels: floating HUD surfaces over the map (dialogs, the ☰ menu, the start screen, settings). Each panel shows
 * rows of HUD elements (hud.h) and uses the HUD's components, tokens and icons; panel.c keeps them in a stack, the
 * newest on top, publishes them every frame, draws them and routes the mouse and the keys to them.
 *
 * How to ...
 *   Show a panel:    fill a PanelDef (static strings only) and call panel_open. publish(p) sets its values with the
 *                    hud_set_* functions every frame (its surface is selected then; hud_focus works there too);
 *                    on_event(p, ev) gets its events afterwards, with no panel surface selected, so it may open,
 *                    close or replace panels and call any game code.
 *   Close it:        panel_close(p) or panel_close_id(id); on_close runs for every way a panel closes.
 *   Buttons for keys: defaultKey is the button Enter (also Enter in a text field) presses while it is enabled;
 *                    cancelKey the button Esc and the tab's ✕ press (NULL: they close the panel).
 *   A modal panel:   .modal dims the map and keeps every press, wheel and key that isn't for it from the map, the
 *                    HUD and lower panels.
 *   A popup:         .closeOnOutside closes it when a press lands outside it.
 *   Scripts:         panel_part_rect(id, part) gives a part's rectangle (hud_part_rect's names).
 * No game state here; input.c, graphics.c and main.c connect it to the game.
 */
#ifndef TOH_PANEL_H
#define TOH_PANEL_H

#include "hud.h"

#define PANEL_MAX 8      /* open at once */
#define PANEL_QUEUE 16   /* events waiting for panel_flush */
#define PANEL_ID_MAX 32

typedef struct Panel Panel;

typedef struct {
    const char *id;         /* unique among the open panels, e.g. "dialog"; at most PANEL_ID_MAX - 1 bytes */
    const HudRow *rows;     /* the rows, as for hud_use_config */
    int nrows;
    HudPlacement place;     /* HUD_PLACE_CENTER or HUD_PLACE_AT (x, y); HUD_PLACE_BOTTOM is the HUD's */
    float x, y;
    bool modal;
    bool closeOnOutside;
    bool passive;           /* a status strip (the session chip, the initiative strip): keys go past it */
    const char *title;      /* the tab's text; NULL or "" = no tab */
    bool closable;          /* the tab has a ✕ */
    const char *defaultKey; /* the button Enter presses; NULL = none */
    const char *cancelKey;  /* the button Esc and ✕ press; NULL = they close the panel */
    void (*publish)(Panel *p);
    void (*on_event)(Panel *p, const HudEvent *ev);
    void (*on_close)(Panel *p); /* optional */
    void *ctx;
} PanelDef;

/* Opens def on top; an open panel with the same id is closed first. NULL if PANEL_MAX are open. */
Panel *panel_open(const PanelDef *def);
void panel_close(Panel *p); /* NULL or closed: nothing */
void panel_close_id(const char *id);
void panel_close_all(void);
Panel *panel_find(const char *id); /* the open panel with that id, or NULL */
const char *panel_id(const Panel *p);
void *panel_ctx(const Panel *p);
void panel_set_rows(Panel *p, const HudRow *rows, int n); /* drops its focus */
bool panel_any_open(void);
bool panel_any_modal(void);

/* The screen every panel is laid out in (the same as the HUD's). */
void panel_set_screen(const HudScreen *s);
/* Once per drawn frame, before panel_draw: publishes every panel. blur: take the focus from their text fields (the
 * console has the keyboard). Only the top panel keeps a focused field. */
void panel_update(bool blur);
void panel_draw(void); /* bottom to top; a modal one dims everything drawn before it */
/* Dispatches the queued events and frees the closed panels. The input functions call it; so does panel_update. */
void panel_flush(void);

/* Left button and motion. True = the map, the HUD and the radial menu must ignore it. */
bool panel_mouse_down(float x, float y);
/* held: a mouse button is down; while it is and no panel press is held, motion over a non-modal panel goes on to the
 * map (a camera drag crosses it). */
bool panel_mouse_move(float x, float y, bool held);
bool panel_mouse_up(float x, float y);
/* A right press: closes the popups; true if it was over a panel or a modal one is open. */
bool panel_right_down(float x, float y);
bool panel_contains(float x, float y); /* over a panel, or anywhere while a modal one is open */
void panel_clear_hover(void);
void panel_cancel_press(void);

typedef enum {
    PANEL_KEY_ENTER, PANEL_KEY_ESCAPE, PANEL_KEY_TAB, PANEL_KEY_BACKTAB,
    PANEL_KEY_UP, PANEL_KEY_DOWN, PANEL_KEY_LEFT, PANEL_KEY_RIGHT
} PanelKey;
/* For the top panel that isn't passive. True = used: Enter presses the focused button, else the default one (or is
 * swallowed by a modal panel); Esc drops the keyboard focus, else presses the cancel button or closes the panel;
 * Tab / Shift + Tab move the keyboard focus (hud_nav); the arrows move it too, but only while something is focused.
 * False with only passive panels open. */
bool panel_key(PanelKey k);
bool panel_nav_active(void); /* does the top panel have a keyboard focus? */
/* Does the top panel have a focused text field? */
bool panel_text_focused(void);
/* Runs fn(arg) with the top panel's surface selected (the HUD's text-field key and text functions work on it), and
 * dispatches what it sent. Returns fn's result; false without a panel. */
bool panel_run_on_top(bool (*fn)(const void *arg), const void *arg);
/* A part of a panel (hud_part_rect's names), for scripts and tests. False if it isn't open or has no such part. */
bool panel_part_rect(const char *id, const char *part, HudRect *out);

#endif
