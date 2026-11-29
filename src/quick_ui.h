/* The quick HP / stamina popup (panel.h): a number and Damage / Heal / Set (HP) or Spend / Recover / Set (stamina),
 * the changes :c damage / heal / hp / spend / recover / stamina make. The HUD's bars and the sheet open it. */
#ifndef TOH_QUICK_UI_H
#define TOH_QUICK_UI_H

#include "hud.h"

#define QUICK_PANEL "quick"

typedef enum { QUICK_HP, QUICK_STAMINA } QuickWhat;

/* For character id, with its top left corner near x, y (kept inside the window). */
void quick_ui_open(uint32_t id, QuickWhat what, float x, float y);
void quick_ui_event(const HudEvent *ev); /* the panel's events (public for the tests) */

#endif
