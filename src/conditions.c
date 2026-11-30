/* Conditions (see conditions.h). */
#include "conditions.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* The game's table: the rulebook's conditions (Notion: Tales of Honor → Conditions database), without the ones
 * marked WIP. Ids are saved: never change or reuse one. Opposes follows the database's Opposes column (one side
 * listing it is enough). Drunk is stage-based in the rulebook; its value is the stage. */
#define V COND_VALUE
#define B COND_BOOLEAN
#define HARM COND_HARMFUL
#define GOOD COND_BENEFICIAL
#define NEUT COND_NEUTRAL
static const ConditionDef GAME_DEFS[] = {
    { "cond.bleeding", "bleeding", "Bleeding", V, false, HARM, { NULL } },
    { "cond.burning", "burning", "Burning", V, false, HARM, { NULL } },
    { "cond.confused", "confused", "Confused", V, false, HARM, { "cond.focused" } },
    { "cond.drunk", "drunk", "Drunk", V, false, HARM, { NULL } },
    { "cond.dying", "dying", "Dying", B, false, HARM, { NULL } },
    { "cond.emaciated", "emaciated", "Emaciated", B, false, HARM, { NULL } },
    { "cond.exhausted", "exhausted", "Exhausted", B, false, HARM, { NULL } },
    { "cond.falling", "falling", "Falling", V, false, NEUT, { NULL } },
    { "cond.fatigued", "fatigued", "Fatigued", V, false, HARM, { NULL } },
    { "cond.fed", "fed", "Fed", B, false, GOOD, { "cond.emaciated", "cond.hungry" } },
    { "cond.focused", "focused", "Focused", V, false, GOOD, { "cond.confused", "cond.frightened" } },
    { "cond.fortified", "fortified", "Fortified", V, true, GOOD, { "cond.slowed", "cond.weakened" } },
    { "cond.frightened", "frightened", "Frightened", V, true, HARM, { "cond.mad" } },
    { "cond.grappled", "grappled", "Grappled", V, false, HARM, { NULL } },
    { "cond.hungry", "hungry", "Hungry", V, false, HARM, { "cond.fed" } },
    { "cond.mad", "mad", "Mad", B, true, HARM, { "cond.frightened" } },
    { "cond.off_balance", "off-balance", "Off Balance", V, false, HARM, { "cond.stable_footed" } },
    { "cond.prone", "prone", "Prone", B, false, NEUT, { "cond.stable_footed" } },
    { "cond.resilient", "resilient", "Resilient", V, false, GOOD, { NULL } },
    { "cond.sinking", "sinking", "Sinking", B, false, NEUT, { NULL } },
    { "cond.slowed", "slowed", "Slowed", V, false, HARM, { "cond.fortified" } },
    { "cond.stable_footed", "stable-footed", "Stable Footed", V, false, GOOD, { "cond.off_balance" } },
    { "cond.starving", "starving", "Starving", B, false, HARM, { NULL } },
    { "cond.stumbling", "stumbling", "Stumbling", V, false, HARM, { NULL } },
    { "cond.stunned", "stunned", "Stunned", V, false, HARM, { NULL } },
    { "cond.surprised", "surprised", "Surprised", B, false, HARM, { NULL } },
    { "cond.weakened", "weakened", "Weakened", V, false, HARM, { "cond.fortified" } },
};
#undef V
#undef B
#undef HARM
#undef GOOD
#undef NEUT
#define GAME_NDEFS ((int)(sizeof(GAME_DEFS) / sizeof(GAME_DEFS[0])))
_Static_assert(sizeof(GAME_DEFS) / sizeof(GAME_DEFS[0]) <= COND_DEFS_MAX, "the Add popup shows COND_DEFS_MAX");

static const ConditionDef *defs = GAME_DEFS;
static int ndefs = GAME_NDEFS;

void cond_use_defs(const ConditionDef *d, int n) {
    defs = d ? d : GAME_DEFS;
    ndefs = d ? n : GAME_NDEFS;
}

int cond_def_count(void) { return ndefs; }

const ConditionDef *cond_def(int def) { return def >= 0 && def < ndefs ? &defs[def] : NULL; }

