/* What the initiative strip shows (see init_view.h). */
#include "init_view.h"

#include "phases.h"
#include "session.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static bool mine(const Entity *e) {
    return e && e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0;
}

void init_view(InitView *v, int page) {
    memset(v, 0, sizeof(*v));
    int n = gh->init.count;
    v->total = n;
    v->pages = n == 0 ? 1 : (n + INIT_VIEW_PAGE - 1) / INIT_VIEW_PAGE;
    int cur = gh->currentTurn ? gh->currentTurnIndex : -1;
    int next = n == 0 ? -1 : (cur + 1) % n;
    if (page < 0) page = (cur >= 0 ? cur : 0) / INIT_VIEW_PAGE;
    v->page = page >= v->pages ? v->pages - 1 : page;
    for (int i = v->page * INIT_VIEW_PAGE; i < n && v->count < INIT_VIEW_PAGE; i++) {
        InitEntryView *o = &v->entries[v->count++];
        Entity *e = gh->init.items[i].entity;
        o->id = e->id;
        o->place = i + 1;
        o->image = e->image;
        entity_display_name(e, o->name, sizeof(o->name));
        o->state = i == cur ? INIT_CURRENT : i == next ? INIT_NEXT : INIT_LATER;
    }
    char name[CHAR_NAME_MAX + 16] = "";
    if (gh->currentTurn) entity_display_name(gh->currentTurn, name, sizeof(name));
    if (!gh->currentTurn) {
        snprintf(v->step, sizeof(v->step), "Start round");
        snprintf(v->step_tip, sizeof(v->step_tip), "Starts the declaration at the top of the order");
    } else if (gh->phase == PHASE_DECLARE) {
        snprintf(v->step, sizeof(v->step), "Next");
        snprintf(v->step_tip, sizeof(v->step_tip), "Ends %s's declaring turn", name);
    } else if (!gh->resolveDone) {
        snprintf(v->step, sizeof(v->step), "Resolve");
        snprintf(v->step_tip, sizeof(v->step_tip), "Resolves %s's declarations", name);
    } else {
        snprintf(v->step, sizeof(v->step), "Next round");
        snprintf(v->step_tip, sizeof(v->step_tip), "Starts the next round's declaration");
    }
    v->may_step = n > 0 && !session_is_client();
    bool declaring = gh->currentTurn && gh->phase == PHASE_DECLARE;
    v->may_end_turn = declaring && mine(gh->currentTurn);
    snprintf(v->end_turn_why, sizeof(v->end_turn_why), "%s",
             v->may_end_turn                                 ? ""
             : gh->currentTurn && gh->phase == PHASE_RESOLVE ? "Only the GM steps the resolution"
                                                             : "Not your turn");
}
