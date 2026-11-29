/* The labels at the top of the map, top to bottom: GM MODE (the local :gm), TEST MODE (:tm, the whole table), the
 * round's phase (phases.h). graphics.c draws them; the order is here so the tests can check it. */
#ifndef TOH_TOP_LABELS_H
#define TOH_TOP_LABELS_H

#include "app.h"
#include "hud_theme.h"

#define TOP_LABELS_MAX 3
#define TOP_LABEL_ROW_H 36 /* one label row and its gap (graphics.c draws row r at y = 8 + r * this) */

typedef struct {
    char text[CHAR_NAME_MAX + 48];
    HudAccent accent;
} TopLabel;

int top_labels(TopLabel out[TOP_LABELS_MAX]);

#endif
