/* The quick HP / stamina popup (see quick_ui.h). */
#include "quick_ui.h"

#include "app.h"
#include "ops.h"
#include "panel.h"
#include "savefmt.h"
#include "session.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const HudElement WHAT[] = { { .type = HUD_LABEL, .key = "qk.what", .width = 330 } };
static const HudElement FORM[] = {
    { .type = HUD_TEXTFIELD, .key = "qk.n", .accent = HUD_ACCENT_GOLD, .label = "0", .width = 80, .max_len = 8 },
    { .type = HUD_BUTTON, .key = "qk.minus", .accent = HUD_ACCENT_RED, .label = "Damage", .width = 80 },
    { .type = HUD_BUTTON, .key = "qk.plus", .accent = HUD_ACCENT_GREEN, .label = "Heal", .width = 80 },
    { .type = HUD_BUTTON, .key = "qk.set", .accent = HUD_ACCENT_GREY, .label = "Set", .width = 60 },
};
static const HudRow ROWS[] = { ROW(WHAT), ROW(FORM) };

static struct {
    uint32_t id;
    QuickWhat what;
    char text[16];
    bool focus;
} Q;

/* The field as a whole number in -SAVEFMT_MAX_HP..SAVEFMT_MAX_HP. */
static bool number(int *out) {
    const char *s = Q.text;
    while (isspace((unsigned char)*s)) s++;
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s) return false;
    while (isspace((unsigned char)*end)) end++;
    if (*end || v < -SAVEFMT_MAX_HP || v > SAVEFMT_MAX_HP) return false;
    *out = (int)v;
    return true;
}

static bool may_change(const Entity *e) {
    return !session_is_client() || (e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0);
}

static void publish(Panel *p) {
    Entity *e = entity_by_id(Q.id);
    if (!e || e->type != ENTITY_CHARACTER || (Q.what == QUICK_STAMINA && e->maxStamina <= 0)) {
        panel_close(p);
        return;
    }
    char name[CHAR_NAME_MAX + 16], t[HUD_LABEL_MAX];
    entity_display_name(e, name, sizeof(name));
    if (Q.what == QUICK_HP) snprintf(t, sizeof(t), "%s: HP %d/%d", name, e->health, e->maxHealth);
    else snprintf(t, sizeof(t), "%s: stamina %d/%d", name, e->stamina, e->maxStamina);
    hud_set_label("qk.what", t);
    hud_set_textfield("qk.n", Q.text);
    int v = 0;
    bool ok = number(&v), hp = Q.what == QUICK_HP;
    const char *why = !may_change(e) ? "Not your character" : !ok ? "Type a whole number" : NULL;
    const char *change_why = why       ? why
                             : v < 0   ? (hp ? "Damage and heal take 0 or more" : "Spend and recover take 0 or more")
                                       : NULL;
    hud_set_button("qk.minus", hp ? "Damage" : "Spend", change_why == NULL, change_why);
    hud_set_button("qk.plus", hp ? "Heal" : "Recover", change_why == NULL, change_why);
    hud_set_button("qk.set", "Set", why == NULL, why);
    if (Q.focus) {
        hud_focus("qk.n");
        Q.focus = false;
    }
}

static void submit(int mode, int value) {
    Op op = { .type = Q.what == QUICK_HP ? OP_SET_HEALTH : OP_SET_STAMINA, .healthMode = mode, .value = value };
    da_push(&op.ids, Q.id);
    ops_submit(&op); /* refused: it logged why (a toast shows it) */
    op_free(&op);
}

void quick_ui_event(const HudEvent *ev) {
    const char *k = ev->key ? ev->key : "";
    if (ev->type == HUD_EV_TEXT && !strcmp(k, "qk.n")) {
        snprintf(Q.text, sizeof(Q.text), "%s", ev->text);
        return;
    }
    if (ev->type != HUD_EV_BUTTON) return;
    int v;
    if (!number(&v)) return;
    bool hp = Q.what == QUICK_HP;
    if (!strcmp(k, "qk.minus") && v >= 0) submit(hp ? HEALTH_CHANGE : STAMINA_SPEND, hp ? -v : v);
    else if (!strcmp(k, "qk.plus") && v >= 0) submit(HEALTH_CHANGE, v);
    else if (!strcmp(k, "qk.set")) submit(HEALTH_SET, v);
    else return;
    panel_close_id(QUICK_PANEL);
}

static void on_event(Panel *p, const HudEvent *ev) { quick_ui_event(ev); }

void quick_ui_open(uint32_t id, QuickWhat what, float x, float y) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER || (what == QUICK_STAMINA && e->maxStamina <= 0)) return;
    Q.id = id;
    Q.what = what;
    Q.text[0] = '\0';
    Q.focus = true;
    PanelDef def = { .id = QUICK_PANEL, .rows = ROWS, .nrows = 2, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .closeOnOutside = true, .defaultKey = "qk.minus", .publish = publish, .on_event = on_event };
    panel_open(&def);
}
