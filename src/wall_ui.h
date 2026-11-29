/* The wall tool's strip: a small non-modal panel beside the toolbox while the tool is selected, with the current
 * picture and Change picture…. */
#ifndef TOH_WALL_UI_H
#define TOH_WALL_UI_H

#include <stdbool.h>

#define WALL_STRIP_PANEL "wall.strip"

/* Once per frame: shown, with its top left corner at x, y (beside the tool); or closed. */
void wall_ui_update(bool shown, float x, float y);

#endif
