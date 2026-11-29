/* The character sheet's draft (see sheet.h). */
#include "sheet.h"

#include "attrs.h"
#include "savefmt.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const struct {
    const char *what;
    long lo, hi;
    int bit; /* STAT_* */
} NUMS[SHEET_NUMS] = {
    [SHEET_MAXHP] = { "Max HP", 0, SAVEFMT_MAX_HP, STAT_MAXHEALTH },
    [SHEET_MAXST] = { "Max stamina", 0, SAVEFMT_MAX_HP, STAT_MAXSTAMINA },
    [SHEET_SPEED] = { "Speed", 0, MAX_SPEED, STAT_SPEED },
    [SHEET_INIT] = { "Initiative", -SAVEFMT_MAX_HP, SAVEFMT_MAX_HP, STAT_INITIATIVE },
    [SHEET_ET] = { "ET", 0, EVASION_MAX, STAT_EVASION },
};

static void set_num_value(SheetDraft *d, SheetNum n, int v) { snprintf(d->num[n], sizeof(d->num[n]), "%d", v); }

void sheet_draft_open(SheetDraft *d, const Entity *e) {
    memset(d, 0, sizeof(*d));
    d->id = e ? e->id : 0;
    sheet_draft_refresh(d, e);
}

void sheet_draft_refresh(SheetDraft *d, const Entity *e) {
    if (!e) return;
    if (!(d->dirty & SHEET_DIRTY_NAME)) snprintf(d->name, sizeof(d->name), "%s", e->name);
    if (!(d->dirty & SHEET_DIRTY_OWNER)) snprintf(d->owner, sizeof(d->owner), "%s", e->owner);
    if (!(d->dirty & SHEET_DIRTY_PARTY)) snprintf(d->party, sizeof(d->party), "%s", e->party);
    if (!(d->dirty & SHEET_DIRTY_SIZE)) d->size = e->size;
    bool any_attr = false;
    for (int a = 0; a < ATTR_COUNT; a++) {
        if (!(d->dirty & SHEET_DIRTY_ATTR(a))) d->attr[a] = e->attr[a];
        else any_attr = true;
    }
    int cur[SHEET_NUMS] = { e->maxHealth, e->maxStamina, e->speed, e->initiative, e->evasion };
    if (any_attr) { /* what OP_SET_STATS will set from the changed attributes */
        AttrStats s = attr_derive(d->attr);
        if (d->dirty & SHEET_DIRTY_ATTR(ATTR_STR)) cur[SHEET_MAXHP] = s.maxHealth;
        if (d->dirty & SHEET_DIRTY_ATTR(ATTR_AGI)) {
            cur[SHEET_MAXST] = s.maxStamina;
            cur[SHEET_SPEED] = s.speed;
        }
        if (d->dirty & SHEET_DIRTY_ATTR(ATTR_COG)) cur[SHEET_INIT] = s.initiative;
    }
    for (int n = 0; n < SHEET_NUMS; n++)
        if (!(d->dirty & SHEET_DIRTY_NUM(n))) set_num_value(d, (SheetNum)n, cur[n]);
}

void sheet_draft_set_name(SheetDraft *d, const char *name) {
    snprintf(d->name, sizeof(d->name), "%s", name ? name : "");
    d->dirty |= SHEET_DIRTY_NAME;
}

void sheet_draft_set_owner(SheetDraft *d, const char *owner) {
    snprintf(d->owner, sizeof(d->owner), "%s", owner ? owner : "");
    d->dirty |= SHEET_DIRTY_OWNER;
}

void sheet_draft_set_party(SheetDraft *d, const char *party) {
    snprintf(d->party, sizeof(d->party), "%s", party ? party : "");
    d->dirty |= SHEET_DIRTY_PARTY;
}

void sheet_draft_set_size(SheetDraft *d, int size) {
    if (size < SIZE_MIN || size > SIZE_MAX_CLASS) return;
    d->size = size;
    d->dirty |= SHEET_DIRTY_SIZE;
}

void sheet_draft_step_attr(SheetDraft *d, int attr, int delta) {
    if (attr < 0 || attr >= ATTR_COUNT) return;
    int v = d->attr[attr] + delta;
    d->attr[attr] = v < ATTR_MIN ? ATTR_MIN : v > ATTR_MAX ? ATTR_MAX : v;
    d->dirty |= SHEET_DIRTY_ATTR(attr);
}

