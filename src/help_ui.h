/* The Controls help: a modal panel (panel.h) with the pages of help_text.h behind tabs. ☰ → Help → Controls… and
 * F1 open it. */
#ifndef TOH_HELP_UI_H
#define TOH_HELP_UI_H

#include "hud.h"

#define HELP_PANEL "help"

void help_ui_open(void);                /* on the page shown last; nothing if it is open already */
void help_ui_event(const HudEvent *ev); /* the panel's events (public for the tests) */
int help_ui_page(void);

#endif
