/* The Parties panel (see parties_ui.h). */
#include "parties_ui.h"

#include "app.h"
#include "panel.h"
#include "party.h"
#include "session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const char *const LINE_KEYS[PARTIES_PAGE] = { "pa.0", "pa.1", "pa.2", "pa.3", "pa.4" };
static const HudElement L0[] = { { .type = HUD_LABEL, .key = "pa.0", .width = 560, .lines = 3 } };
static const HudElement L1[] = { { .type = HUD_LABEL, .key = "pa.1", .width = 560, .lines = 3 } };
static const HudElement L2[] = { { .type = HUD_LABEL, .key = "pa.2", .width = 560, .lines = 3 } };
static const HudElement L3[] = { { .type = HUD_LABEL, .key = "pa.3", .width = 560, .lines = 3 } };
static const HudElement L4[] = { { .type = HUD_LABEL, .key = "pa.4", .width = 560, .lines = 3 } };
static const HudElement NAV[] = {
    { .type = HUD_BUTTON, .key = "pa.prev", .accent = HUD_ACCENT_GREY, .label = "<", .width = 50 },
    { .type = HUD_LABEL, .key = "pa.page", .width = 140 },
    { .type = HUD_BUTTON, .key = "pa.next", .accent = HUD_ACCENT_GREY, .label = ">", .width = 50 },
    { .type = HUD_LABEL, .key = "pa.gap", .width = 200 },
    { .type = HUD_BUTTON, .key = "pa.close", .accent = HUD_ACCENT_GREEN, .label = "Close", .width = 100 },
};
static const HudRow ROWS[] = { ROW(L0), ROW(L1), ROW(L2), ROW(L3), ROW(L4), ROW(NAV) };

static int page;

static const char *viewer(void) { return session_is_client() ? session_my_name() : NULL; }

int parties_ui_page(void) { return page; }

/* party_list fills from the first party: line i needs the first page * PARTIES_PAGE + i + 1 of them */
void parties_ui_line(int i, char *out, size_t cap) {
    out[0] = '\0';
    int n = party_list(viewer(), NULL, 0);
    if (n == 0) {
        if (i == 0) snprintf(out, cap, "%s", viewer() ? "None of your characters is in a party" : "No parties");
        return;
    }
    int at = page * PARTIES_PAGE + i;
    if (i < 0 || i >= PARTIES_PAGE || at >= n) return;
    PartyInfo *p = malloc(sizeof(PartyInfo) * (size_t)(at + 1));
    if (!p) abort();
    party_list(viewer(), p, at + 1);
    snprintf(out, cap, "%s: %s", p[at].name, p[at].members);
    free(p);
}

static int pages(void) {
    int n = party_list(viewer(), NULL, 0);
    return n == 0 ? 1 : (n + PARTIES_PAGE - 1) / PARTIES_PAGE;
}

static void publish(Panel *pn) {
    int np = pages();
    if (page >= np) page = np - 1;
    char t[PARTIES_LINE_MAX];
    for (int i = 0; i < PARTIES_PAGE; i++) {
        parties_ui_line(i, t, sizeof(t));
        hud_set_label(LINE_KEYS[i], t);
    }
    snprintf(t, sizeof(t), "Page %d of %d", page + 1, np);
    hud_set_label("pa.page", t);
    hud_set_button("pa.prev", "<", page > 0, "First page");
    hud_set_button("pa.next", ">", page + 1 < np, "Last page");
    hud_set_button("pa.close", "Close", true, NULL);
}

static void on_event(Panel *pn, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    if (!strcmp(ev->key, "pa.prev") && page > 0) page--;
    else if (!strcmp(ev->key, "pa.next") && page + 1 < pages()) page++;
    else if (!strcmp(ev->key, "pa.close")) panel_close(pn);
}

void parties_ui_open(void) {
    page = 0;
    PanelDef def = { .id = PARTIES_PANEL, .rows = ROWS, .nrows = (int)(sizeof(ROWS) / sizeof(ROWS[0])),
                     .place = HUD_PLACE_CENTER, .title = "Parties", .closable = true, .cancelKey = "pa.close",
                     .publish = publish, .on_event = on_event };
    panel_open(&def);
}
