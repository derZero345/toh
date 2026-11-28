/* The question card (see question_ui.h). */
#include "question_ui.h"

#include "app.h"
#include "panel.h"
#include "session.h"
#include "session_chip.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static const HudElement TEXT[] = { { .type = HUD_LABEL, .key = "q.text", .width = 300, .lines = 4 } };
static const HudElement BUTTONS[] = {
    { .type = HUD_LABEL, .key = "q.more", .width = 120 }, /* flex: "+2 more waiting" pushes the buttons right */
    { .type = HUD_BUTTON, .key = "q.no", .accent = HUD_ACCENT_RED, .label = "No", .width = 70 },
    { .type = HUD_BUTTON, .key = "q.yes", .accent = HUD_ACCENT_GREEN, .label = "Yes", .width = 70 },
};
#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
static const HudRow ROWS[] = { ROW(TEXT), ROW(BUTTONS) };

static void trim(char *s) {
    size_t n = strlen(s);
    while (n > 0 && s[n - 1] == ' ') s[--n] = '\0';
}

void question_text(const char *question, char *out, size_t cap) {
    snprintf(out, cap, "%s", question ? question : "");
    trim(out);
    size_t n = strlen(out), e = strlen("(y/n)");
    if (n >= e && strcasecmp(out + n - e, "(y/n)") == 0) out[n - e] = '\0';
    trim(out);
}

static void publish(Panel *p) {
    char t[HUD_LABEL_MAX];
    question_text(console_confirm_question(), t, sizeof(t));
    hud_set_label("q.text", t);
    int more = session_requests_waiting();
    char m[HUD_TEXT_MAX] = "";
    if (more > 0) snprintf(m, sizeof(m), "+%d more waiting", more);
    hud_set_label("q.more", m);
    hud_set_button("q.no", "No", true, NULL);
    hud_set_button("q.yes", "Yes", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(ev->key, "q.yes")) console_answer(true);
    else if (!strcmp(ev->key, "q.no")) console_answer(false);
}

/* x far right: the placement keeps it inside the window, so it sits in the top right corner */
static const PanelDef CARD = {
    .id = QUESTION_PANEL, .rows = ROWS, .nrows = 2, .place = HUD_PLACE_AT, .x = 100000, .y = 0,
    .title = "Question", .publish = publish, .on_event = on_event,
};

void question_ui_update(void) {
    bool asked = console_confirm_question() != NULL;
    Panel *p = panel_find(QUESTION_PANEL);
    if (asked && !p) {
        PanelDef def = CARD; /* under the session chip while it is shown */
        def.y = session_chip_bottom() + (session_chip_bottom() > 0 ? 4 : 0);
        panel_open(&def);
    }
    else if (!asked && p) panel_close(p);
}
