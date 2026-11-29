/* What the initiative strip (init_ui.h) shows: one page of the order with each entry's state, the GM's step button
 * and a player's End my turn. No drawing. */
#ifndef TOH_INIT_VIEW_H
#define TOH_INIT_VIEW_H

#include "app.h"

#define INIT_VIEW_PAGE 8

typedef enum { INIT_LATER, INIT_NEXT, INIT_CURRENT } InitState;

typedef struct {
    uint32_t id;
    int place; /* 1-based place in the order */
    char name[CHAR_NAME_MAX + 16];
    Texture *image; /* borrowed */
    InitState state;
} InitEntryView;

typedef struct {
    int total, pages, page, count; /* count: entries on this page */
    InitEntryView entries[INIT_VIEW_PAGE];
    char step[24], step_tip[96]; /* the GM's step button and its hover text */
    bool may_step;
    bool may_end_turn; /* a player: End my turn */
    char end_turn_why[64];
} InitView;

/* page: that page (clamped); -1: the page with the current turn (the next one before the round starts). */
void init_view(InitView *v, int page);

#endif
