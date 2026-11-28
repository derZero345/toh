/* The Host and Join dialogs (modal panels, panel.h): the start screen and ☰ → Session open them. They run :host /
 * :join (session.h) and follow the session every frame. */
#ifndef TOH_SESSION_UI_H
#define TOH_SESSION_UI_H

#define HOST_PANEL "host"
#define JOIN_PANEL "join"

void session_ui_host_open(void);
void session_ui_join_open(void);
void session_ui_host_show_code(void); /* the Host dialog showing our join code (while hosting) */

#endif