int cond_find_id(const char *id) {
    for (int i = 0; i < ndefs; i++)
        if (!strcmp(defs[i].id, id)) return i;
    return -1;
}

int cond_find_key(const char *key) {
    for (int i = 0; i < ndefs; i++)
        if (!strcasecmp(defs[i].key, key)) return i;
    return -1;
}

static bool lists(int a, int b) {
    const ConditionDef *d = cond_def(a), *o = cond_def(b);
    if (!d || !o) return false;
    for (int i = 0; i < COND_OPPOSES_MAX && d->opposes[i]; i++)
        if (!strcmp(d->opposes[i], o->id)) return true;
    return false;
}

bool cond_opposes(int a, int b) { return a != b && (lists(a, b) || lists(b, a)); }

static bool key_ok(const char *k) {
    size_t n = strlen(k);
    if (n == 0 || n > COND_KEY_MAX) return false;
    for (size_t i = 0; i < n; i++)
        if (!((k[i] >= 'a' && k[i] <= 'z') || (k[i] >= '0' && k[i] <= '9') || k[i] == '-')) return false;
    return true;
}

bool cond_check_defs(char *err, size_t cap) {
    if (ndefs < 0 || ndefs > COND_DEFS_MAX) {
        snprintf(err, cap, "%d conditions (at most %d)", ndefs, COND_DEFS_MAX);
        return false;
    }
    for (int i = 0; i < ndefs; i++) {
        const ConditionDef *c = &defs[i];
        if (!c->id || !c->id[0] || strlen(c->id) > COND_ID_MAX) {
            snprintf(err, cap, "condition %d: the id is missing or longer than %d bytes", i, COND_ID_MAX);
            return false;
        }
        if (!c->key || !key_ok(c->key)) {
            snprintf(err, cap, "%s: the key must be 1 to %d of a-z, 0-9 and -", c->id, COND_KEY_MAX);
            return false;
        }
        if (!c->name || !c->name[0] || strlen(c->name) > COND_NAME_MAX) {
            snprintf(err, cap, "%s: the name is missing or longer than %d bytes", c->id, COND_NAME_MAX);
            return false;
        }
        for (int k = 0; k < i; k++) {
            if (!strcmp(defs[k].id, c->id)) {
                snprintf(err, cap, "%s: id twice", c->id);
                return false;
            }
            if (!strcasecmp(defs[k].key, c->key)) {
                snprintf(err, cap, "%s: key twice (%s)", c->id, c->key);
                return false;
            }
        }
        for (int o = 0; o < COND_OPPOSES_MAX && c->opposes[o]; o++) {
            if (!strcmp(c->opposes[o], c->id)) {
                snprintf(err, cap, "%s: opposes itself", c->id);
                return false;
            }
            if (cond_find_id(c->opposes[o]) < 0) {
                snprintf(err, cap, "%s: opposes unknown condition %s", c->id, c->opposes[o]);
                return false;
            }
        }
    }
    return true;
}

/* ---- a list ---- */

int cond_index(const ConditionList *l, int def, uint32_t target) {
    for (int i = 0; i < l->count; i++)
        if (l->items[i].def == def && l->items[i].target == target) return i;
    return -1;
}

void cond_remove_at(ConditionList *l, int i) {
    if (i < 0 || i >= l->count) return;
    memmove(&l->items[i], &l->items[i + 1], sizeof(Condition) * (size_t)(l->count - i - 1));
    l->count--;
}

/* Does the gained (def, target) cancel against c? */
static bool opposed(const Condition *c, int def, uint32_t target) {
    if (!cond_opposes(c->def, def)) return false;
    return !(c->target && target && c->target != target);
}

int cond_candidates(const ConditionList *l, int def, uint32_t target, ConditionKey out[CONDITIONS_MAX]) {
    int n = 0;
    for (int i = 0; i < l->count; i++)
        if (opposed(&l->items[i], def, target)) out[n++] = (ConditionKey){ l->items[i].def, l->items[i].target };
    return n;
}

static bool in_keys(const ConditionKey *k, int n, ConditionKey x) {
    for (int i = 0; i < n; i++)
        if (k[i].def == x.def && k[i].target == x.target) return true;
    return false;
}

