/* The initiative strip: a non-modal panel at the top of the map, below the top labels (top_labels.h), open while
 * there is an initiative order. It shows the order (init_view.h) and the :i buttons. */
#ifndef TOH_INIT_UI_H
#define TOH_INIT_UI_H

#define INIT_PANEL "init"

/* Once per frame: opens, rebuilds or closes the strip for the current order and role. */
void init_ui_update(void);

#endif
