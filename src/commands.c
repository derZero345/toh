/* Shared commands (see commands.h). The texts are the console's. */
#include "commands.h"

#include "app.h"
#include "cond_request.h"
#include "conditions.h"
#include "dialog.h"
#include "hud.h"
#include "levels.h"
#include "ops.h"
#include "session.h"
#include "settings.h"
#include "util.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

void cmd_theme_set(const char *name) {
    /* remembered for the next start; a theme shown by :load is not */
    if (gfx_change_theme(name) && !settings_set("theme", gh->themes[gh->currentTheme].name))
        console_log("Could not save the theme to %s", settings_path());
}

void cmd_theme_list(void) {
    console_log("The following themes are available:");
    for (int i = 0; i < gh->nthemes; i++) {
        const Theme *t = &gh->themes[i];
        console_log("%s: Primary ff%02x%02x%02x, Secondary ff%02x%02x%02x", t->name, t->primary.r, t->primary.g,
                    t->primary.b, t->secondary.r, t->secondary.g, t->secondary.b);
    }
}

void cmd_clear(void) {
    console_clear_history();
    console_clear_logs();
}

void cmd_debug_toggle(void) { gh->debugMode = !gh->debugMode; }

void cmd_hud(int on) {
    HudSurface *prev = hud_select(NULL); /* the bottom HUD, also when a panel's surface is selected */
    hud_set_visible(on < 0 ? !hud_visible() : on != 0);
    hud_select(prev);
}

void cmd_test_mode(int on) {
    bool want = on < 0 ? !gh->testMode : on != 0;
    if (session_is_client()) {
        console_log("%s", ops_result_text(OPR_GM_ONLY));
    } else if (want == gh->testMode) {
        console_log("Test mode is already %s", want ? "on" : "off");
    } else {
        Op tm = { .type = OP_SET_TEST_MODE, .value = want };
        ops_submit(&tm);
    }
}

void cmd_game_master_toggle(void) {
    if (session_is_client()) console_log("%s", ops_result_text(OPR_GM_ONLY));
    else io_toggle_game_master();
}

void cmd_level_view(int on) { gh->levelView = on < 0 ? !gh->levelView : on != 0; }

void cmd_level_tint(int on) { gh->levelTint = on < 0 ? !gh->levelTint : on != 0; }

bool cmd_level_set(int level) {
    if (session_is_client()) {
        console_log("%s", ops_result_text(OPR_GM_ONLY));
        return false;
    }
    if (level < LEVEL_MIN || level > LEVEL_MAX) {
        console_log("Levels go from %d to %d", LEVEL_MIN, LEVEL_MAX);
        return false;
    }
    if (gh->selectedTiles.count == 0) {
        console_log("Select tiles first");
        return false;
    }
    Op op = { .type = OP_SET_LEVELS };
    for (int i = 0; i < gh->selectedTiles.count && op.tiles.count < LEVELS_OP_MAX; i++) {
        da_push(&op.tiles, gh->selectedTiles.items[i]);
        da_push(&op.values, (double)level);
    }
    int n = op.tiles.count;
    bool ok = ops_submit(&op) == OPR_OK;
    op_free(&op);
    if (ok && n == 1) console_log("1 tile is now on level %d", level);
    else if (ok) console_log("%d tiles are now on level %d", n, level);
    return ok;
}

void cmd_level_report(void) {
    const HexList *s = &gh->selectedTiles;
    if (s->count == 0) {
        console_log("Select tiles first");
        return;
    }
    if (s->count == 1) {
        console_log("Level of [%d|%d]: %d", s->items[0].row, s->items[0].col, level_at(s->items[0]));
        return;
    }
    int lo = level_at(s->items[0]), hi = lo;
    for (int i = 1; i < s->count; i++) {
        int l = level_at(s->items[i]);
        if (l < lo) lo = l;
        if (l > hi) hi = l;
    }
    if (lo == hi) console_log("The %d selected tiles are on level %d", s->count, lo);
    else console_log("The %d selected tiles are on levels %d to %d", s->count, lo, hi);
}

