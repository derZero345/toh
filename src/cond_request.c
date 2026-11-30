/* Asking which condition to cancel first, and sending OP_CONDITION (see cond_request.h). */
#include "cond_request.h"

#include "conditions.h"
#include "ops.h"
#include "session.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

#define TEXT_MAX (CHAR_NAME_MAX + COND_NAME_MAX + 40)

static struct {
    bool active; /* a gain is waiting for answers */
    uint32_t id, target;
    int def, value;
    ConditionKey order[CONDITIONS_MAX]; /* chosen so far */
    int norder;
    ConditionKey cand[CONDITIONS_MAX]; /* the ones it could cancel next, oldest first */
    char candText[CONDITIONS_MAX][TEXT_MAX];
    int ncand, asking; /* the question is about cand[asking] */
} R;

bool cond_may_change(const Entity *e) {
    if (!e) return false;
    return !session_is_client() || (e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0);
}

static void submit(void) {
    Op op = { .type = OP_CONDITION, .id = R.id, .action = R.def, .value = R.value, .target = R.target,
              .healthMode = COND_GAIN };
    for (int i = 0; i < R.norder; i++) {
        da_push(&op.values, (double)R.order[i].def);
        da_push(&op.values, (double)R.order[i].target);
    }
    R.active = false;
    ops_submit(&op); /* refused: it logged why (a toast shows it) */
    op_free(&op);
}

static bool step(void);

static void answered(bool yes, void *ctx) {
    (void)ctx;
    if (!R.active) return;
    if (yes || R.asking + 2 == R.ncand) { /* yes, or no and only the last one is left: it goes first */
        R.order[R.norder++] = R.cand[yes ? R.asking : R.ncand - 1];
        R.asking = 0;
    } else {
        R.asking++; /* no: ask about the next one */
    }
    step();
}

static bool ask(void) {
    const Entity *e = entity_by_id(R.id);
    char name[CHAR_NAME_MAX + 16], gained[TEXT_MAX], q[3 * TEXT_MAX];
    entity_display_name(e, name, sizeof(name));
    Condition g = { R.def, R.value, R.target };
    cond_text(&g, gained, sizeof(gained));
    snprintf(q, sizeof(q), "%s gains %s: cancel %s first? (y/n)", name, gained, R.candText[R.asking]);
    if (console_confirm(q, answered, NULL)) return true;
    R.active = false;
    console_log("Answer the open question first");
    return false;
}

/* Works out what is left after the chosen order; sends the op, or asks about cand[R.asking]. */
static bool step(void) {
    Entity *e = entity_by_id(R.id);
    if (!e) {
        R.active = false;
        console_log("That character no longer exists");
        return false;
    }
    ConditionList copy = e->conds;
    const ConditionDef *d = cond_def(R.def);
    bool has_boolean = d && d->kind == COND_BOOLEAN && cond_index(&copy, R.def, R.target) >= 0;
    if (has_boolean || R.norder >= CONDITIONS_MAX ||
        cond_cancel(&copy, R.def, R.value, R.target, R.order, R.norder, true) == 0) {
        submit();
        return true;
    }
    R.ncand = cond_candidates(&copy, R.def, R.target, R.cand);
    if (R.ncand < 2) {
        submit();
        return true;
    }
    if (R.asking >= R.ncand) R.asking = 0; /* the list changed while the question was open */
    for (int i = 0; i < R.ncand; i++)
        cond_text(&copy.items[cond_index(&copy, R.cand[i].def, R.cand[i].target)], R.candText[i],
                  sizeof(R.candText[i]));
    return ask();
}

bool cond_gain_request(uint32_t id, int def, int value, uint32_t target) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER) {
        console_log("That character no longer exists");
        return false;
    }
    if (!cond_may_change(e)) {
        console_log("Not your character");
        return false;
    }
    if (R.active) {
        console_log("Answer the open question first");
        return false;
    }
    memset(&R, 0, sizeof(R));
    R.active = true;
    R.id = id;
    R.def = def;
    R.value = value;
    R.target = target;
    return step();
}

bool cond_set_request(uint32_t id, int def, int value, uint32_t target) {
    Entity *e = entity_by_id(id);
    if (!e || e->type != ENTITY_CHARACTER) {
        console_log("That character no longer exists");
        return false;
    }
    if (!cond_may_change(e)) {
        console_log("Not your character");
        return false;
    }
    Op op = { .type = OP_CONDITION, .id = id, .action = def, .value = value, .target = target,
              .healthMode = COND_SET };
    bool ok = ops_submit(&op) == OPR_OK; /* refused: it logged why */
    op_free(&op);
    return ok;
}