int cond_cancel(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder,
                bool only_order) {
    const ConditionDef *d = cond_def(def);
    if (!d) return 0;
    bool boolean = d->kind == COND_BOOLEAN;
    int left = boolean ? 1 : value;
    ConditionKey seq[CONDITIONS_MAX];
    int n = 0;
    for (int i = 0; i < norder && n < CONDITIONS_MAX; i++) {
        int at = cond_index(l, order[i].def, order[i].target);
        if (at >= 0 && opposed(&l->items[at], def, target) && !in_keys(seq, n, order[i])) seq[n++] = order[i];
    }
    if (!only_order)
        for (int i = 0; i < l->count && n < CONDITIONS_MAX; i++) {
            ConditionKey k = { l->items[i].def, l->items[i].target };
            if (opposed(&l->items[i], def, target) && !in_keys(seq, n, k)) seq[n++] = k;
        }
    for (int s = 0; s < n && left > 0; s++) {
        int at = cond_index(l, seq[s].def, seq[s].target);
        if (at < 0) continue;
        Condition *c = &l->items[at];
        if (boolean) { /* the gained boolean cancels it completely and is spent */
            cond_remove_at(l, at);
            return 0;
        }
        const ConditionDef *cd = cond_def(c->def);
        if (cd && cd->kind == COND_BOOLEAN) return 0; /* the boolean stays, the gained one is spent */
        if (left < c->value) {
            c->value -= left;
            return 0;
        }
        left -= c->value;
        cond_remove_at(l, at);
    }
    return left;
}

bool cond_set(ConditionList *l, int def, int value, uint32_t target) {
    const ConditionDef *d = cond_def(def);
    if (!d) return false;
    int at = cond_index(l, def, target);
    if (value <= 0) {
        cond_remove_at(l, at);
        return true;
    }
    if (d->kind == COND_BOOLEAN) value = 1;
    if (value > COND_VALUE_MAX) value = COND_VALUE_MAX;
    if (at >= 0) {
        l->items[at].value = value;
        return true;
    }
    if (l->count >= CONDITIONS_MAX) return false;
    l->items[l->count++] = (Condition){ def, value, target };
    return true;
}

bool cond_gain(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder) {
    const ConditionDef *d = cond_def(def);
    if (!d) return false;
    int at = cond_index(l, def, target);
    if (d->kind == COND_BOOLEAN && at >= 0) return true; /* it is there already */
    int left = cond_cancel(l, def, value, target, order, norder, false);
    if (left <= 0) return true;
    at = cond_index(l, def, target);
    long long sum = (long long)left + (at >= 0 ? l->items[at].value : 0);
    return cond_set(l, def, sum > COND_VALUE_MAX ? COND_VALUE_MAX : (int)sum, target);
}

bool cond_add_loaded(ConditionList *l, const char *id, int value, uint32_t target) {
    int def = cond_find_id(id);
    if (def < 0 || value <= 0) return false;
    return cond_set(l, def, value, target);
}

/* ---- texts ---- */

static void appendf(char *out, size_t cap, const char *fmt, ...) {
    size_t n = strlen(out);
    if (n + 1 >= cap) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(out + n, cap - n, fmt, ap);
    va_end(ap);
}

void cond_text(const Condition *c, char *out, size_t cap) {
    if (cap == 0) return;
    const ConditionDef *d = cond_def(c->def);
    snprintf(out, cap, "%s", d ? d->name : "?");
    if (d && d->kind == COND_VALUE) appendf(out, cap, " %d", c->value);
    if (c->target) {
        const Entity *t = entity_by_id(c->target);
        char name[CHAR_NAME_MAX + 16] = "?";
        if (t) entity_display_name(t, name, sizeof(name));
        appendf(out, cap, " → %s", name);
    }
}

void cond_short_text(const Condition *c, char *out, size_t cap) {
    if (cap == 0) return;
    const ConditionDef *d = cond_def(c->def);
    const char *name = d ? d->name : "?";
    size_t n = strlen(name);
    if (n > COND_CHIP_NAME) { /* cut at a character boundary and mark it */
        n = COND_CHIP_NAME;
        while (n > 0 && ((unsigned char)name[n] & 0xC0) == 0x80) n--;
        snprintf(out, cap, "%.*s…", (int)n, name);
    } else {
        snprintf(out, cap, "%s", name);
    }
    if (d && d->kind == COND_VALUE) appendf(out, cap, " %d", c->value);
    if (c->target) appendf(out, cap, " →");
}

