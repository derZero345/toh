/* The character sheet: a non-modal panel (panel.h) at the right edge for one character. The GM edits what :c sets,
 * an owner the name, a party member only reads it. Changes wait for Apply (sheet.h holds them). */
#ifndef TOH_SHEET_UI_H
#define TOH_SHEET_UI_H

#include "hud.h"

#define SHEET_PANEL "sheet"
#define SHEET_OWNERS_PANEL "sheet.owners" /* the GM's list of players for the Owner field */
#define SHEET_PARTIES_PANEL "sheet.parties" /* the GM's list of parties for the Party field */

/* Opens the sheet for character id (one the local user may see, hud_can_see); with unapplied changes to another
 * character it asks first. */
void sheet_ui_open(uint32_t id);
uint32_t sheet_ui_character(void); /* 0 when closed */
bool sheet_ui_dirty(void);
void sheet_ui_event(const HudEvent *ev); /* the panel's events (public for the tests) */

#endif
