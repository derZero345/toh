/* The hotbar's ten favourite actions: action ids (radial_game_action_why), saved as "hotbar = id,id,…" in
 * settings.txt. An empty entry is an empty slot. No drawing. */
#ifndef TOH_HOTBAR_H
#define TOH_HOTBAR_H

#include "hud.h"

#define HOTBAR_SLOTS 10

typedef struct {
    const char *id;
    const char *label; /* in the slot: at most 5 characters */
    const char *name;  /* the hover text and the picker */
    HudAccent accent;  /* HUD_ACCENT_MINOR / HUD_ACCENT_MAJOR, as in the action menu */
} HotbarAction;

const HotbarAction *hotbar_actions(int *n); /* every action, in the action menu's order */
const HotbarAction *hotbar_action(const char *id); /* NULL if unknown */

void hotbar_load(void);                    /* from settings ("hotbar"); the defaults when it is missing or empty */
const char *hotbar_get(int slot);          /* the action id, NULL = empty */
void hotbar_set(int slot, const char *id); /* NULL = empty; an unknown id is ignored; saves */

#endif
