/* The hotbar slot picker (see hotbar_ui.h). */
#include "hotbar_ui.h"

#include "hotbar.h"
#include "panel.h"

#include <stdio.h>
#include <string.h>

#define MAX_ACTIONS (HUD_MAX_ROWS - 1) /* and the Empty slot row */
static const char *const KEYS[MAX_ACTIONS] = { "hb.0", "hb.1", "hb.2", "hb.3", "hb.4", "hb.5",
                                               "hb.6", "hb.7", "hb.8", "hb.9", "hb.10" };

static HudElement elems[MAX_ACTIONS + 1];
static HudRow rows[MAX_ACTIONS + 1];
static int nrows, slot;
static char title[16];

static void build(void) {
    int n;
    const HotbarAction *a = hotbar_actions(&n);
    nrows = 0;
    for (int i = 0; i < n && i < MAX_ACTIONS; i++) {
        elems[nrows] = (HudElement){ .type = HUD_BUTTON, .key = KEYS[i], .accent = a[i].accent, .width = 400 };
        rows[nrows] = (HudRow){ &elems[nrows], 1 };
        nrows++;
    }
    elems[nrows] = (HudElement){ .type = HUD_BUTTON, .key = "hb.empty", .accent = HUD_ACCENT_GREY, .width = 400 };
    rows[nrows] = (HudRow){ &elems[nrows], 1 };
    nrows++;
}

/* prefix + name in a button label (HUD_TEXT_MAX); a longer name is cut at a word and ends in "..." */
static void fit(char *out, size_t cap, const char *prefix, const char *name) {
    int len = snprintf(out, cap, "%s%s", prefix, name);
    if (len < (int)cap) return;
    size_t keep = cap - 4; /* room for "..." */
    while (keep > strlen(prefix) && out[keep] != ' ') keep--;
    while (keep > strlen(prefix) && (out[keep - 1] == ' ' || out[keep - 1] == ',' || out[keep - 1] == ';')) keep--;
    snprintf(out + keep, cap - keep, "...");
}

static void publish(Panel *p) {
    (void)p;
    int n;
    const HotbarAction *a = hotbar_actions(&n);
    const char *cur = hotbar_get(slot);
    for (int i = 0; i < n && i < MAX_ACTIONS; i++) {
        char t[HUD_TEXT_MAX];
        fit(t, sizeof(t), cur && !strcmp(cur, a[i].id) ? "* " : "", a[i].name);
        hud_set_button(KEYS[i], t, true, NULL);
        if (strcmp(t + (t[0] == '*' ? 2 : 0), a[i].name)) hud_set_tip(KEYS[i], a[i].name); /* cut: the whole name */
    }
    hud_set_button("hb.empty", cur ? "Empty slot" : "* Empty slot", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    int n;
    const HotbarAction *a = hotbar_actions(&n);
    if (!strcmp(ev->key, "hb.empty")) hotbar_set(slot, NULL);
    else
        for (int i = 0; i < n && i < MAX_ACTIONS; i++)
            if (!strcmp(ev->key, KEYS[i])) hotbar_set(slot, a[i].id);
    panel_close(p);
}

void hotbar_ui_open(int s, float x, float y) {
    if (s < 0 || s >= HOTBAR_SLOTS) return;
    panel_close_id(HOTBAR_PANEL);
    slot = s;
    snprintf(title, sizeof(title), "Slot %d", s == 9 ? 0 : s + 1);
    build();
    PanelDef def = { .id = HOTBAR_PANEL, .rows = rows, .nrows = nrows, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .closeOnOutside = true, .title = title, .publish = publish, .on_event = on_event };
    panel_open(&def);
}
