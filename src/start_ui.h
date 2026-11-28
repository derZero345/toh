/* The start screen: a modal panel (panel.h) shown at launch with Play, Host a table…, Join a table… and Load a
 * table…. There is no Quit button: :q in the console quits, as always. */
#ifndef TOH_START_UI_H
#define TOH_START_UI_H

#define START_PANEL "start"

void start_ui_open(void);
void start_ui_close(void);

#endif
