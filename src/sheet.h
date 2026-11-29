/* The character sheet's draft (sheet_ui.h shows it): what the user changed, and the character's current values for
 * everything else. The stats a changed attribute gives follow it unless they were changed too, as OP_SET_STATS
 * applies them (attrs.h). sheet_draft_ops turns it into the ops :c sends. No drawing, no panels. */
#ifndef TOH_SHEET_H
#define TOH_SHEET_H

#include "ops.h"

typedef enum { SHEET_MAXHP, SHEET_MAXST, SHEET_SPEED, SHEET_INIT, SHEET_ET, SHEET_NUMS } SheetNum;

enum { SHEET_DIRTY_NAME = 1, SHEET_DIRTY_SIZE = 2, SHEET_DIRTY_OWNER = 1u << 11,
       SHEET_DIRTY_PARTY = 1u << 12 }; /* 2..10: attributes, numbers */
#define SHEET_DIRTY_ATTR(a) (4u << (a))        /* bits 2..5 */
#define SHEET_DIRTY_NUM(n) (64u << (n))        /* bits 6..10 */

typedef struct {
    uint32_t id;    /* the character */
    unsigned dirty; /* SHEET_DIRTY_* */
    char name[CHAR_NAME_MAX];
    char owner[PLAYER_NAME_MAX]; /* "" = nobody */
    char party[CHAR_NAME_MAX];   /* "" = none */
    int size, attr[ATTR_COUNT];
    char num[SHEET_NUMS][16]; /* the number fields as typed */
} SheetDraft;

void sheet_draft_open(SheetDraft *d, const Entity *e); /* a fresh draft: nothing changed */
void sheet_draft_refresh(SheetDraft *d, const Entity *e); /* the values not changed follow e */
void sheet_draft_set_name(SheetDraft *d, const char *name);
void sheet_draft_set_owner(SheetDraft *d, const char *owner); /* "" = nobody; checked by sheet_draft_ops */
void sheet_draft_set_party(SheetDraft *d, const char *party); /* "" = none; checked by sheet_draft_ops */
void sheet_draft_set_size(SheetDraft *d, int size);
void sheet_draft_step_attr(SheetDraft *d, int attr, int delta); /* within ATTR_MIN..ATTR_MAX */
void sheet_draft_set_num(SheetDraft *d, SheetNum n, const char *text);
/* The ops for the changes, in out: OP_SET_STATS with only the changed bits (if any changed), then OP_SET_NAME (if
 * the name changed), then OP_SET_OWNER (if the owner changed), then
 * OP_SET_PARTY (if the party changed). Returns how many (0: nothing changed), or -1 with the
 * reason in err (up to about 60 bytes: give it HUD_LABEL_MAX) when a value is bad; then none is filled in. The
 * caller submits them in order and frees each with op_free. */
#define SHEET_OPS_MAX 4
int sheet_draft_ops(const SheetDraft *d, Op out[SHEET_OPS_MAX], char *err, size_t cap);

#endif
