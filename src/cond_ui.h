/* The conditions popups (panel.h): the Conditions card of one character (its conditions with − / + and Remove, and
 * Add…), the Add popup (one button per condition) and the gain popup (the value, or the character it points at).
 * The sheet's Conditions… button and the HUD's condition chips open the card. Changes go through cond_request.h. */
#ifndef TOH_COND_UI_H
#define TOH_COND_UI_H

#include "hud.h"

#define COND_PANEL "conditions"
#define COND_ADD_PANEL "cond.add"
#define COND_GAIN_PANEL "cond.gain"

/* The card of character id with its top left corner near x, y (kept inside the window). */
void cond_ui_open(uint32_t id, float x, float y);

#endif
