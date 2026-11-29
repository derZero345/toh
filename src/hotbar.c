/* The hotbar's favourite actions (see hotbar.h). */
#include "hotbar.h"

#include "settings.h"

#include <stdio.h>
#include <string.h>

/* The labels and names follow radial_config.c's MINOR / MAJOR entries. */
static const HotbarAction ACTIONS[] = {
    { "move.step", "Step", "Step: 1 tile, 1 stamina", HUD_ACCENT_MINOR },
    { "move.sprint", "Sprint", "Sprint: your speed, 3 stamina, after another move action", HUD_ACCENT_MINOR },
    { "stamina.recover", "Rec", "Recover: 1d4 stamina", HUD_ACCENT_MINOR },
    { "move.walk", "Walk", "Walk: half your speed", HUD_ACCENT_MAJOR },
    { "move.run", "Run", "Run: your speed, 2 stamina", HUD_ACCENT_MAJOR },
    { "move.crawl", "Crawl", "Crawl: half your speed, 2 stamina", HUD_ACCENT_MAJOR },
    { "stamina.full_recover", "Full", "Full Recover: all your stamina", HUD_ACCENT_MAJOR },
    { "attack.test", "Atk", "Test attack (placeholder): range 1, 1d4 damage", HUD_ACCENT_MAJOR },
    { "block.test", "Blk", "Test block (placeholder): your tiles, BV 2", HUD_ACCENT_MAJOR },
    { "block.test_range", "Blk 1", "Test block (placeholder): a tile within 1, BV 2", HUD_ACCENT_MAJOR },
    { "dodge", "Dodge", "Dodge: step to an adjacent tile; attacks on the tile you left meet DV 1d8 + AGI",
      HUD_ACCENT_MAJOR },
};
#define NACTIONS ((int)(sizeof(ACTIONS) / sizeof(ACTIONS[0])))

static const char *const DEFAULTS[HOTBAR_SLOTS] = { "move.walk", "move.run", "move.step", "stamina.recover",
                                                    "stamina.full_recover", "attack.test", "dodge" };

static const HotbarAction *slots[HOTBAR_SLOTS];

const HotbarAction *hotbar_actions(int *n) {
    *n = NACTIONS;
    return ACTIONS;
}

const HotbarAction *hotbar_action(const char *id) {
    for (int i = 0; id && i < NACTIONS; i++)
        if (!strcmp(ACTIONS[i].id, id)) return &ACTIONS[i];
    return NULL;
}

static void save(void) {
    char line[512] = "";
    size_t len = 0;
    for (int i = 0; i < HOTBAR_SLOTS; i++)
        len += (size_t)snprintf(line + len, sizeof(line) - len, "%s%s", i ? "," : "", slots[i] ? slots[i]->id : "");
    settings_set("hotbar", line);
}

void hotbar_load(void) {
    const char *v = settings_get("hotbar");
    if (!v || !v[0]) {
        for (int i = 0; i < HOTBAR_SLOTS; i++) slots[i] = hotbar_action(DEFAULTS[i]);
        return;
    }
    for (int i = 0; i < HOTBAR_SLOTS; i++) slots[i] = NULL;
    int slot = 0;
    for (const char *p = v; slot < HOTBAR_SLOTS; slot++) {
        const char *comma = strchr(p, ',');
        size_t n = comma ? (size_t)(comma - p) : strlen(p);
        char id[64];
        snprintf(id, sizeof(id), "%.*s", (int)(n < sizeof(id) ? n : sizeof(id) - 1), p);
        slots[slot] = hotbar_action(id);
        if (!comma) break;
        p = comma + 1;
    }
}

const char *hotbar_get(int slot) {
    return slot >= 0 && slot < HOTBAR_SLOTS && slots[slot] ? slots[slot]->id : NULL;
}

void hotbar_set(int slot, const char *id) {
    if (slot < 0 || slot >= HOTBAR_SLOTS) return;
    if (id && !hotbar_action(id)) return;
    slots[slot] = id ? hotbar_action(id) : NULL;
    save();
}
