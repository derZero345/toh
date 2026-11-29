/* Waypoints without the console: the Waypoints panel (☰ → View; everyone; the GM also deletes) with Go to, and the
 * name dialog the tile menu's "Make a waypoint here…" opens (the GM). */
#ifndef TOH_WAYPOINTS_UI_H
#define TOH_WAYPOINTS_UI_H

#include "app.h" /* Hex */
#include "hud.h"

#define WAYPOINTS_PANEL "waypoints"
#define WAYPOINT_NAME_PANEL "waypoint.name"
#define WAYPOINTS_PAGE 8

void waypoints_ui_open(void);
int waypoints_ui_page(void);
void waypoints_ui_event(const HudEvent *ev); /* the list's events (public for the tests) */

void waypoints_ui_name_open(Hex tile);
bool waypoints_ui_name_moves(void); /* the typed name is an existing waypoint's: the button says Move */
void waypoints_ui_name_event(const HudEvent *ev);

#endif