int cmd_give_selected(const char *player) {
    Op own = { .type = OP_SET_OWNER };
    snprintf(own.name, sizeof(own.name), "%s", player ? player : "");
    for (int i = 0; i < gh->selectedEntities.count; i++) {
        const Entity *e = entity_by_id(gh->selectedEntities.items[i]);
        bool dup = false;
        for (int j = 0; j < own.ids.count && !dup; j++) dup = own.ids.items[j] == gh->selectedEntities.items[i];
        if (e && e->type == ENTITY_CHARACTER && !dup) da_push(&own.ids, e->id);
    }
    int n = own.ids.count;
    if (n == 0) console_log("Select characters first");
    else if (ops_submit(&own) != OPR_OK) n = 0; /* ops_submit logged why */
    else if (own.name[0]) console_log("%d character(s) now belong to %s", n, own.name);
    else console_log("%d character(s) no longer have an owner", n);
    op_free(&own);
    return n;
}

/* ---- deleting ---- */

static bool counts_as(const Entity *e, bool characters) { return (e->type == ENTITY_CHARACTER) == characters; }

int cmd_count(bool characters) {
    int n = 0;
    for (int i = 0; i < gh->entities.count; i++) n += counts_as(gh->entities.items[i], characters);
    return n;
}

void cmd_delete_ids(const uint32_t *ids, int n) {
    if (n <= 0) return;
    Op op = { .type = OP_DELETE };
    for (int i = 0; i < n; i++) da_push(&op.ids, ids[i]);
    ops_submit(&op); /* players: refused with the reason in the log */
    op_free(&op);
}

void cmd_delete_all(bool characters) {
    Op op = { .type = OP_DELETE };
    for (int i = 0; i < gh->entities.count; i++)
        if (counts_as(gh->entities.items[i], characters)) da_push(&op.ids, gh->entities.items[i]->id);
    if (op.ids.count > 0) ops_submit(&op);
    op_free(&op);
}

static void delete_all_answer(bool ok, void *ctx) {
    if (ok) cmd_delete_all(ctx != NULL);
}

void cmd_confirm_delete_all(bool characters) {
    int n = cmd_count(characters);
    if (n == 0) return;
    char text[96];
    if (n == 1) snprintf(text, sizeof(text), "Delete the only %s?", characters ? "character" : "wall");
    else snprintf(text, sizeof(text), "Delete all %d %s?", n, characters ? "characters" : "walls");
    dialog_confirm(characters ? "Delete all characters" : "Delete all walls", text, "Delete", "Cancel",
                   delete_all_answer, characters ? (void *)1 : NULL);
}

static void delete_one_answer(bool ok, void *ctx) {
    if (!ok) return;
    uint32_t id = (uint32_t)(uintptr_t)ctx;
    if (entity_by_id(id)) cmd_delete_ids(&id, 1);
}

void cmd_confirm_delete_character(uint32_t id) {
    Entity *e = entity_by_id(id);
    if (!e) return;
    char name[CHAR_NAME_MAX + 16], text[CHAR_NAME_MAX + 32];
    entity_display_name(e, name, sizeof(name));
    snprintf(text, sizeof(text), "Delete %s?", name);
    dialog_confirm("Delete a character", text, "Delete", "Cancel", delete_one_answer, (void *)(uintptr_t)id);
}

void cmd_confirm_delete_wall(Hex h) {
    for (int i = 0; i < gh->entities.count; i++) {
        Entity *e = gh->entities.items[i];
        if (e->type == ENTITY_CHARACTER || !entity_occupies(e, h)) continue;
        char text[64];
        snprintf(text, sizeof(text), "Delete the wall on [%d|%d]?", h.row, h.col);
        dialog_confirm("Delete a wall", text, "Delete", "Cancel", delete_one_answer, (void *)(uintptr_t)e->id);
        return;
    }
}

/* ---- the table ---- */

void cmd_background_remove(void) {
    Op op = { .type = OP_SET_BACKGROUND }; /* image NULL: none */
    ops_submit(&op);
}

void cmd_grid_toggle(void) {
    Op op = { .type = OP_GRID_ORIENTATION };
    ops_submit(&op);
}

/* ---- waypoints ---- */

Waypoint *cmd_find_waypoint(const char *name) {
    for (int i = 0; name && i < gh->waypoints.count; i++)
        if (strcasecmp(gh->waypoints.items[i].name, name) == 0) return &gh->waypoints.items[i];
    return NULL;
}

