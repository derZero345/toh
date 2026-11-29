/* The Players and Bans panels (panel.h): who is at the table with their colors; for the GM per player Give
 * selected, Kick… and Ban…, and the bans with Unban. A page of PLAYERS_PAGE at a time. */
#ifndef TOH_PLAYERS_UI_H
#define TOH_PLAYERS_UI_H

#include "session.h"

#define PLAYERS_PANEL "players"
#define BANS_PANEL "bans"
#define PLAYERS_PAGE 6

void players_ui_open(void);
int players_ui_page(void);
/* "anna (GM, you) · gold" */
void players_ui_line(const SessionPlayer *p, char *out, size_t cap);

#endif
