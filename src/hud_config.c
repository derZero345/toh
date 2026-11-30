/* The HUD's rows, top to bottom, with their elements left to right. Edit this table to change the HUD; the keys
 * connect elements to the values hud_game.c publishes (see hud.h). */
#include "hud.h"

static const HudElement RESOURCES[] = {
    { .type = HUD_PILL, .key = "pill.left", .accent = HUD_ACCENT_GREY },
    { .type = HUD_BAR, .key = "hp", .accent = HUD_ACCENT_RED, .two_sided = true, .label = "Click: change HP" },
    { .type = HUD_PILL, .key = "pill.right", .accent = HUD_ACCENT_GREY },
};

/* two-sided: :c stamina can set it below 0. Centred like the HP bar, so their 0 points line up. */
static const HudElement STAMINA[] = {
    { .type = HUD_BAR, .key = "stamina", .accent = HUD_ACCENT_GREEN, .two_sided = true, .thin = true,
      .label = "Click: change stamina" },
};

static const HudElement HOTBAR[] = {
    { .type = HUD_HOTBAR, .key = "hotbar", .accent = HUD_ACCENT_BLUE, .slots = 10 },
};

#define ROW(elements) { elements, (int)(sizeof(elements) / sizeof(elements[0])) }

const HudRow HUD_ROWS[] = { ROW(RESOURCES), ROW(STAMINA), ROW(HOTBAR) };
const int HUD_NROWS = (int)(sizeof(HUD_ROWS) / sizeof(HUD_ROWS[0]));

const char *const HUD_COND_KEYS[HUD_COND_CHIPS] = { "cond.0", "cond.1", "cond.2", "cond.3" };

static const HudElement CONDS[HUD_COND_CHIPS + 1] = {
    { .type = HUD_BUTTON, .key = "cond.0", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.1", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.2", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.3", .accent = HUD_ACCENT_GREY, .width = 120 },
    { .type = HUD_BUTTON, .key = "cond.more", .accent = HUD_ACCENT_GREY, .width = 56 },
};

/* one row set per chip count: 1..4 chips, or 4 chips and "+N" */
static const HudRow WITH_CONDS[HUD_COND_CHIPS + 1][4] = {
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 1 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 2 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 3 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 4 }, ROW(HOTBAR) },
    { ROW(RESOURCES), ROW(STAMINA), { CONDS, 5 }, ROW(HOTBAR) },
};

void hud_config_conditions(int n, const HudRow **rows, int *count) {
    if (n <= 0) {
        *rows = HUD_ROWS;
        *count = HUD_NROWS;
        return;
    }
    int k = n > HUD_COND_CHIPS ? HUD_COND_CHIPS + 1 : n;
    *rows = WITH_CONDS[k - 1];
    *count = 4;
}
