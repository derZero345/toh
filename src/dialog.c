/* Message and confirm dialogs (see dialog.h). */
#include "dialog.h"
#include "panel.h"

#include <stdio.h>
#include <string.h>

#define DIALOG_ID "dialog"

static const HudElement TEXT[] = { { .type = HUD_LABEL, .key = "dialog.text", .width = 380, .lines = 5 } };
#define GAP { .type = HUD_LABEL, .key = "dialog.gap", .width = 20 } /* flex and empty: pushes the buttons right */
#define OK { .type = HUD_BUTTON, .key = "dialog.ok", .accent = HUD_ACCENT_GREEN, .width = 120 }
static const HudElement BUTTONS2[] = {
    GAP, { .type = HUD_BUTTON, .key = "dialog.cancel", .accent = HUD_ACCENT_GREY, .width = 120 }, OK,
};
static const HudElement BUTTONS1[] = { GAP, OK };
#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
static const HudRow ROWS_CONFIRM[] = { ROW(TEXT), ROW(BUTTONS2) };
static const HudRow ROWS_MESSAGE[] = { ROW(TEXT), ROW(BUTTONS1) };

static struct {
    char text[HUD_LABEL_MAX], ok[HUD_TEXT_MAX], cancel[HUD_TEXT_MAX];
    DialogFn fn;
    void *ctx;
} D;

static void publish(Panel *p) {
    hud_set_label("dialog.text", D.text);
    hud_set_button("dialog.ok", D.ok, true, NULL);
    hud_set_button("dialog.cancel", D.cancel, true, NULL);
}

/* every way the dialog closes ends here once */
static void finish(bool ok) {
    DialogFn fn = D.fn;
    void *ctx = D.ctx;
    D.fn = NULL;
    D.ctx = NULL;
    if (fn) fn(ok, ctx);
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    bool ok = strcmp(ev->key, "dialog.ok") == 0;
    if (!ok && strcmp(ev->key, "dialog.cancel") != 0) return;
    DialogFn fn = D.fn;
    void *ctx = D.ctx;
    D.fn = NULL; /* on_close must not answer again */
    panel_close(p);
    if (fn) fn(ok, ctx);
}

static void on_close(Panel *p) { finish(false); }

static void show(const char *title, const char *text, const char *ok, const char *cancel, DialogFn fn, void *ctx,
                 bool two) {
    panel_close_id(DIALOG_ID); /* the old one is cancelled before D changes */
    snprintf(D.text, sizeof(D.text), "%s", text ? text : "");
    snprintf(D.ok, sizeof(D.ok), "%s", ok ? ok : "OK");
    snprintf(D.cancel, sizeof(D.cancel), "%s", cancel ? cancel : "Cancel");
    D.fn = fn;
    D.ctx = ctx;
    PanelDef def = {
        .id = DIALOG_ID, .rows = two ? ROWS_CONFIRM : ROWS_MESSAGE, .nrows = 2, .place = HUD_PLACE_CENTER,
        .modal = true, .title = title, .closable = true, .defaultKey = "dialog.ok",
        .cancelKey = two ? "dialog.cancel" : "dialog.ok", .publish = publish, .on_event = on_event,
        .on_close = on_close,
    };
    if (!panel_open(&def)) finish(false);
}

void dialog_message(const char *title, const char *text) { show(title, text, "OK", NULL, NULL, NULL, false); }

void dialog_confirm(const char *title, const char *text, const char *ok, const char *cancel, DialogFn fn,
                    void *ctx) {
    show(title, text, ok, cancel, fn, ctx, true);
}

bool dialog_is_open(void) { return panel_find(DIALOG_ID) != NULL; }
