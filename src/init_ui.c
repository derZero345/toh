/* The initiative strip (see init_ui.h). */
#include "init_ui.h"

#include "app.h"
#include "commands.h"
#include "dialog.h"
#include "init_view.h"
#include "panel.h"
#include "session.h"
#include "top_labels.h"

#include <stdio.h>
#include <string.h>

static const char *const PIC_KEYS[INIT_VIEW_PAGE] = { "it.0.pic", "it.1.pic", "it.2.pic", "it.3.pic",
                                                      "it.4.pic", "it.5.pic", "it.6.pic", "it.7.pic" };
static const char *const NAME_KEYS[INIT_VIEW_PAGE] = { "it.0", "it.1", "it.2", "it.3", "it.4", "it.5", "it.6", "it.7" };
#define ENTRY_W 96 /* a name button */
#define PIC_W 40   /* a portrait; the row lays the portraits out at the name buttons' spacing */

static HudElement pics[INIT_VIEW_PAGE], names[INIT_VIEW_PAGE], buttons[HUD_MAX_ROW_ELEMENTS];
static HudRow rows[3];
static int built = -1; /* the layout the rows were built for (layout_key); -1 = none */
static int page = -1;  /* -1: follow the current turn */
static uint32_t last_turn;
static InitView V;

static bool gm(void) { return !session_is_client(); }

/* what the rows depend on: the entries on the page, the GM's buttons, the paging */
static int layout_key(void) { return V.count + (gm() ? 100 : 0) + (V.pages > 1 ? 1000 : 0); }

static HudElement button(const char *key, const char *label, HudAccent accent, float w) {
    return (HudElement){ .type = HUD_BUTTON, .key = key, .accent = accent, .label = label, .width = w };
}

static int build(void) {
    int r = 0, nb = 0;
    for (int i = 0; i < V.count; i++) { /* the strip is only open with an order: count >= 1 */
        pics[i] = (HudElement){ .type = HUD_IMAGE, .key = PIC_KEYS[i], .width = PIC_W };
        names[i] = button(NAME_KEYS[i], "", HUD_ACCENT_GREY, ENTRY_W);
    }
    rows[r++] = (HudRow){ pics, V.count };
    rows[r++] = (HudRow){ names, V.count };
    if (V.pages > 1) {
        buttons[nb++] = button("it.prev", "<", HUD_ACCENT_GREY, 40);
        buttons[nb++] = button("it.next", ">", HUD_ACCENT_GREY, 40);
    }
    if (gm()) {
        buttons[nb++] = button("it.step", "Next", HUD_ACCENT_GREEN, 110);
        buttons[nb++] = button("it.addall", "Add all", HUD_ACCENT_BLUE, 90);
        buttons[nb++] = button("it.addsel", "Add selected", HUD_ACCENT_BLUE, 120);
        buttons[nb++] = button("it.remove", "Remove selected", HUD_ACCENT_GREY, 140);
        buttons[nb++] = button("it.markers", "Markers", HUD_ACCENT_GREY, 90);
        buttons[nb++] = button("it.clear", "End initiative…", HUD_ACCENT_RED, 130);
    } else {
        buttons[nb++] = button("it.endturn", "End my turn", HUD_ACCENT_GREEN, 130);
    }
    rows[r++] = (HudRow){ buttons, nb };
    return r;
}

static void publish(Panel *p) {
    if (layout_key() != built) {
        built = layout_key();
        panel_set_rows(p, rows, build());
    }
    /* below the top labels, right of the toolbox */
    TopLabel l[TOP_LABELS_MAX];
    hud_set_placement(HUD_PLACE_AT, (float)gh->toolbox.size + 8, 8 + (float)top_labels(l) * TOP_LABEL_ROW_H);
    static const HudAccent ACC[] = { [INIT_LATER] = HUD_ACCENT_GREY, [INIT_NEXT] = HUD_ACCENT_GOLD,
                                     [INIT_CURRENT] = HUD_ACCENT_GREEN };
    for (int i = 0; i < V.count; i++) {
        char t[HUD_TEXT_MAX];
        snprintf(t, sizeof(t), "%d %s", V.entries[i].place, V.entries[i].name);
        hud_set_image(PIC_KEYS[i], V.entries[i].image);
        hud_set_button(NAME_KEYS[i], t, true, NULL);
        hud_set_button_accent(NAME_KEYS[i], ACC[V.entries[i].state]);
    }
    hud_set_button("it.prev", "<", V.page > 0, "First page");
    hud_set_button("it.next", ">", V.page + 1 < V.pages, "Last page");
    hud_set_button("it.step", V.step, V.may_step, NULL);
    hud_set_tip("it.step", V.step_tip);
    hud_set_button("it.addall", "Add all", true, NULL);
    hud_set_button("it.addsel", "Add selected", gh->selectedEntities.count > 0, "Select something first");
    hud_set_button("it.remove", "Remove selected", cmd_init_selected_in() > 0, "Nothing selected is in the order");
    hud_set_button("it.markers", "Markers", true, NULL);
    hud_set_button("it.clear", "End initiative…", true, NULL);
    hud_set_button("it.endturn", "End my turn", V.may_end_turn, V.end_turn_why);
}

static void clear_answer(bool ok, void *ctx) {
    if (ok) cmd_init_clear();
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    const char *k = ev->key;
    if (!strcmp(k, "it.prev") && V.page > 0) page = V.page - 1;
    else if (!strcmp(k, "it.next") && V.page + 1 < V.pages) page = V.page + 1;
    else if (!strcmp(k, "it.step") || !strcmp(k, "it.endturn")) cmd_init_next();
    else if (!strcmp(k, "it.addall")) cmd_init_add_all();
    else if (!strcmp(k, "it.addsel")) cmd_init_add_selected();
    else if (!strcmp(k, "it.remove")) cmd_init_remove_selected();
    else if (!strcmp(k, "it.markers")) cmd_init_show();
    else if (!strcmp(k, "it.clear"))
        dialog_confirm("End initiative", "End initiative? The order and this round's declarations go.", "End",
                       "Cancel", clear_answer, NULL);
    else
        for (int i = 0; i < V.count; i++)
            if (!strcmp(k, NAME_KEYS[i])) {
                Entity *e = entity_by_id(V.entries[i].id);
                if (!e) return;
                da_clear(&gh->selectedEntities);
                da_push(&gh->selectedEntities, e->id);
                gfx_center_on(e->tile);
            }
}

static void on_close(Panel *p) { built = -1; }

void init_ui_update(void) {
    uint32_t turn = gh->currentTurn ? gh->currentTurn->id : 0;
    if (turn != last_turn) { /* the turn moved on: follow it */
        last_turn = turn;
        page = -1;
    }
    init_view(&V, page);
    bool shown = V.total > 0;
    bool open = panel_find(INIT_PANEL) != NULL;
    if (!shown) {
        if (open) panel_close_id(INIT_PANEL);
        return;
    }
    if (open) return;
    built = layout_key();
    PanelDef def = { .id = INIT_PANEL, .rows = rows, .nrows = build(), .place = HUD_PLACE_AT,
                     .x = (float)gh->toolbox.size + 8, .y = 4, .passive = true, .publish = publish, .on_event = on_event,
                     .on_close = on_close };
    panel_open(&def);
}