void sheet_draft_set_num(SheetDraft *d, SheetNum n, const char *text) {
    if (n < 0 || n >= SHEET_NUMS) return;
    snprintf(d->num[n], sizeof(d->num[n]), "%s", text ? text : "");
    d->dirty |= SHEET_DIRTY_NUM(n);
}

/* A whole number in lo..hi, blanks around it allowed. */
static bool parse(const char *s, long lo, long hi, int *out) {
    while (isspace((unsigned char)*s)) s++;
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s) return false;
    while (isspace((unsigned char)*end)) end++;
    if (*end || v < lo || v > hi) return false;
    *out = (int)v;
    return true;
}

int sheet_draft_ops(const SheetDraft *d, Op out[SHEET_OPS_MAX], char *err, size_t cap) {
    int v[SHEET_NUMS] = { 0 };
    for (int n = 0; n < SHEET_NUMS; n++) {
        if (!(d->dirty & SHEET_DIRTY_NUM(n))) continue;
        if (!parse(d->num[n], NUMS[n].lo, NUMS[n].hi, &v[n])) {
            snprintf(err, cap, "%s is a whole number from %ld to %ld", NUMS[n].what, NUMS[n].lo, NUMS[n].hi);
            return -1;
        }
    }
    if ((d->dirty & SHEET_DIRTY_OWNER) && d->owner[0] && !savefmt_owner_valid(d->owner)) {
        snprintf(err, cap, "Player names are 1 to %d bytes long, without spaces", PLAYER_NAME_MAX - 1);
        return -1;
    }
    if ((d->dirty & SHEET_DIRTY_PARTY) && d->party[0] && !savefmt_char_name_valid(d->party)) {
        snprintf(err, cap, "Names are 1 to %d bytes long", CHAR_NAME_MAX - 1);
        return -1;
    }
    if ((d->dirty & SHEET_DIRTY_NAME) && !savefmt_char_name_valid(d->name)) {
        snprintf(err, cap, "Names are 1 to %d bytes long", CHAR_NAME_MAX - 1);
        return -1;
    }
    int nops = 0;
    Op *stats = &out[nops];
    *stats = (Op){ .type = OP_SET_STATS };
    if (d->dirty & SHEET_DIRTY_SIZE) {
        stats->statMask |= STAT_SIZE;
        stats->size = d->size;
    }
    for (int a = 0; a < ATTR_COUNT; a++)
        if (d->dirty & SHEET_DIRTY_ATTR(a)) {
            stats->statMask |= STAT_ATTR(a);
            stats->attr[a] = d->attr[a];
        }
    for (int n = 0; n < SHEET_NUMS; n++) {
        if (!(d->dirty & SHEET_DIRTY_NUM(n))) continue;
        stats->statMask |= NUMS[n].bit;
        switch ((SheetNum)n) {
        case SHEET_MAXHP: stats->maxHealth = v[n]; break;
        case SHEET_MAXST: stats->maxStamina = v[n]; break;
        case SHEET_SPEED: stats->speed = v[n]; break;
        case SHEET_INIT: stats->initiative = v[n]; break;
        case SHEET_ET: stats->evasion = v[n]; break;
        case SHEET_NUMS: break;
        }
    }
    if (stats->statMask) {
        da_push(&stats->ids, d->id);
        nops++;
    }
    if (d->dirty & SHEET_DIRTY_NAME) {
        Op *name = &out[nops++];
        *name = (Op){ .type = OP_SET_NAME };
        snprintf(name->charName, sizeof(name->charName), "%s", d->name);
        da_push(&name->ids, d->id);
    }
    if (d->dirty & SHEET_DIRTY_OWNER) {
        Op *owner = &out[nops++];
        *owner = (Op){ .type = OP_SET_OWNER };
        snprintf(owner->name, sizeof(owner->name), "%s", d->owner);
        da_push(&owner->ids, d->id);
    }
    if (d->dirty & SHEET_DIRTY_PARTY) {
        Op *party = &out[nops++];
        *party = (Op){ .type = OP_SET_PARTY };
        snprintf(party->party, sizeof(party->party), "%s", d->party);
        da_push(&party->ids, d->id);
    }
    return nops;
}
