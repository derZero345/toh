/* The session chip: a small button in the top right corner while hosting or at a table ("Hosting · 3 players"),
 * a panel (panel.h). A click opens its menu: Show the join code, Stop hosting… / Leave the table…. */
#ifndef TOH_SESSION_CHIP_H
#define TOH_SESSION_CHIP_H

#include <stdbool.h>
#include <stddef.h>

#define SESSION_CHIP_PANEL "session.chip"
#define SESSION_CHIP_MENU "session.chip.menu"

/* Once per frame before panel_update: opens the chip while there is a session, closes it when there is none. */
void session_chip_update(void);
/* The chip's text; false without a session. */
bool session_chip_text(char *out, size_t cap);
/* Stop hosting / leave, after asking (also ☰ → Session). */
void session_chip_stop_hosting(void);
void session_chip_leave(void);
/* The chip's bottom edge, or 0 while it isn't shown (the question card opens below it). */
float session_chip_bottom(void);

#endif
