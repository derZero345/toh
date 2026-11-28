/* The Settings dialog: a modal panel (panel.h) with the theme, the UI size, the HUD, the pop-up messages, the
 * tile coordinates and Clear log. Every change applies at once through the same functions as the commands. */
#ifndef TOH_SETTINGS_UI_H
#define TOH_SETTINGS_UI_H

#include "hud.h"

#define SETTINGS_PANEL "settings"

void settings_ui_open(void);
void settings_ui_event(const HudEvent *ev); /* the panel's events (public for the tests) */

#endif
