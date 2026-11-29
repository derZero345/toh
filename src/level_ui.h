/* The Level tool's strip: a small non-modal panel beside the toolbox while the tool is selected, with the mode (Set,
 * Raise / lower), the brush level and a short help. */
#ifndef TOH_LEVEL_UI_H
#define TOH_LEVEL_UI_H

#include <stdbool.h>

#include "hud.h"

#define LEVEL_STRIP_PANEL "level.strip"

/* Once per frame: shown, with its top left corner at x, y (beside the tool); or closed. */
void level_ui_update(bool shown, float x, float y);
/* The strip's events (the tests call it directly). */
void level_ui_event(const HudEvent *ev);

#endif