void cond_list_text(const Entity *e, char *out, size_t cap) {
    if (cap == 0) return;
    char name[CHAR_NAME_MAX + 16];
    entity_display_name(e, name, sizeof(name));
    snprintf(out, cap, "%s: ", name);
    if (e->conds.count == 0) appendf(out, cap, "no conditions");
    for (int i = 0; i < e->conds.count; i++) {
        char t[CHAR_NAME_MAX + COND_NAME_MAX + 32];
        cond_text(&e->conds.items[i], t, sizeof(t));
        appendf(out, cap, "%s%s", i ? ", " : "", t);
    }
}

/* ---- the table's characters ---- */

void conditions_clear_of(uint32_t id) {
    for (int i = 0; i < gh->entities.count; i++) {
        ConditionList *l = &gh->entities.items[i]->conds;
        for (int k = l->count - 1; k >= 0; k--)
            if (l->items[k].target == id) cond_remove_at(l, k);
    }
}

void cond_remap_targets(const uint32_t *old, const uint32_t *now, uint32_t n) {
    for (int i = 0; i < gh->entities.count; i++) {
        ConditionList *l = &gh->entities.items[i]->conds;
        for (int k = l->count - 1; k >= 0; k--) {
            uint32_t t = l->items[k].target;
            if (!t) continue;
            uint32_t found = 0;
            for (uint32_t j = 0; j < n && !found; j++)
                if (old[j] == t) found = now[j];
            if (found) l->items[k].target = found;
            else cond_remove_at(l, k); /* points at nothing on this table */
        }
    }
}

/* ---- OP_CONDITION ---- */

OpResult cond_op_check(const Op *op) {
    Entity *e = entity_by_id(op->id);
    if (!e || e->type != ENTITY_CHARACTER) return OPR_NO_ENTITY;
    const ConditionDef *d = cond_def(op->action);
    if (!d || (op->healthMode != COND_GAIN && op->healthMode != COND_SET)) return OPR_INVALID;
    bool gain = op->healthMode == COND_GAIN;
    int max = d->kind == COND_BOOLEAN ? 1 : COND_VALUE_MAX;
    if (op->value < (gain ? 1 : 0) || op->value > max) return OPR_INVALID;
    if (d->pointed) {
        if (op->target == 0 || op->target == e->id) return OPR_INVALID;
        Entity *t = entity_by_id(op->target);
        if (!t || t->type != ENTITY_CHARACTER) return OPR_NO_ENTITY;
    } else if (op->target != 0) {
        return OPR_INVALID;
    }
    /* the cancel order: (condition, character) pairs, only when gaining */
    if (op->values.count % 2 || op->values.count > 2 * CONDITIONS_MAX || (!gain && op->values.count))
        return OPR_INVALID;
    for (int i = 0; i < op->values.count; i++) {
        double v = op->values.items[i], hi = i % 2 == 0 ? (double)(ndefs - 1) : (double)UINT32_MAX;
        if (!isfinite(v) || v != floor(v) || v < 0 || v > hi) return OPR_INVALID;
    }
    if (op->value > 0 && e->conds.count >= CONDITIONS_MAX && cond_index(&e->conds, op->action, op->target) < 0)
        return OPR_TOO_MANY_CONDITIONS;
    return OPR_OK;
}

void cond_op_apply(const Op *op) {
    Entity *e = entity_by_id(op->id);
    if (!e || e->type != ENTITY_CHARACTER) return;
    if (op->healthMode == COND_GAIN) {
        ConditionKey order[CONDITIONS_MAX];
        int n = 0;
        for (int i = 0; i + 1 < op->values.count && n < CONDITIONS_MAX; i += 2)
            order[n++] = (ConditionKey){ (int)op->values.items[i], (uint32_t)op->values.items[i + 1] };
        cond_gain(&e->conds, op->action, op->value, op->target, order, n);
    } else {
        cond_set(&e->conds, op->action, op->value, op->target);
    }
    if (op->remote) return;
    char t[600];
    cond_list_text(e, t, sizeof(t));
    console_log("%s", t);
}