const char *cmd_waypoint_name_problem(const char *name) {
    static char why[64];
    if (!name || !name[0]) return "Missing waypoint name";
    if (!strcasecmp(name, "waypoint") || !strcasecmp(name, "wp")) {
        snprintf(why, sizeof(why), "\"%s\" can't be used as a waypoint name", name);
        return why;
    }
    if (strlen(name) >= WAYPOINT_NAME_MAX) {
        snprintf(why, sizeof(why), "Waypoint names can be at most %d characters long", WAYPOINT_NAME_MAX - 1);
        return why;
    }
    return NULL;
}

bool cmd_waypoint_set(const char *name, Hex tile) {
    const char *why = cmd_waypoint_name_problem(name);
    if (why) {
        console_log("%s", why);
        return false;
    }
    Waypoint *w = cmd_find_waypoint(name);
    bool existed = w != NULL;
    char shown[WAYPOINT_NAME_MAX];
    snprintf(shown, sizeof(shown), "%s", existed ? w->name : name);
    Op op = { .type = OP_WAYPOINT_SET, .tile = tile };
    snprintf(op.name, sizeof(op.name), "%s", name);
    if (ops_submit(&op) != OPR_OK) return false;
    if (existed) console_log("Moved waypoint %s to [%d|%d]", shown, tile.row, tile.col);
    else console_log("Created waypoint %s at [%d|%d]", shown, tile.row, tile.col);
    return true;
}

bool cmd_waypoint_delete(const char *name) {
    Waypoint *w = cmd_find_waypoint(name);
    if (!w) {
        console_log("No waypoint named \"%s\"", name ? name : "");
        return false;
    }
    Op op = { .type = OP_WAYPOINT_DELETE };
    snprintf(op.name, sizeof(op.name), "%s", w->name);
    if (ops_submit(&op) != OPR_OK) return false;
    console_log("Deleted waypoint %s", op.name);
    return true;
}

/* ---- initiative ---- */

static bool op_has_id(const Op *op, uint32_t id) {
    for (int i = 0; i < op->ids.count; i++)
        if (op->ids.items[i] == id) return true;
    return false;
}

static void collect_selected_entities(EntityList *out) {
    for (int i = 0; i < gh->selectedEntities.count; i++) {
        Entity *e = entity_by_id(gh->selectedEntities.items[i]);
        if (!e) continue;
        bool dup = false;
        for (int k = 0; k < out->count; k++) if (out->items[k] == e) dup = true;
        if (!dup) da_push(out, e);
    }
}

/* Adds the entities that are not in the initiative yet, each with a fresh roll. */
static void roll_initiative(Entity **entities, int n) {
    Op op = { .type = OP_INIT_ADD };
    for (int i = 0; i < n; i++) {
        if (game_is_in_initiative(entities[i]) || op_has_id(&op, entities[i]->id)) continue;
        da_push(&op.ids, entities[i]->id);
        da_push(&op.values, rand_unit());
    }
    if (op.ids.count > 0) ops_submit(&op);
    op_free(&op);
}

void cmd_init_add_all(void) {
    EntityList chars = { 0 };
    for (int i = 0; i < gh->entities.count; i++)
        if (gh->entities.items[i]->type == ENTITY_CHARACTER) da_push(&chars, gh->entities.items[i]);
    roll_initiative(chars.items, chars.count);
    da_free(&chars);
}

void cmd_init_add_selected(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    roll_initiative(sel.items, sel.count);
    da_free(&sel);
}

int cmd_init_selected_in(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    int n = 0;
    for (int i = 0; i < sel.count; i++) n += game_is_in_initiative(sel.items[i]);
    da_free(&sel);
    return n;
}

void cmd_init_remove_selected(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    Op op = { .type = OP_INIT_REMOVE };
    for (int i = 0; i < sel.count; i++)
        if (game_is_in_initiative(sel.items[i])) da_push(&op.ids, sel.items[i]->id);
    if (op.ids.count > 0) ops_submit(&op);
    op_free(&op);
    da_free(&sel);
}

void cmd_init_next(void) {
    Op op = { .type = OP_INIT_NEXT, .id = gh->currentTurn ? gh->currentTurn->id : 0 };
    ops_submit(&op);
    op_free(&op); /* the host's resolution results (phases.h) */
}

void cmd_init_show(void) {
    Op op = { .type = OP_INIT_SHOW };
    ops_submit(&op);
}

