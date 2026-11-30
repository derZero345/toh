/* Conditions (Tales of Honor, Notion: Conditions): the condition table, a character's list (ConditionList in
 * app.h) and the rulebook's rules for gaining them. OP_CONDITION (ops.h) changes a character's list: COND_GAIN
 * stacks and cancels, COND_SET sets a value (0 removes) and cancels nothing. The save format (version 13) stores the
 * lists by condition id. The game's table is empty; tests use their own (cond_use_defs). */
#ifndef TOH_CONDITIONS_H
#define TOH_CONDITIONS_H

#include "app.h"
#include "ops.h"

#define COND_OPPOSES_MAX 4  /* conditions one condition lists as opposing */
#define COND_DEFS_MAX 33    /* conditions in the table: the Add popup shows 11 rows of 3 (NetOp.action is a u8) */
#define COND_ID_MAX 32      /* id bytes, without the NUL (= SAVEFMT_COND_ID_MAX) */
#define COND_KEY_MAX 24     /* key bytes, without the NUL */
#define COND_NAME_MAX 24    /* name bytes, without the NUL */
#define COND_CHIP_NAME 12   /* the HUD chips show at most this many bytes of the name */

typedef enum { COND_VALUE, COND_BOOLEAN } CondKind; /* a value (Slowed 2), or just there (Prone) */
typedef enum { COND_HARMFUL, COND_BENEFICIAL, COND_NEUTRAL } CondEffect;

typedef struct {
    const char *id;   /* saved: never changed or reused, e.g. "cond.slowed" */
    const char *key;  /* typed (:cd): a-z, 0-9 and -, e.g. "slowed" */
    const char *name; /* shown: "Slowed" */
    CondKind kind;
    bool pointed;     /* points at another character (the rulebook's →) */
    CondEffect effect;
    const char *opposes[COND_OPPOSES_MAX]; /* ids of conditions it cancels against; NULL ends the list. One side
                                            * listing it is enough. */
} ConditionDef;

typedef struct { int def; uint32_t target; } ConditionKey; /* a condition in a list: one per (def, target) */

enum { COND_GAIN = 0, COND_SET = 1 }; /* OP_CONDITION's Op.healthMode */

/* ---- the table ---- */
int cond_def_count(void);
const ConditionDef *cond_def(int def); /* NULL if out of range */
int cond_find_id(const char *id);      /* -1 if none */
int cond_find_key(const char *key);    /* ignores ASCII case; -1 if none */
bool cond_opposes(int a, int b);       /* either lists the other; never a condition and itself */
/* Tests: another table (NULL: the game's). The table must outlive its use. */
void cond_use_defs(const ConditionDef *defs, int n);
/* false with the reason in err if the table in use breaks a rule (ids, keys, names, opposes, COND_DEFS_MAX). */
bool cond_check_defs(char *err, size_t cap);

/* ---- a list ---- */
int cond_index(const ConditionList *l, int def, uint32_t target); /* -1 if it doesn't have it */
void cond_remove_at(ConditionList *l, int i);
/* The conditions in l that the condition (def, target) cancels against, oldest first; returns how many. Pointed ones
 * at different characters don't cancel. */
int cond_candidates(const ConditionList *l, int def, uint32_t target, ConditionKey out[CONDITIONS_MAX]);
/* Cancels gaining (def, value, target) against l's opposing conditions: first the ones named in order (in that
 * order), then, unless only_order, the others oldest first. Returns the value left to gain; 0 = used up. */
int cond_cancel(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder,
                bool only_order);
/* Gains it: cancels (cond_cancel), then stacks what is left (a value adds up to COND_VALUE_MAX, a boolean stays once)
 * or adds it at the end. false if there is no room for a new one (l unchanged by the stacking step). */
bool cond_gain(ConditionList *l, int def, int value, uint32_t target, const ConditionKey *order, int norder);
/* Sets the value (a boolean: 1), 0 removes it; cancels nothing. false if there is no room for a new one. */
bool cond_set(ConditionList *l, int def, int value, uint32_t target);
/* Loading: the condition with that id (cond_set). false if the id is unknown or there is no room. */
bool cond_add_loaded(ConditionList *l, const char *id, int value, uint32_t target);

/* ---- texts ---- */
void cond_text(const Condition *c, char *out, size_t cap);       /* "Slowed 2", "Prone", "Mad → Bob" */
void cond_short_text(const Condition *c, char *out, size_t cap); /* the chips: "Stable Foote… 2", "Mad →" */
void cond_list_text(const Entity *e, char *out, size_t cap);     /* "Mao: Slowed 2, Mad → Bob", "Mao: no conditions" */

/* ---- the table's characters ---- */
void conditions_clear_of(uint32_t id); /* removes every condition pointing at character id (entity_delete) */
/* The entities' ids changed from old[i] to now[i] (entities_set_ids): the targets follow. */
void cond_remap_targets(const uint32_t *old, const uint32_t *now, uint32_t n);

/* ---- OP_CONDITION (ops.c calls them) ---- */
OpResult cond_op_check(const Op *op); /* the structure; ops.c checks who */
void cond_op_apply(const Op *op);

#endif
