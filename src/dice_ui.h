/* The dice tray: die buttons with a count and a modifier, a free spec field and the last rolls. A non-modal panel
 * right of the toolbox; the die button above the log button and ☰ → View → Dice tray open it. */
#ifndef TOH_DICE_UI_H
#define TOH_DICE_UI_H

#include "hud.h"

#define DICE_PANEL "dice"

void dice_ui_toggle(void);
bool dice_ui_open(void);
void dice_ui_event(const HudEvent *ev); /* the panel's events; exposed for tests */
const char *dice_ui_status(void);       /* "" or the last error */

#endif