void cmd_init_clear(void) {
    Op op = { .type = OP_INIT_CLEAR };
    ops_submit(&op);
}

/* ---- dice ---- */

bool cmd_roll(const char *spec) {
    int num, sides, mod;
    if (!spec || !dice_parse(spec, &num, &sides, &mod)) {
        console_log("%s", CMD_ROLL_SYNTAX);
        return false;
    }
    if (session_roll(spec)) return true; /* in a session the host rolls */
    int *rolls = calloc((size_t)(num > 0 ? num : 1), sizeof(int));
    if (!rolls) abort();
    int total = dice_roll(num, sides, mod, rolls);
    console_show_dice(rolls, num, total);
    char line[256];
    dice_format(line, sizeof(line), "You", spec, rolls, num, mod, total);
    console_log("%s", line);
    dice_history_add(line);
    free(rolls);
    return true;
}

/* ---- conditions ---- */

/* The one selected character, or NULL after logging why. */
static Entity *one_selected_character(void) {
    EntityList sel = { 0 };
    collect_selected_entities(&sel);
    Entity *found = NULL;
    int n = 0;
    for (int i = 0; i < sel.count; i++)
        if (sel.items[i]->type == ENTITY_CHARACTER) {
            found = sel.items[i];
            n++;
        }
    da_free(&sel);
    if (n == 0) console_log("Select one character first");
    else if (n > 1) console_log("Select only one character");
    return n == 1 ? found : NULL;
}

void cmd_condition_report(void) {
    Entity *e = one_selected_character();
    if (!e) return;
    char t[600];
    cond_list_text(e, t, sizeof(t));
    console_log("%s", t);
}

void cmd_condition_list(void) {
    if (cond_def_count() == 0) {
        console_log("There are no conditions");
        return;
    }
    for (int i = 0; i < cond_def_count(); i++) {
        const ConditionDef *d = cond_def(i);
        console_log("%s: %s (%s%s)", d->key, d->name, d->kind == COND_VALUE ? "a value" : "just there",
                    d->pointed ? ", points at a character" : "");
    }
}

/* The character with that name (ASCII case ignored); NULL after logging why. */
static Entity *character_named(const char *name) {
    Entity *found = NULL;
    int n = 0;
    for (int i = 0; i < gh->entities.count; i++) {
        Entity *e = gh->entities.items[i];
        if (e->type != ENTITY_CHARACTER) continue;
        char shown[CHAR_NAME_MAX + 16];
        entity_display_name(e, shown, sizeof(shown));
        if (strcasecmp(shown, name) == 0) {
            found = e;
            n++;
        }
    }
    if (n == 0) console_log("No character named \"%s\"", name);
    else if (n > 1) console_log("More than one character is named \"%s\"", name);
    return n == 1 ? found : NULL;
}

bool cmd_condition(int mode, const char *key, int value, const char *target) {
    if (cond_def_count() == 0) {
        console_log("There are no conditions");
        return false;
    }
    Entity *e = one_selected_character();
    if (!e) return false;
    int def = cond_find_key(key);
    if (def < 0) {
        console_log("No condition \"%s\" (:cd list shows them)", key);
        return false;
    }
    const ConditionDef *d = cond_def(def);
    uint32_t to = 0;
    if (d->pointed) {
        if (!target) {
            console_log("%s points at a character: add to <character>", d->name);
            return false;
        }
        Entity *t = character_named(target);
        if (!t) return false;
        to = t->id;
    } else if (target) {
        console_log("%s doesn't point at a character", d->name);
        return false;
    }
    bool gain = mode == COND_GAIN;
    if (d->kind == COND_BOOLEAN && gain && value != 1) {
        console_log("%s has no value: leave the number out", d->name);
        return false;
    }
    if (d->kind == COND_BOOLEAN && !gain && value != 0 && value != 1) {
        console_log("%s is there (1) or not (0)", d->name);
        return false;
    }
    if (value < (gain ? 1 : 0) || value > COND_VALUE_MAX) {
        console_log("The value is a whole number from %d to %d", gain ? 1 : 0, COND_VALUE_MAX);
        return false;
    }
    return gain ? cond_gain_request(e->id, def, value, to) : cond_set_request(e->id, def, value, to);
}
