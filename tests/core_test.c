/* Tests for the game core without a window: entity ids, op rules (ops_check) and
 * op effects (ops_apply). Run with `make test`. Stubs: tests/core_stubs.c. */
#include "app.h"
#include "attrs.h"
#include "charcreate.h"
#include "baranim.h"
#include "hud.h"
#include "hud_game.h"
#include "hud_create.h"
#include "panel.h"
#include "dialog.h"
#include "commands.h"
#include "toast.h"
#include "question_ui.h"
#include "menu_ui.h"
#include "session_ui.h"
#include "start_ui.h"
#include "settings_ui.h"
#include "help_text.h"
#include "help_ui.h"
#include "session_chip.h"
#include "players_ui.h"
#include "sheet.h"
#include "sheet_ui.h"
#include "quick_ui.h"
#include "parties_ui.h"
#include "radial.h"
#include "radial_game.h"
#include "settings.h"
#include "image.h"
#include "netmsg.h"
#include "ops.h"
#include "level_tool.h"
#include "level_ui.h"
#include "moves.h"
#include "recover.h"
#include "attacks.h"
#include "blocks.h"
#include "dodges.h"
#include "phases.h"
#include "target_ui.h"
#include "move_ui.h"
#include "presence.h"
#include "party.h"
#include "levels.h"
#include "conditions.h"
#include "cond_request.h"
#include "cond_ui.h"
#include "session.h"
#include "textwrap.h"
#include "savefmt.h"
#include "wall_tool.h"
#include "wall_ui.h"
#include "waypoints_ui.h"
#include "top_labels.h"
#include "init_view.h"
#include "init_ui.h"
#include "dice_ui.h"
#include "hotbar.h"
#include "hotbar_ui.h"
#include "texenc.h"

#include <limits.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

/* The wire format (netmsg.h) numbers ops and stats like ops.h, so session.c can convert by value. */
_Static_assert((int)NOP_MOVE == (int)OP_MOVE && (int)NOP_SPAWN == (int)OP_SPAWN && (int)NOP_DELETE == (int)OP_DELETE &&
               (int)NOP_SET_STATS == (int)OP_SET_STATS && (int)NOP_SET_ICON == (int)OP_SET_ICON &&
               (int)NOP_SET_BACKGROUND == (int)OP_SET_BACKGROUND && (int)NOP_GRID_ORIENTATION == (int)OP_GRID_ORIENTATION &&
               (int)NOP_WAYPOINT_SET == (int)OP_WAYPOINT_SET && (int)NOP_WAYPOINT_DELETE == (int)OP_WAYPOINT_DELETE &&
               (int)NOP_INIT_ADD == (int)OP_INIT_ADD && (int)NOP_INIT_REMOVE == (int)OP_INIT_REMOVE &&
               (int)NOP_INIT_CLEAR == (int)OP_INIT_CLEAR && (int)NOP_INIT_SHOW == (int)OP_INIT_SHOW &&
               (int)NOP_INIT_NEXT == (int)OP_INIT_NEXT && (int)NOP_SET_OWNER == (int)OP_SET_OWNER && (int)NOP_SET_HEALTH == (int)OP_SET_HEALTH &&
               (int)NOP_SET_NAME == (int)OP_SET_NAME && (int)NOP_SET_STAMINA == (int)OP_SET_STAMINA &&
               (int)NOP_SET_PARTY == (int)OP_SET_PARTY && (int)NOP_MOVE_ACTION == (int)OP_MOVE_ACTION &&
               (int)NOP_SET_TEST_MODE == (int)OP_SET_TEST_MODE && (int)NOP_RECOVER_ACTION == (int)OP_RECOVER_ACTION &&
               (int)NOP_ATTACK_ACTION == (int)OP_ATTACK_ACTION && (int)NETMSG_ATTACK_DIRS == (int)DIR_COUNT &&
               (int)NOP_BLOCK_ACTION == (int)OP_BLOCK_ACTION && (int)NETMSG_BLOCK_DIRS == (int)BLOCK_DIRS &&
               (int)NOP_DODGE_ACTION == (int)OP_DODGE_ACTION && (int)NSTAT_EVASION == (int)STAT_EVASION &&
               (int)NOP_TAKE_BACK == (int)OP_TAKE_BACK && (int)NOP_SET_LEVELS == (int)OP_SET_LEVELS && (int)NOP_CONDITION == (int)OP_CONDITION &&
               (int)NETMSG_MAX_RESULTS == (int)PHASES_MAX_RESULTS &&
               (int)NETMSG_ATTACK_ROLLS == (int)OUTCOME_COUNT && (int)NETMSG_MAX_DAMAGE == (int)ATTACK_MAX_DAMAGE &&
               (int)NOP_ROLL == (int)OP_COUNT,
               "NetOpType must match OpType");
_Static_assert((int)NSTAT_SIZE == (int)STAT_SIZE && (int)NSTAT_MAXHEALTH == (int)STAT_MAXHEALTH &&
               (int)NSTAT_SPEED == (int)STAT_SPEED && (int)NSTAT_INITIATIVE == (int)STAT_INITIATIVE, "stat bits must match");
_Static_assert((int)NSTAT_MAXSTAMINA == (int)STAT_MAXSTAMINA, "stamina bit");
_Static_assert((int)NSTAT_STR == (int)STAT_STR && (int)NSTAT_AGI == (int)STAT_AGI && (int)NSTAT_COG == (int)STAT_COG &&
               (int)NSTAT_SPI == (int)STAT_SPI && (int)NSTAT_ALL == (int)STAT_ALL && NETMSG_ATTRS == ATTR_COUNT,
               "attribute bits must match");
_Static_assert(SIZE_MIN == SAVEFMT_MIN_SIZE && SIZE_MAX_CLASS == SAVEFMT_MAX_SIZE, "size limits must match");
_Static_assert((int)OPR_LAST <= (int)NETMSG_MAX_REASON, "OpResult must fit OP_REJECTED");
_Static_assert(PLAYER_NAME_MAX == SAVEFMT_OWNER_MAX && WAYPOINT_NAME_MAX == SAVEFMT_NAME_MAX, "name sizes");
_Static_assert(CHAR_NAME_MAX == SAVEFMT_CHAR_NAME_MAX, "character name sizes");
_Static_assert(LEVEL_MIN == SAVEFMT_MIN_LEVEL && LEVEL_MAX == SAVEFMT_MAX_LEVEL, "level limits must match");
_Static_assert(NETMSG_MAX_LEVEL_TILES == LEVELS_OP_MAX, "tiles per level op");
_Static_assert(LEVELS_OP_MAX <= SAVEFMT_MAX_ENTITIES, "level ops must pass the generic value caps (count_ok, op_ok)");
_Static_assert(NETMSG_MAX_CONDITIONS == CONDITIONS_MAX && NETMSG_MAX_COND_VALUE == COND_VALUE_MAX,
               "condition limits on the wire");
_Static_assert(COND_DEFS_MAX <= 255, "NetOp.action holds the condition");
_Static_assert(SAVEFMT_MAX_CONDITIONS == CONDITIONS_MAX && SAVEFMT_MAX_COND_VALUE == COND_VALUE_MAX &&
               SAVEFMT_COND_ID_MAX == COND_ID_MAX + 1, "condition limits in saves");

extern char stub_last_log[1024];
extern char stub_confirm_q[512];
extern ConfirmFn stub_confirm_fn;
extern bool stub_confirm_busy;
void stub_confirm_reply(bool yes);
extern int stub_clip_sets;
extern bool stub_clip_on;
extern int stub_log_count;
extern Texture *stub_background;
extern int stub_bad_releases;
extern const char *stub_question;
extern bool stub_modified;
extern int stub_ui_steps;
extern int stub_player_count, stub_unhosts;
extern int stub_icon_requests;
extern uint32_t stub_claimed;
extern uint32_t stub_icon_for;
extern SessionPlayer stub_players[12];
extern int stub_nplayers, stub_kicks, stub_bans_made, stub_unbans, stub_nbans;
extern char stub_kicked[32], stub_banned[32], stub_unbanned[32], stub_ban_names[4][32];
extern char stub_end_reason[192], stub_host_note[512];
extern bool stub_host, stub_joining, stub_host_ok, stub_join_ok, stub_code_ready, stub_host_direct;
extern int stub_hosts, stub_joins, stub_leaves;
extern char stub_host_name[32], stub_join_code[320], stub_join_name[32];
extern char stub_current_file[256];
extern int stub_saves, stub_save_as, stub_loads, stub_forced_loads;
extern int stub_answers, stub_answer_yes, stub_waiting;
extern int stub_theme_changes, stub_log_clears, stub_history_clears, stub_gm_toggles;
int stub_refs(Texture *t);

static int failures, checks;

#define CHECK(cond) do {                                                       \
        checks++;                                                              \
        if (!(cond)) {                                                         \
            failures++;                                                        \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                      \
    } while (0)

#define CHECK_R(expr, want) do {                                               \
        OpResult got_ = (expr);                                                \
        checks++;                                                              \
        if (got_ != (want)) {                                                  \
            failures++;                                                        \
            fprintf(stderr, "%s:%d: %s = \"%s\", expected \"%s\"\n", __FILE__, __LINE__, #expr, \
                    ops_result_text(got_), ops_result_text(want));             \
        }                                                                      \
    } while (0)

/* Textures are opaque and the stubs never touch them, so any distinct addresses do. */
static char tex_storage[2];
#define TEX_A ((Texture *)&tex_storage[0])
#define TEX_B ((Texture *)&tex_storage[1])

static App app;

static void reset_table(void) {
    gh = &app;
    entities_delete_type(2);
    game_clear_initiative();
    da_clear(&app.waypoints);
    levels_clear();
    app.levelView = app.levelTint = false;
    app.hexSize = 40;
    app.isFlat = true;
    app.testMode = false;
}

static Entity *add_character(Hex tile, int speed, const char *owner) {
    Entity *e = entity_new_character(TEX_A, tile, SIZE_NORMAL, 10, speed, 0);
    snprintf(e->owner, sizeof(e->owner), "%s", owner);
    entity_register(e);
    return e;
}

static Entity *add_wall(Hex tile) {
    Entity *e = entity_new_wall(TEX_B, tile);
    entity_register(e);
    return e;
}

/* ---- entity ids ------------------------------------------------------------------------ */

static void test_entity_ids(void) {
    reset_table();
    Entity *a = add_character((Hex){ 0, 0 }, 3, "");
    Entity *b = add_wall((Hex){ 0, 1 });
    CHECK(a->id != 0 && b->id != 0 && a->id != b->id);
    CHECK(entity_by_id(a->id) == a && entity_by_id(b->id) == b);
    CHECK(entity_by_id(0) == NULL);
    Entity *clone = entity_clone(a, false);
    CHECK(clone->id == 0 && strcmp(clone->owner, a->owner) == 0);
    entity_register(clone);
    CHECK(clone->id != 0 && clone->id != a->id && entity_by_id(clone->id) == clone);
    uint32_t old = b->id;
    entities_delete_type(1);
    CHECK(entity_by_id(old) == NULL && entity_by_id(a->id) == a);
    Entity *c = add_wall((Hex){ 0, 1 });
    CHECK(c->id != old); /* ids are never reused */
}

static void test_initiative_values(void) {
    reset_table();
    Entity *a = add_character((Hex){ 0, 0 }, 3, "");
    Entity *b = add_character((Hex){ 0, 4 }, 3, "");
    Entity *c = add_character((Hex){ 0, 8 }, 3, "");
    Entity *order[3] = { a, b, c };
    double values[3] = { 0.2, 0.9, 0.5 };
    game_initiative_list(order, values, 3);
    /* highest roll first */
    CHECK(gh->init.count == 3);
    CHECK(gh->init.items[0].entity == b && gh->init.items[1].entity == c && gh->init.items[2].entity == a);
    CHECK(gh->init.items[0].value == 0.9);
    /* entities already in the initiative keep their roll */
    double again[3] = { 0.99, 0.0, 0.0 };
    game_initiative_list(order, again, 3);
    CHECK(gh->init.count == 3 && gh->init.items[0].entity == b && gh->init.items[2].value == 0.2);
}

/* ---- ops_check ------------------------------------------------------------------------- */

static const OpAuthor GM = { .gm = true };

static OpAuthor player(const char *name) {
    OpAuthor a = { .gm = false };
    snprintf(a.name, sizeof(a.name), "%s", name);
    return a;
}

/* the tile n steps from h in neighbour direction dir */
static Hex steps(Hex h, int dir, int n) {
    for (int i = 0; i < n; i++) h = hex_neighbor_raw(h, dir);
    return h;
}

static Op move_op(const Entity *e, Hex to) { return (Op){ .type = OP_MOVE, .id = e->id, .tile = to }; }

static void test_player_moves(void) {
    reset_table();
    Hex start = { 10, 10 };
    Entity *hero = add_character(start, 3, "Alice");
    Entity *orc = add_character(steps(start, 3, 4), 3, "");
    OpAuthor alice = player("Alice"), bob = player("Bob"), lower = player("alice"), nobody = player("");
    Op near = move_op(hero, steps(start, 0, 2));
    Op far = move_op(hero, steps(start, 0, 5));
    CHECK(hex_distance(start, near.tile) == 2 && hex_distance(start, far.tile) == 5);

    CHECK_R(ops_check(&near, &alice), OPR_OK);
    CHECK_R(ops_check(&near, &lower), OPR_OK); /* names compare case-insensitively */
    CHECK_R(ops_check(&near, &bob), OPR_NOT_YOURS);
    CHECK_R(ops_check(&far, &alice), OPR_OUT_OF_RANGE);
    CHECK_R(ops_check(&far, &GM), OPR_OK); /* the GM is not limited */

    Op orc_move = move_op(orc, steps(orc->tile, 0, 1));
    CHECK_R(ops_check(&orc_move, &alice), OPR_NOT_YOURS); /* unowned characters belong to the GM */
    CHECK_R(ops_check(&orc_move, &nobody), OPR_NOT_YOURS);
    CHECK_R(ops_check(&orc_move, &GM), OPR_OK);

    /* a wall blocks its tile */
    Hex blocked = steps(start, 0, 1);
    Entity *wall = add_wall(blocked);
    Op into_wall = move_op(hero, blocked);
    CHECK_R(ops_check(&into_wall, &alice), OPR_OUT_OF_RANGE);

    /* only characters move; unknown ids are rejected for everyone */
    Op wall_move = move_op(wall, start);
    CHECK_R(ops_check(&wall_move, &GM), OPR_NO_ENTITY);
    Op gone = { .type = OP_MOVE, .id = 9999, .tile = start };
    CHECK_R(ops_check(&gone, &GM), OPR_NO_ENTITY);
}

static void test_turns(void) {
    reset_table();
    Entity *hero = add_character((Hex){ 10, 10 }, 3, "Alice");
    Entity *orc = add_character((Hex){ 20, 20 }, 3, "Bob");
    OpAuthor alice = player("Alice"), bob = player("Bob");
    Op next = { .type = OP_INIT_NEXT };

    /* no initiative: free movement, but there is no turn to pass */
    Op hero_move = move_op(hero, hex_neighbor_raw(hero->tile, 0));
    CHECK_R(ops_check(&hero_move, &alice), OPR_OK);
    CHECK_R(ops_check(&next, &alice), OPR_NOT_YOUR_TURN);

    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    /* during initiative players move with move actions only (test_move_actions); the GM still moves freely */
    CHECK_R(ops_check(&hero_move, &alice), OPR_USE_ACTION);
    CHECK_R(ops_check(&hero_move, &GM), OPR_OK);
    CHECK_R(ops_check(&next, &alice), OPR_NOT_YOUR_TURN);
    CHECK_R(ops_check(&next, &GM), OPR_OK);

    game_next_turn();
    Entity *cur = gh->currentTurn;
    CHECK(cur == hero || cur == orc);
    Entity *other = cur == hero ? orc : hero;
    OpAuthor cur_owner = cur == hero ? alice : bob, other_owner = cur == hero ? bob : alice;
    Op cur_move = move_op(cur, hex_neighbor_raw(cur->tile, 0));
    Op other_move = move_op(other, hex_neighbor_raw(other->tile, 0));
    CHECK_R(ops_check(&cur_move, &cur_owner), OPR_USE_ACTION);
    CHECK_R(ops_check(&other_move, &other_owner), OPR_USE_ACTION);
    CHECK_R(ops_check(&other_move, &GM), OPR_OK);
    next.id = gh->currentTurn ? gh->currentTurn->id : 0;
    CHECK_R(ops_check(&next, &cur_owner), OPR_OK);
    CHECK_R(ops_check(&next, &other_owner), OPR_NOT_YOUR_TURN);

    /* an op built for an earlier turn is stale */
    Op stale = { .type = OP_INIT_NEXT, .id = 0 };
    CHECK_R(ops_check(&stale, &GM), OPR_STALE);
    CHECK_R(ops_check(&stale, &cur_owner), OPR_STALE);

    /* a player cannot pass the turn of an unowned character */
    Entity *npc = add_character((Hex){ 30, 30 }, 3, "");
    gh->currentTurn = npc;
    Op next_npc = { .type = OP_INIT_NEXT, .id = npc->id };
    CHECK_R(ops_check(&next_npc, &alice), OPR_NOT_YOUR_TURN);
    CHECK_R(ops_check(&next_npc, &GM), OPR_OK);
}

static void test_gm_only(void) {
    reset_table();
    Entity *hero = add_character((Hex){ 10, 10 }, 3, "Alice");
    OpAuthor alice = player("Alice");
    Op ops[] = {
        { .type = OP_SPAWN },
        { .type = OP_DELETE },
        { .type = OP_SET_STATS },
        { .type = OP_SET_ICON, .image = TEX_A },
        { .type = OP_SET_BACKGROUND },
        { .type = OP_GRID_ORIENTATION },
        { .type = OP_WAYPOINT_SET, .name = "camp" },
        { .type = OP_WAYPOINT_DELETE, .name = "camp" },
        { .type = OP_INIT_ADD },
        { .type = OP_INIT_REMOVE },
        { .type = OP_INIT_CLEAR },
        { .type = OP_INIT_SHOW },
        { .type = OP_SET_OWNER, .name = "Alice" },
    };
    for (size_t i = 0; i < sizeof(ops) / sizeof(ops[0]); i++) {
        Op *op = &ops[i];
        if (op->type == OP_DELETE || op->type == OP_SET_STATS || op->type == OP_SET_ICON ||
            op->type == OP_INIT_ADD || op->type == OP_INIT_REMOVE || op->type == OP_SET_OWNER)
            da_push(&op->ids, hero->id);
        if (op->type == OP_INIT_ADD) da_push(&op->values, 0.5);
        CHECK_R(ops_check(op, &alice), OPR_GM_ONLY);
        CHECK_R(ops_check(op, &GM), OPR_OK);
        op_free(op);
    }
}

static void test_structure(void) {
    reset_table();
    Entity *hero = add_character((Hex){ 10, 10 }, 3, "");

    Op del = { .type = OP_DELETE };
    da_push(&del.ids, hero->id);
    da_push(&del.ids, 12345);
    CHECK_R(ops_check(&del, &GM), OPR_NO_ENTITY);
    op_free(&del);

    Op add = { .type = OP_INIT_ADD };
    da_push(&add.ids, hero->id);
    CHECK_R(ops_check(&add, &GM), OPR_INVALID); /* no roll for it */
    da_push(&add.values, NAN);
    CHECK_R(ops_check(&add, &GM), OPR_INVALID);
    add.values.items[0] = 0.5;
    CHECK_R(ops_check(&add, &GM), OPR_OK);
    op_free(&add);

    Op own = { .type = OP_SET_OWNER, .name = "two words" };
    da_push(&own.ids, hero->id);
    CHECK_R(ops_check(&own, &GM), OPR_INVALID);
    snprintf(own.name, sizeof(own.name), "Alice");
    CHECK_R(ops_check(&own, &GM), OPR_OK);
    own.name[0] = '\0';
    CHECK_R(ops_check(&own, &GM), OPR_OK); /* "" removes the owner */
    op_free(&own);

    Op wp = { .type = OP_WAYPOINT_SET };
    CHECK_R(ops_check(&wp, &GM), OPR_INVALID); /* no name */
    memset(wp.name, 'x', sizeof(wp.name));
    CHECK_R(ops_check(&wp, &GM), OPR_INVALID); /* not terminated */

    Op spawn = { .type = OP_SPAWN };
    da_push(&spawn.specs, ((EntitySpec){ .type = ENTITY_WALL, .image = NULL }));
    CHECK_R(ops_check(&spawn, &GM), OPR_INVALID); /* no image */
    op_free(&spawn);

    Op icon = { .type = OP_SET_ICON };
    da_push(&icon.ids, hero->id);
    CHECK_R(ops_check(&icon, &GM), OPR_INVALID); /* no image */
    op_free(&icon);

    Op bogus = { .type = OP_COUNT };
    CHECK_R(ops_check(&bogus, &GM), OPR_INVALID);
    Op neg = { .type = (OpType)-1 }, huge = { .type = (OpType)1000 };
    CHECK_R(ops_check(&neg, &GM), OPR_INVALID);
    CHECK_R(ops_check(&huge, &GM), OPR_INVALID);

    Op inf = { .type = OP_INIT_ADD };
    da_push(&inf.ids, hero->id);
    da_push(&inf.values, INFINITY);
    CHECK_R(ops_check(&inf, &GM), OPR_INVALID);
    op_free(&inf);

    Op badtype = { .type = OP_SPAWN };
    da_push(&badtype.specs, ((EntitySpec){ .type = (EntityType)7, .image = TEX_A }));
    CHECK_R(ops_check(&badtype, &GM), OPR_INVALID);
    op_free(&badtype);

    /* untrusted input: players cannot probe ids, names must be terminated, lists are capped */
    OpAuthor alice = player("Alice");
    Op pdel = { .type = OP_DELETE };
    da_push(&pdel.ids, 777777);
    CHECK_R(ops_check(&pdel, &alice), OPR_GM_ONLY);
    op_free(&pdel);

    OpAuthor loose = { .gm = true };
    memset(loose.name, 'x', sizeof(loose.name));
    Op any = { .type = OP_INIT_CLEAR };
    CHECK_R(ops_check(&any, &loose), OPR_INVALID);

    Op big = { .type = OP_DELETE };
    big.ids.count = SAVEFMT_MAX_ENTITIES + 1;
    CHECK_R(ops_check(&big, &GM), OPR_INVALID);
    big.ids.count = 0;
    op_free(&big);

    Op oob_move = move_op(hero, (Hex){ SAVEFMT_MAX_COORD + 1, 0 });
    CHECK_R(ops_check(&oob_move, &GM), OPR_INVALID);
    Op oob_wp = { .type = OP_WAYPOINT_SET, .name = "x", .tile = { 0, -SAVEFMT_MAX_COORD - 1 } };
    CHECK_R(ops_check(&oob_wp, &GM), OPR_INVALID);
    Op oob_spawn = { .type = OP_SPAWN };
    da_push(&oob_spawn.specs, ((EntitySpec){ .type = ENTITY_WALL, .image = TEX_A, .tile = { INT_MAX, 0 } }));
    CHECK_R(ops_check(&oob_spawn, &GM), OPR_INVALID);
    op_free(&oob_spawn);
}

/* ---- ops_apply ------------------------------------------------------------------------- */

static void test_apply_entities(void) {
    reset_table();
    Op spawn = { .type = OP_SPAWN };
    da_push(&spawn.specs, ((EntitySpec){ .type = ENTITY_CHARACTER, .image = TEX_A, .tile = { 5, 5 },
                                         .size = SIZE_NORMAL, .maxHealth = 20, .health = 7, .attack = 1,
                                         .speed = 4, .initiative = 2 }));
    da_push(&spawn.specs, ((EntitySpec){ .type = ENTITY_WALL, .image = TEX_B, .tile = { 5, 6 } }));
    int a0 = stub_refs(TEX_A), b0 = stub_refs(TEX_B);
    CHECK_R(ops_submit(&spawn), OPR_OK);
    CHECK(stub_refs(TEX_A) == a0 + 1 && stub_refs(TEX_B) == b0 + 1);
    CHECK(spawn.ids.count == 2 && gh->entities.count == 2);
    Entity *hero = entity_by_id(spawn.ids.items[0]);
    Entity *wall = entity_by_id(spawn.ids.items[1]);
    CHECK(hero && hero->type == ENTITY_CHARACTER && hero->image == TEX_A && hex_eq(hero->tile, (Hex){ 5, 5 }));
    CHECK(hero && hero->maxHealth == 20 && hero->health == 7 && hero->attack == 1 &&
          hero->speed == 4 && hero->initiative == 2);
    CHECK(wall && wall->type == ENTITY_WALL && wall->image == TEX_B && hex_eq(wall->tile, (Hex){ 5, 6 }));
    op_free(&spawn);
    if (!hero || !wall) return;

    Op mv = move_op(hero, (Hex){ 7, 5 });
    CHECK_R(ops_submit(&mv), OPR_OK);
    CHECK(hex_eq(hero->tile, (Hex){ 7, 5 }));

    /* only the masked stats change, speed is capped, walls are skipped */
    Op st = { .type = OP_SET_STATS, .statMask = STAT_SPEED | STAT_INITIATIVE, .speed = 5000, .initiative = 9, .maxHealth = 1 };
    da_push(&st.ids, hero->id);
    da_push(&st.ids, wall->id);
    CHECK_R(ops_submit(&st), OPR_OK);
    CHECK(hero->speed == MAX_SPEED && hero->initiative == 9 && hero->maxHealth == 20);
    op_free(&st);

    Op icon = { .type = OP_SET_ICON, .image = TEX_B };
    da_push(&icon.ids, hero->id);
    a0 = stub_refs(TEX_A);
    b0 = stub_refs(TEX_B);
    CHECK_R(ops_submit(&icon), OPR_OK);
    CHECK(hero->image == TEX_B);
    CHECK(stub_refs(TEX_A) == a0 - 1 && stub_refs(TEX_B) == b0 + 1);
    op_free(&icon);

    Op own = { .type = OP_SET_OWNER, .name = "Alice" };
    da_push(&own.ids, hero->id);
    da_push(&own.ids, wall->id);
    CHECK_R(ops_submit(&own), OPR_OK);
    CHECK(strcmp(hero->owner, "Alice") == 0 && wall->owner[0] == '\0');
    own.name[0] = '\0';
    CHECK_R(ops_submit(&own), OPR_OK);
    CHECK(hero->owner[0] == '\0');
    op_free(&own);

    Op del = { .type = OP_DELETE };
    da_push(&del.ids, wall->id);
    uint32_t wall_id = wall->id;
    b0 = stub_refs(TEX_B);
    CHECK_R(ops_submit(&del), OPR_OK);
    CHECK(gh->entities.count == 1 && entity_by_id(wall_id) == NULL);
    CHECK(stub_refs(TEX_B) == b0 - 1);
    op_free(&del);

    /* the same id twice: the second lookup finds nothing */
    Op twice = { .type = OP_DELETE };
    da_push(&twice.ids, hero->id);
    da_push(&twice.ids, hero->id);
    CHECK_R(ops_submit(&twice), OPR_OK);
    CHECK(gh->entities.count == 0);
    op_free(&twice);

    /* rejected ops change nothing and tell the user why */
    Op bad = { .type = OP_MOVE, .id = 4242, .tile = { 0, 0 } };
    CHECK_R(ops_submit(&bad), OPR_NO_ENTITY);
    CHECK(strcmp(stub_last_log, "That entity no longer exists") == 0);
}

static void test_apply_world(void) {
    reset_table();
    int a0 = stub_refs(TEX_A);
    Op bg = { .type = OP_SET_BACKGROUND, .image = TEX_A };
    CHECK_R(ops_submit(&bg), OPR_OK);
    CHECK(stub_background == TEX_A && stub_refs(TEX_A) == a0 + 1);
    bg.image = NULL;
    CHECK_R(ops_submit(&bg), OPR_OK);
    CHECK(stub_background == NULL && stub_refs(TEX_A) == a0);

    bool flat = gh->isFlat;
    Op grid = { .type = OP_GRID_ORIENTATION };
    CHECK_R(ops_submit(&grid), OPR_OK);
    CHECK(gh->isFlat != flat);

    Op set = { .type = OP_WAYPOINT_SET, .tile = { 1, 2 }, .name = "Camp" };
    CHECK_R(ops_submit(&set), OPR_OK);
    CHECK(gh->waypoints.count == 1 && strcmp(gh->waypoints.items[0].name, "Camp") == 0);
    Op move = { .type = OP_WAYPOINT_SET, .tile = { 3, 4 }, .name = "camp" };
    CHECK_R(ops_submit(&move), OPR_OK); /* same waypoint: keeps its name, moves */
    CHECK(gh->waypoints.count == 1 && strcmp(gh->waypoints.items[0].name, "Camp") == 0);
    CHECK(hex_eq(gh->waypoints.items[0].tile, (Hex){ 3, 4 }));
    Op del = { .type = OP_WAYPOINT_DELETE, .name = "CAMP" };
    CHECK_R(ops_submit(&del), OPR_OK);
    CHECK(gh->waypoints.count == 0);
}

static void test_apply_initiative(void) {
    reset_table();
    Entity *a = add_character((Hex){ 0, 0 }, 3, "");
    Entity *b = add_character((Hex){ 0, 4 }, 3, "");
    Entity *c = add_character((Hex){ 0, 8 }, 3, "");
    Op add = { .type = OP_INIT_ADD };
    Entity *es[3] = { a, b, c };
    double vals[3] = { 0.2, 0.9, 0.5 };
    for (int i = 0; i < 3; i++) {
        da_push(&add.ids, es[i]->id);
        da_push(&add.values, vals[i]);
    }
    CHECK_R(ops_submit(&add), OPR_OK);
    CHECK(gh->init.count == 3 && gh->init.items[0].entity == b && gh->init.items[2].entity == a);
    op_free(&add);

    Op next = { .type = OP_INIT_NEXT };
    CHECK_R(ops_submit(&next), OPR_OK);
    CHECK(gh->currentTurn == b); /* order is b, c, a; the first next starts with the highest roller */

    /* an op that names the current turn advances it */
    Op next2 = { .type = OP_INIT_NEXT, .id = gh->currentTurn->id };
    CHECK_R(ops_submit(&next2), OPR_OK);
    CHECK(gh->currentTurn == c);
    Op stale = { .type = OP_INIT_NEXT, .id = b->id }; /* b's turn is over */
    CHECK_R(ops_submit(&stale), OPR_STALE);
    Op next3 = { .type = OP_INIT_NEXT, .id = gh->currentTurn->id };
    CHECK_R(ops_submit(&next3), OPR_OK);
    CHECK(gh->currentTurn == a);
    Op next4 = { .type = OP_INIT_NEXT, .id = gh->currentTurn->id };
    CHECK_R(ops_submit(&next4), OPR_OK);
    CHECK(gh->currentTurn == b); /* full circle: b is current again */

    /* removing the current one passes the turn to the next in order, not the one after */
    Op rm = { .type = OP_INIT_REMOVE };
    da_push(&rm.ids, b->id);
    CHECK_R(ops_submit(&rm), OPR_OK);
    CHECK(gh->init.count == 2 && !game_is_in_initiative(b) && gh->currentTurn == c);
    op_free(&rm);
    /* removing the last one in order while it is current wraps around */
    Op next5 = { .type = OP_INIT_NEXT, .id = gh->currentTurn->id };
    CHECK_R(ops_submit(&next5), OPR_OK);
    CHECK(gh->currentTurn == a);
    Op rm2 = { .type = OP_INIT_REMOVE };
    da_push(&rm2.ids, a->id);
    CHECK_R(ops_submit(&rm2), OPR_OK);
    CHECK(gh->init.count == 1 && gh->currentTurn == c && gh->currentTurnIndex == 0);
    op_free(&rm2);
    /* removing one before the current keeps the current */
    Op add2 = { .type = OP_INIT_ADD };
    da_push(&add2.ids, a->id);
    da_push(&add2.values, 0.95); /* order a, c; c is current */
    da_push(&add2.ids, b->id);
    da_push(&add2.values, 0.05); /* order a, c, b */
    CHECK_R(ops_submit(&add2), OPR_OK);
    op_free(&add2);
    CHECK(gh->currentTurn == c && gh->currentTurnIndex == 1); /* the index follows c to its new place */

    /* deleting an entity also takes it out of the initiative */
    Op del = { .type = OP_DELETE };
    da_push(&del.ids, c->id);
    CHECK_R(ops_submit(&del), OPR_OK);
    CHECK(gh->init.count == 2 && gh->init.items[0].entity == a);
    CHECK(gh->currentTurn == b); /* c was current; removing it passes the turn on */
    op_free(&del);

    Op show = { .type = OP_INIT_SHOW };
    bool visible = gh->initMarkers.items[0]->visible;
    CHECK_R(ops_submit(&show), OPR_OK);
    CHECK(gh->initMarkers.items[0]->visible != visible);

    Op clear = { .type = OP_INIT_CLEAR };
    CHECK_R(ops_submit(&clear), OPR_OK);
    CHECK(gh->init.count == 0 && gh->currentTurn == NULL);
}

extern bool stub_client;
extern int stub_sent_ops;

static void test_host_ids(void) {
    reset_table();
    /* spawn ops broadcast by the host create the entities with the host's ids */
    Op op = { .type = OP_SPAWN, .keepIds = true };
    da_push(&op.specs, ((EntitySpec){ .type = ENTITY_CHARACTER, .image = TEX_A, .tile = { 1, 1 }, .speed = 3 }));
    da_push(&op.specs, ((EntitySpec){ .type = ENTITY_WALL, .image = TEX_B, .tile = { 2, 2 } }));
    da_push(&op.ids, 500u);
    da_push(&op.ids, 77u);
    ops_apply(&op);
    CHECK(op.ids.count == 2 && op.ids.items[0] == 500 && op.ids.items[1] == 77);
    CHECK(entity_by_id(500) && entity_by_id(500)->type == ENTITY_CHARACTER && entity_by_id(77));
    op_free(&op);
    /* later local ids do not collide with them */
    Entity *c = add_character((Hex){ 3, 3 }, 3, "");
    CHECK(c->id > 500);

    /* the snapshot's entities get the host's ids in order */
    uint32_t ids[3] = { 9, 10, 11 }, dup[3] = { 9, 9, 11 };
    CHECK(!entities_set_ids(ids, 2));  /* wrong count */
    CHECK(!entities_set_ids(dup, 3));  /* duplicate */
    CHECK(entities_set_ids(ids, 3));
    CHECK(app.entities.items[0]->id == 9 && app.entities.items[2]->id == 11 && entity_by_id(500) == NULL);
}

static void test_remote_view_state(void) {
    reset_table();
    Entity *a = add_character((Hex){ 0, 0 }, 3, "bob");
    Entity *b = add_character((Hex){ 5, 5 }, 3, "");
    /* a is selected locally and shows a path */
    app.hasSelectedEntity = true;
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, a->id);
    da_clear(&app.path);
    da_push(&app.path, ((Hex){ 0, 1 }));

    /* someone else moves b: the local path and selection stay */
    Op mv = { .type = OP_MOVE, .id = b->id, .tile = { 5, 6 }, .remote = true };
    ops_apply(&mv);
    CHECK(b->tile.col == 6 && app.path.count == 1 && app.hasSelectedEntity);

    /* someone else deletes b: still nothing to clear */
    Op del = { .type = OP_DELETE };
    da_push(&del.ids, b->id);
    del.remote = true;
    ops_apply(&del);
    CHECK(app.hasSelectedEntity && app.selectedEntities.count == 1);
    op_free(&del);

    /* someone else moves the selected entity: its highlights go */
    Op mv2 = { .type = OP_MOVE, .id = a->id, .tile = { 0, 1 }, .remote = true };
    ops_apply(&mv2);
    CHECK(!app.hasSelectedEntity && app.selectedEntities.count == 0);
}

static void test_client_submit(void) {
    reset_table();
    Entity *a = add_character((Hex){ 0, 0 }, 3, "Alice");
    Entity *b = add_character((Hex){ 4, 4 }, 3, "");
    stub_client = true;
    int sent = stub_sent_ops;
    /* a client checks locally, sends, and does not apply yet */
    Op ok = { .type = OP_MOVE, .id = a->id, .tile = { 0, 1 } };
    CHECK_R(ops_submit(&ok), OPR_OK);
    CHECK(stub_sent_ops == sent + 1 && a->tile.col == 0);
    /* refused ops are not sent */
    Op other = { .type = OP_MOVE, .id = b->id, .tile = { 4, 5 } };
    CHECK_R(ops_submit(&other), OPR_NOT_YOURS);
    CHECK(stub_sent_ops == sent + 1);
    /* spending is left to the host: an earlier "recover" in the same command may not be applied here yet */
    a->maxStamina = 9;
    a->stamina = 0;
    Op spend = { .type = OP_SET_STAMINA, .healthMode = STAMINA_SPEND, .value = 3 };
    da_push(&spend.ids, a->id);
    CHECK_R(ops_submit(&spend), OPR_OK);
    CHECK(stub_sent_ops == sent + 2 && a->stamina == 0);
    op_free(&spend);
    stub_client = false;
    CHECK(strcmp(ops_result_text(OPR_ALREADY_OWNED), "That character already has an owner") == 0);
}

static void test_create_helpers(void) {
    CHECK(strcmp(ops_result_text(OPR_TILE_TAKEN), "No room on that tile") == 0);
    Image src = { .w = 1000, .h = 600, .px = calloc(1000 * 600, 4) };
    for (int i = 0; i < 1000 * 600; i++) src.px[i * 4 + 3] = 255;
    Image s = image_scale_to_fit(&src, 512);
    CHECK(s.w == 512 && s.h == 307 && s.px && s.px[3] == 255 && s.px[(512 * 307 - 1) * 4 + 3] == 255);
    image_free(&s);
    Image small = image_scale_to_fit(&(Image){ .w = 10, .h = 20, .px = src.px }, 512);
    CHECK(small.w == 10 && small.h == 20 && memcmp(small.px, src.px, 10 * 20 * 4) == 0);
    image_free(&small);
    image_free(&src);
}

/* Shrinking token pictures: only big ones, and the transparent surroundings don't darken the rim */
static void test_image_shrink(void) {
    Image big = { .w = 2048, .h = 1024, .px = calloc(2048 * 1024, 4) };
    for (int i = 0; i < 2048 * 1024; i++)
        if (i % 2) memset(big.px + i * 4, 255, 4); /* every other pixel opaque white, the rest transparent black */
    image_shrink(&big, TOKEN_IMAGE_MAX);
    CHECK(big.w == 1024 && big.h == 512);
    CHECK(big.px[0] == 255 && big.px[1] == 255 && big.px[2] == 255 && big.px[3] == 127);
    uint8_t *same = big.px;
    image_shrink(&big, TOKEN_IMAGE_MAX);
    CHECK(big.px == same && big.w == 1024 && big.h == 512);
    image_free(&big);
}

extern const uint8_t *stub_tex_pixels;
extern int stub_tex_w, stub_tex_h, stub_blob_sets, stub_broadcasts;
void stub_blobs_clear(void);
static atomic_int encodings_done;
static void encoding_done(void) { encodings_done++; }

/* Background encoding: the texture is held meanwhile and gets the WebP data on the main thread */
static void test_texture_encoding(void) {
    static uint8_t px[64 * 64 * 4];
    for (int i = 0; i < (int)sizeof(px); i++) px[i] = (uint8_t)(i * 7);
    static char fake[2];
    Texture *t = (Texture *)&fake[0], *other = (Texture *)&fake[1];
    stub_tex_pixels = px;
    stub_tex_w = stub_tex_h = 64;
    int sets = stub_blob_sets, refs = stub_refs(t);
    encodings_done = 0;
    texenc_init(encoding_done);
    texenc_start(t, SAVE_IMG_LOSSLESS);
    texenc_start(t, SAVE_IMG_LOSSLESS); /* already on its way */
    CHECK(texenc_busy(t) && !texenc_busy(other));
    CHECK(stub_refs(t) == refs + 1);
    texenc_finish(other); /* nothing to wait for */
    for (int i = 0; i < 5000 && !encodings_done; i++) SDL_Delay(1);
    CHECK(encodings_done == 1 && stub_blob_sets == sets); /* done, but not collected */
    texenc_collect();
    CHECK(!texenc_busy(t) && stub_blob_sets == sets + 1 && stub_refs(t) == refs);
    size_t len = 0;
    int kind = -1, w = 0, h = 0;
    const uint8_t *blob = vkr_texture_blob(t, &len, &kind, &w, &h);
    uint8_t *rgba = NULL;
    CHECK(blob && kind == SAVE_IMG_LOSSLESS && w == 64 && h == 64);
    CHECK(blob && savefmt_decode_image(blob, len, &w, &h, &rgba) && memcmp(rgba, px, sizeof(px)) == 0);
    free(rgba);
    texenc_start(t, SAVE_IMG_LOSSLESS); /* has its WebP data */
    CHECK(!texenc_busy(t));

    texenc_start(other, SAVE_IMG_LOSSY);
    texenc_finish(other);
    CHECK(!texenc_busy(other) && stub_blob_sets == sets + 2 && stub_refs(other) == 0);
    stub_tex_pixels = NULL;
    stub_blobs_clear();
    texenc_start(t, SAVE_IMG_LOSSLESS); /* no pixels to encode */
    CHECK(!texenc_busy(t));
    texenc_init(NULL);
}

/* Hosting: a new picture's op waits for the encoding and is then applied and sent at once; offline it applies now */
static void test_deferred_ops(void) {
    reset_table();
    static uint8_t px[64 * 64 * 4];
    static char fake[3];
    Texture *a = (Texture *)&fake[0], *b = (Texture *)&fake[1], *c = (Texture *)&fake[2];
    stub_tex_pixels = px;
    stub_tex_w = stub_tex_h = 64;
    Op spawn = { .type = OP_SPAWN };
    da_push(&spawn.specs, ((EntitySpec){ .type = ENTITY_WALL, .image = a, .tile = { 1, 1 } }));

    CHECK_R(ops_submit(&spawn), OPR_OK); /* offline: at once, the encoding runs */
    CHECK(gh->entities.count == 1 && ops_deferred() == 0 && texenc_busy(a));
    texenc_finish(a);

    stub_host = true;
    int sent = stub_broadcasts;
    CHECK_R(ops_submit(&spawn), OPR_OK); /* encoded already */
    CHECK(gh->entities.count == 2 && stub_broadcasts == sent + 1);
    op_free(&spawn);

    Op bg = { .type = OP_SET_BACKGROUND, .image = b }, none = { .type = OP_SET_BACKGROUND };
    da_push(&spawn.specs, ((EntitySpec){ .type = ENTITY_WALL, .image = c, .tile = { 2, 2 } }));
    CHECK_R(ops_submit(&bg), OPR_OK);
    CHECK_R(ops_submit(&none), OPR_OK); /* after the picture it removes */
    CHECK_R(ops_submit(&spawn), OPR_OK);
    op_free(&spawn); /* the waiting op has its own data */
    CHECK(ops_deferred() == 3 && gh->entities.count == 2 && stub_broadcasts == sent + 1);
    ops_flush_deferred(); /* nothing collected yet */
    CHECK(ops_deferred() == 3);
    texenc_finish(b);
    texenc_finish(c);
    ops_flush_deferred();
    CHECK(ops_deferred() == 0 && gh->entities.count == 3 && stub_broadcasts == sent + 4);
    CHECK(stub_background == NULL && stub_refs(b) == 0 && stub_refs(c) == 1);

    stub_blobs_clear();
    CHECK_R(ops_submit(&bg), OPR_OK);
    ops_finish_deferred(); /* saving: waits */
    CHECK(ops_deferred() == 0 && stub_background == b && stub_broadcasts == sent + 5);

    stub_blobs_clear();
    bg.image = c;
    CHECK_R(ops_submit(&bg), OPR_OK);
    CHECK(ops_deferred() == 1);
    ops_drop_deferred(); /* another table was loaded */
    texenc_finish(c);
    ops_flush_deferred();
    CHECK(ops_deferred() == 0 && stub_background == b && stub_refs(c) == 1);
    CHECK_R(ops_submit(&none), OPR_OK);
    stub_host = false;
    stub_tex_pixels = NULL;
    stub_blobs_clear();
    reset_table();
}

/* Tales of Honor footprints: Wee to Big one tile, Huge a triangle of 3, Gigantic a tile and its 6 neighbours */
static void test_size_footprints(void) {
    const int want[] = { 1, 1, 1, 1, 1, 3, 7 };
    for (int size = SIZE_MIN; size <= SIZE_MAX_CLASS; size++) {
        Hex t[MAX_OCCUPIED];
        int n = character_occupied_tiles((Hex){ 4, 4 }, size, t);
        CHECK(n == want[size - SIZE_MIN] && hex_eq(t[0], (Hex){ 4, 4 }));
        for (int i = 1; i < n; i++) CHECK(hex_distance(t[i], (Hex){ 4, 4 }) == 1);
    }
}

/* Tales of Honor: a tile holds 5 bulk (Wee 0, Tiny 1, Small 2, Normal 3, Big 4; Huge 3 per tile; Gigantic 5 in
 * the centre, 3 on the edges); walls fill their tile */
static void test_tile_sharing(void) {
    reset_table();
    Hex t = { 0, 0 };
    Entity *a = add_character(t, 3, ""); /* Normal: 3 */
    CHECK(character_fits(t, SIZE_SMALL, NULL) && character_fits(t, SIZE_WEE, NULL));
    CHECK(!character_fits(t, SIZE_NORMAL, NULL) && !character_fits(t, SIZE_BIG, NULL));
    CHECK(character_fits(t, SIZE_BIG, a)); /* a itself is not counted */
    add_wall((Hex){ 0, 2 });
    CHECK(!character_fits((Hex){ 0, 2 }, SIZE_WEE, NULL));

    Hex g = { 10, 10 };
    Entity *big = add_character(g, 3, "");
    big->size = SIZE_GIGANTIC;
    Hex edge = hex_neighbor_raw(g, 0);
    CHECK(character_fits(g, SIZE_WEE, NULL) && !character_fits(g, SIZE_TINY, NULL));
    CHECK(character_fits(edge, SIZE_SMALL, NULL) && !character_fits(edge, SIZE_NORMAL, NULL));
    big->size = SIZE_HUGE; /* a triangle, 3 on each tile */
    CHECK(character_fits(g, SIZE_SMALL, NULL) && !character_fits(g, SIZE_NORMAL, NULL));
    CHECK(!character_fits(hex_neighbor_raw(g, 1), SIZE_NORMAL, NULL) && character_fits(hex_neighbor_raw(g, 3), SIZE_BIG, NULL));

    /* moving: a Small character may step onto a's tile and walk through it, a Normal one may not */
    Hex left = hex_neighbor_raw(t, 3), right = hex_neighbor_raw(t, 0);
    Entity *s = add_character(left, 2, "");
    s->size = SIZE_SMALL;
    TileSet r = { 0 };
    astar_range(s->tile, 2, s, &r);
    CHECK(ts_has(&r, t) && ts_has(&r, right));
    ts_free(&r);
    HexList path = { 0 };
    CHECK(astar_path_within(left, right, 2, s, &path) && path.count == 3 && hex_eq(path.items[1], t));
    s->size = SIZE_NORMAL;
    astar_range(s->tile, 2, s, &r);
    CHECK(!ts_has(&r, t));
    ts_free(&r);
    CHECK(!astar_path_within(left, right, 2, s, &path));
    da_free(&path);

    /* the path shown after a move is the mover's own, also when another character was first on its tile: a Small
     * one could walk straight through a's tile, the Normal one goes around */
    Entity *first = add_character((Hex){ 40, 40 }, 9, ""), *mover = add_character((Hex){ 40, 40 }, 9, "");
    first->size = SIZE_SMALL;
    mover->size = SIZE_NORMAL;
    Hex mid = hex_neighbor_raw(first->tile, 0), goal = hex_neighbor_raw(mid, 0);
    Entity *between = add_character(mid, 9, "");
    between->size = SIZE_NORMAL;
    game_move_character(goal, mover);
    CHECK(hex_eq(mover->tile, goal) && gh->path.count == 4);
    for (int i = 0; i < gh->path.count; i++) CHECK(!hex_eq(gh->path.items[i], mid));
    da_clear(&gh->path);

    /* drawing: the two on one tile get different places; alone, a character has the tile to itself */
    s->size = SIZE_SMALL;
    s->tile = t;
    entity_layout();
    CHECK(a->slots == 2 && s->slots == 2 && a->slot != s->slot && big->slots == 1);
    Entity *wee = add_character(hex_neighbor_raw(g, 1), 3, ""); /* on the Huge one's edge */
    wee->size = SIZE_WEE;
    entity_layout();
    CHECK(wee->slots == 2 && wee->slot == 1);
}

/* The console line holds the question, then the GM's answer. */
static void test_confirm_answer(void) {
    const char *q = "Nina: new character [2|7] size 1 HP 20 speed 6 init 1. Allow? (y/n)";
    char line[256];
    snprintf(line, sizeof(line), "%sy", q);
    CHECK(confirm_answer(q, line) == ANSWER_YES); /* a name starting with N is not the answer */
    snprintf(line, sizeof(line), "%s n", q);
    CHECK(confirm_answer(q, line) == ANSWER_NO);
    snprintf(line, sizeof(line), "%sNo", q);
    CHECK(confirm_answer(q, line) == ANSWER_NO);
    snprintf(line, sizeof(line), "%sYES ", q);
    CHECK(confirm_answer(q, line) == ANSWER_YES);
    CHECK(confirm_answer(q, q) == ANSWER_YES); /* just Enter */
    snprintf(line, sizeof(line), "%s#", q);
    CHECK(confirm_answer(q, line) == ANSWER_UNCLEAR); /* asked again */
    snprintf(line, sizeof(line), "%snope", q);
    CHECK(confirm_answer(q, line) == ANSWER_UNCLEAR);
    const char *b = "Bob wants to claim character #3. Allow? (y/n)";
    CHECK(confirm_answer(b, "y") == ANSWER_YES); /* the GM cleared the line first */
    CHECK(confirm_answer(b, " no ") == ANSWER_NO);
    CHECK(confirm_answer(b, "") == ANSWER_YES);
    CHECK(confirm_answer(b, "Bob wants to claim") == ANSWER_UNCLEAR); /* an edited question */
}

/* ---- HP rules (Tales of Honor) -------------------------------------------------------------- */

/* Tales of Honor's stats from the attributes (attrs.h) */
static void test_attr_rules(void) {
    AttrStats d = attr_derive((const int[ATTR_COUNT]){ 0, 0, 0, 0 });
    CHECK(d.maxHealth == 12 && d.maxStamina == 8 && d.speed == 3 && d.initiative == 0);
    d = attr_derive((const int[ATTR_COUNT]){ -2, -2, -2, -2 }); /* the steps' lowest */
    CHECK(d.maxHealth == 6 && d.maxStamina == 6 && d.speed == 2 && d.initiative == -2);
    d = attr_derive((const int[ATTR_COUNT]){ 3, 3, 3, 3 }); /* the steps' highest */
    CHECK(d.maxHealth == 21 && d.maxStamina == 11 && d.speed == 6 && d.initiative == 3);
    d = attr_derive((const int[ATTR_COUNT]){ -10, -10, 10, 0 }); /* :c's range: never below 0, speed at least 2 */
    CHECK(d.maxHealth == 0 && d.maxStamina == 0 && d.speed == 2 && d.initiative == 10);
    CHECK(attr_by_name("STR") == ATTR_STR && attr_by_name("agi") == ATTR_AGI && attr_by_name("Cog") == ATTR_COG);
    CHECK(attr_by_name("spi") == ATTR_SPI && attr_by_name("vig") == -1 && attr_by_name("") == -1);
    CHECK(!strcmp(ATTR_NAMES[ATTR_STR], "STR") && !strcmp(ATTR_NAMES[ATTR_SPI], "SPI"));
    CHECK(attr_valid(ATTR_MIN) && attr_valid(ATTR_MAX) && !attr_valid(ATTR_MIN - 1) && !attr_valid(ATTR_MAX + 1));
}

static void test_hp_rules(void) {
    CHECK(hp_clamp(25, 20) == 20 && hp_clamp(-25, 20) == -20 && hp_clamp(-3, 20) == -3);
    CHECK(hp_clamp(5, 0) == 0 && hp_clamp(5, -4) == 0); /* no max HP: nothing to track */
    CHECK(hp_clamp(-3000000000LL, 20) == -20);
    CHECK(hp_stage(20, 20) == HP_HEALTHY && hp_stage(10, 20) == HP_HEALTHY && hp_stage(9, 20) == HP_INJURED);
    CHECK(hp_stage(1, 20) == HP_INJURED && hp_stage(0, 20) == HP_DYING && hp_stage(-10, 20) == HP_DYING);
    CHECK(hp_stage(-11, 20) == HP_CRITICAL && hp_stage(-19, 20) == HP_CRITICAL && hp_stage(-20, 20) == HP_DEAD);
    CHECK(hp_stage(5, 11) == HP_INJURED && hp_stage(6, 11) == HP_HEALTHY);   /* odd max: half is 5.5 */
    CHECK(hp_stage(-5, 11) == HP_DYING && hp_stage(-6, 11) == HP_CRITICAL);
    CHECK(hp_stage(0, 0) == HP_HEALTHY);
    CHECK(strcmp(hp_stage_name(HP_CRITICAL), "Critical") == 0 && strcmp(hp_stage_name(HP_DEAD), "Dead") == 0);

    CHECK(hp_after_max_change(10, 10, 20) == 20); /* full HP stays full */
    CHECK(hp_after_max_change(0, 0, 20) == 20);   /* a new character without max HP */
    CHECK(hp_after_max_change(5, 10, 20) == 5);
    CHECK(hp_after_max_change(15, 20, 10) == 10);
    CHECK(hp_after_max_change(-15, 20, 10) == -10);

    HpBar b = hp_bar_layout(15, 20, 100, 80);
    CHECK(b.fill_x == 100 && b.fill_w == 60 && b.lines && b.injured_x == 140 && !b.critical);
    b = hp_bar_layout(-5, 20, 100, 80); /* dying: grows to the left out of the frame */
    CHECK(b.fill_x == 80 && b.fill_w == 20 && b.lines && b.critical && b.critical_x == 60);
    b = hp_bar_layout(-20, 20, 100, 80);
    CHECK(b.fill_x == 20 && b.fill_w == 80);
    b = hp_bar_layout(0, 20, 100, 80);
    CHECK(b.fill_w == 0 && b.critical);
    b = hp_bar_layout(3, 0, 100, 80);
    CHECK(b.fill_w == 0 && !b.lines && !b.critical);

    reset_table();
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    char name[CHAR_NAME_MAX + 16], want[32];
    entity_display_name(e, name, sizeof(name));
    snprintf(want, sizeof(want), "Character #%u", e->id);
    CHECK(strcmp(name, want) == 0);
    snprintf(e->name, sizeof(e->name), "Mao");
    entity_display_name(e, name, sizeof(name));
    CHECK(strcmp(name, "Mao") == 0);
}

static void test_split_args(void) {
    char buf[128], *argv[8];
    int n = split_args(":c name \"Mao Clausewitz\" h 20", buf, sizeof(buf), argv, 8);
    CHECK(n == 5 && strcmp(argv[1], "name") == 0 && strcmp(argv[2], "Mao Clausewitz") == 0 &&
          strcmp(argv[4], "20") == 0);
    n = split_args("  a\tb  ", buf, sizeof(buf), argv, 8);
    CHECK(n == 2 && strcmp(argv[0], "a") == 0 && strcmp(argv[1], "b") == 0);
    n = split_args(":c name \"Open quote", buf, sizeof(buf), argv, 8); /* runs to the end */
    CHECK(n == 3 && strcmp(argv[2], "Open quote") == 0);
    n = split_args("x\"y z\"w", buf, sizeof(buf), argv, 8);
    CHECK(n == 1 && strcmp(argv[0], "xy zw") == 0);
    CHECK(split_args("a b c", buf, sizeof(buf), argv, 2) == 2);
    n = split_args("abcdefghij", buf, 4, argv, 8); /* cut to the buffer */
    CHECK(n == 1 && strcmp(argv[0], "abc") == 0);
    CHECK(split_args("   ", buf, sizeof(buf), argv, 8) == 0);
}

static void test_health_and_names(void) {
    reset_table();
    Entity *hero = add_character((Hex){ 0, 0 }, 3, "Alice"); /* 10/10 HP */
    Entity *orc = add_character((Hex){ 0, 4 }, 3, "");
    OpAuthor alice = player("Alice"), bob = player("Bob");

    Op dmg = { .type = OP_SET_HEALTH, .healthMode = HEALTH_CHANGE, .value = -6 };
    da_push(&dmg.ids, hero->id);
    CHECK_R(ops_check(&dmg, &alice), OPR_OK); /* owners may change their HP */
    CHECK_R(ops_check(&dmg, &bob), OPR_NOT_YOURS);
    CHECK_R(ops_check(&dmg, &GM), OPR_OK);
    ops_apply(&dmg);
    CHECK(hero->health == 4);
    CHECK(strstr(stub_last_log, "Character #") && strstr(stub_last_log, ": 10/10 -> 4/10 (Injured)"));
    ops_apply(&dmg); /* changes add up */
    ops_apply(&dmg);
    CHECK(hero->health == -8 && hp_stage(hero->health, hero->maxHealth) == HP_CRITICAL);
    stub_last_log[0] = '\0';
    dmg.remote = true; /* someone else's change: no log line here */
    ops_apply(&dmg);
    CHECK(hero->health == -10 && stub_last_log[0] == '\0'); /* clamped to -max HP */

    Op set = { .type = OP_SET_HEALTH, .healthMode = HEALTH_SET, .value = 99 };
    da_push(&set.ids, hero->id);
    ops_apply(&set);
    CHECK(hero->health == 10);
    set.healthMode = 2;
    CHECK_R(ops_check(&set, &GM), OPR_INVALID);
    set.healthMode = HEALTH_SET;
    set.value = SAVEFMT_MAX_HP + 1;
    CHECK_R(ops_check(&set, &GM), OPR_INVALID);

    Op orc_hp = { .type = OP_SET_HEALTH, .healthMode = HEALTH_SET, .value = 1 };
    da_push(&orc_hp.ids, orc->id);
    CHECK_R(ops_check(&orc_hp, &alice), OPR_NOT_YOURS); /* unowned characters are the GM's */

    Op nm = { .type = OP_SET_NAME };
    snprintf(nm.charName, sizeof(nm.charName), "Mao Clausewitz");
    da_push(&nm.ids, hero->id);
    CHECK_R(ops_check(&nm, &alice), OPR_OK);
    CHECK_R(ops_check(&nm, &bob), OPR_NOT_YOURS);
    ops_apply(&nm);
    CHECK(strcmp(hero->name, "Mao Clausewitz") == 0);
    Op bad_nm = { .type = OP_SET_NAME };
    da_push(&bad_nm.ids, hero->id);
    CHECK_R(ops_check(&bad_nm, &GM), OPR_INVALID); /* "" is not a name */

    /* the other stats stay GM-only; max HP keeps full HP full */
    Op stats = { .type = OP_SET_STATS, .statMask = STAT_MAXHEALTH, .maxHealth = 20 };
    da_push(&stats.ids, hero->id);
    CHECK_R(ops_check(&stats, &alice), OPR_GM_ONLY);
    ops_apply(&stats);
    CHECK(hero->maxHealth == 20 && hero->health == 20);
    dmg.remote = false;
    ops_apply(&dmg); /* 14/20 */
    stats.maxHealth = 10;
    ops_apply(&stats);
    CHECK(hero->maxHealth == 10 && hero->health == 10);

    /* names travel with spawned copies (paste) */
    Op sp = { .type = OP_SPAWN };
    EntitySpec s = op_spec_from_entity(hero);
    CHECK(strcmp(s.name, "Mao Clausewitz") == 0);
    da_push(&sp.specs, s);
    CHECK_R(ops_check(&sp, &GM), OPR_OK);
    ops_apply(&sp);
    Entity *copy = sp.ids.count == 1 ? entity_by_id(sp.ids.items[0]) : NULL;
    CHECK(copy && strcmp(copy->name, "Mao Clausewitz") == 0);
    Op bad_sp = { .type = OP_SPAWN };
    snprintf(s.name, sizeof(s.name), "bad\x01");
    da_push(&bad_sp.specs, s);
    CHECK_R(ops_check(&bad_sp, &GM), OPR_INVALID);

    op_free(&dmg);
    op_free(&set);
    op_free(&orc_hp);
    op_free(&nm);
    op_free(&bad_nm);
    op_free(&stats);
    op_free(&sp);
    op_free(&bad_sp);
}

static void test_stamina(void) {
    reset_table();
    Entity *hero = add_character((Hex){ 0, 0 }, 3, "Alice");
    Entity *orc = add_character((Hex){ 0, 4 }, 3, "");
    CHECK(hero->stamina == 0 && hero->maxStamina == 0); /* no stamina stat by default */
    OpAuthor alice = player("Alice"), bob = player("Bob");

    Op ms = { .type = OP_SET_STATS, .statMask = STAT_MAXSTAMINA, .maxStamina = 9 };
    da_push(&ms.ids, hero->id);
    da_push(&ms.ids, orc->id);
    CHECK_R(ops_check(&ms, &alice), OPR_GM_ONLY);
    ops_apply(&ms); /* 0/0 counts as full: both start full */
    CHECK(hero->maxStamina == 9 && hero->stamina == 9 && orc->stamina == 9);

    Op spend = { .type = OP_SET_STAMINA, .healthMode = STAMINA_SPEND, .value = 4 };
    da_push(&spend.ids, hero->id);
    CHECK_R(ops_check(&spend, &alice), OPR_OK);
    CHECK_R(ops_check(&spend, &bob), OPR_NOT_YOURS);
    ops_apply(&spend);
    CHECK(hero->stamina == 5 && strstr(stub_last_log, ": stamina 9/9 -> 5/9") && !strstr(stub_last_log, "exhausted"));
    ops_apply(&spend); /* 1 left */
    CHECK_R(ops_check(&spend, &alice), OPR_NO_STAMINA); /* 1 - 4 < 0 */
    CHECK_R(ops_check(&spend, &GM), OPR_NO_STAMINA);    /* nobody spends below 0 */
    spend.value = 1;
    ops_apply(&spend);
    CHECK(hero->stamina == 0 && strstr(stub_last_log, "(exhausted)"));

    Op both = { .type = OP_SET_STAMINA, .healthMode = STAMINA_SPEND, .value = 2 };
    da_push(&both.ids, orc->id);
    da_push(&both.ids, hero->id);
    CHECK_R(ops_check(&both, &GM), OPR_NO_STAMINA); /* one of them can't: all refused */

    Op rec = { .type = OP_SET_STAMINA, .healthMode = HEALTH_CHANGE, .value = 20 };
    da_push(&rec.ids, hero->id);
    ops_apply(&rec);
    CHECK(hero->stamina == 9); /* up to max */
    Op set = { .type = OP_SET_STAMINA, .healthMode = HEALTH_SET, .value = -30 };
    da_push(&set.ids, hero->id);
    CHECK_R(ops_check(&set, &GM), OPR_OK); /* the failsafe: the GM may set a negative value */
    ops_apply(&set);
    CHECK(hero->stamina == -9);
    set.healthMode = 3;
    CHECK_R(ops_check(&set, &GM), OPR_INVALID);
    set.healthMode = HEALTH_SET;
    set.value = SAVEFMT_MAX_HP + 1;
    CHECK_R(ops_check(&set, &GM), OPR_INVALID);

    /* lowering max stamina keeps full stamina full and clamps the rest */
    ms.maxStamina = 5;
    ops_apply(&ms);
    CHECK(hero->stamina == -5 && orc->stamina == 5);

    /* max stamina stays within what the network can carry (spec: 0 to 1,000,000) */
    Op big = { .type = OP_SET_STATS, .statMask = STAT_MAXSTAMINA, .maxStamina = SAVEFMT_MAX_HP + 1 };
    da_push(&big.ids, hero->id);
    CHECK_R(ops_check(&big, &GM), OPR_INVALID);
    big.maxStamina = -1;
    CHECK_R(ops_check(&big, &GM), OPR_INVALID);
    op_free(&big);
    Op sp = { .type = OP_SPAWN };
    EntitySpec bs = op_spec_from_entity(hero);
    bs.maxStamina = SAVEFMT_MAX_HP + 1;
    da_push(&sp.specs, bs);
    CHECK_R(ops_check(&sp, &GM), OPR_INVALID);
    op_free(&sp);

    /* copies keep stamina */
    EntitySpec s = op_spec_from_entity(orc);
    CHECK(s.stamina == 5 && s.maxStamina == 5);

    op_free(&ms); op_free(&spend); op_free(&both); op_free(&rec); op_free(&set);
}

extern int stub_file_requests, stub_requests, stub_request_max_health, stub_request_attr[ATTR_COUNT], stub_pending;
extern ActionKind stub_file_kind;
extern char stub_request_name[CHAR_NAME_MAX];
extern Hex stub_request_tile;
extern int stub_request_pic_w;
extern bool stub_request_fail;
extern const uint8_t *stub_tex_pixels;
extern int stub_tex_w, stub_tex_h;

static Entity *last_entity(void) { return app.entities.items[app.entities.count - 1]; }

/* a draft named name with picture t (and no request copy of it) on the summary */
static void cc_to_summary(const Hex *tile, const char *name, Texture *t) {
    cc_start(tile);
    cc_set_name(name);
    cc_next();
    cc_next();
    cc_next();
    cc_set_picture(t, (Image){ 0 });
    cc_next();
}

static void test_char_create(void) {
    reset_table();
    stub_client = false;
    const CharCreate *c = cc_state();
    CHECK(!c->active);
    const char *why = NULL;

    cc_start(NULL);
    CHECK(c->active && c->step == CC_NAME && c->size == SIZE_NORMAL && !c->hasTile && !c->placing);
    CHECK(!cc_can_next(&why) && why && !strcmp(why, "Give the character a name"));
    cc_next();
    CHECK(c->step == CC_NAME); /* blocked */
    cc_set_name("Mao");
    CHECK(cc_can_next(&why));
    cc_next();
    CHECK(c->step == CC_SIZE);
    cc_set_size(SIZE_SMALL);
    cc_set_size(9); /* not a size: ignored */
    CHECK(c->size == SIZE_SMALL);
    cc_next();
    CHECK(c->step == CC_ATTRS);
    for (int i = 0; i < 6; i++) cc_step_attr(ATTR_STR, 1);
    CHECK(c->attr[ATTR_STR] == ATTR_CREATE_MAX);
    for (int i = 0; i < 6; i++) cc_step_attr(ATTR_AGI, -1);
    CHECK(c->attr[ATTR_AGI] == ATTR_CREATE_MIN);
    cc_step_attr(ATTR_AGI, 3);
    CHECK(c->attr[ATTR_AGI] == 1);
    cc_back();
    CHECK(c->step == CC_SIZE && c->size == SIZE_SMALL && c->attr[ATTR_STR] == 3); /* Back keeps everything */
    cc_next();
    cc_next();
    CHECK(c->step == CC_PICTURE);
    CHECK(!cc_can_next(&why) && !strcmp(why, "Choose a picture first"));
    int files = stub_file_requests;
    cc_choose_picture();
    CHECK(stub_file_requests == files + 1 && stub_file_kind == ACTION_CREATE_PICTURE);
    int refs = stub_refs(TEX_A);
    cc_set_picture(TEX_A, (Image){ 0 });
    CHECK(stub_refs(TEX_A) == refs + 1 && c->picture == TEX_A);
    cc_next();
    CHECK(c->step == CC_SUMMARY);
    cc_next();
    CHECK(c->placing && strstr(stub_last_log, "Click a tile to place Mao (Esc: back)"));

    /* no room: nothing happens but the log line */
    add_wall((Hex){ 3, 3 });
    int before = app.entities.count;
    CHECK(cc_place((Hex){ 3, 3 }) && app.entities.count == before && c->placing);
    CHECK(strstr(stub_last_log, "No room on that tile"));
    cc_back(); /* Esc: back to the summary */
    CHECK(c->active && !c->placing && c->step == CC_SUMMARY);
    cc_next();
    CHECK(cc_place((Hex){ 5, 5 }));
    CHECK(!c->active && app.entities.count == before + 1);
    Entity *e = last_entity();
    CHECK(!strcmp(e->name, "Mao") && e->size == SIZE_SMALL && e->attr[ATTR_STR] == 3 && e->attr[ATTR_AGI] == 1);
    CHECK(e->maxHealth == 21 && e->health == 21 && e->maxStamina == 9 && e->stamina == 9 && e->speed == 4);
    CHECK(e->initiative == 0 && !e->owner[0] && hex_eq(e->tile, (Hex){ 5, 5 }));
    CHECK(stub_refs(TEX_A) == refs + 1); /* the draft let go of its reference, the character holds one */

    /* a tile chosen beforehand (the tile menu): Create on the summary, no placing */
    cc_start(&(Hex){ 7, 7 });
    cc_set_name("Orc");
    cc_next();
    cc_next();
    cc_next();
    cc_set_picture(TEX_B, (Image){ 0 });
    cc_next();
    CHECK(c->step == CC_SUMMARY && c->hasTile);
    cc_next();
    CHECK(!c->active && !c->placing && !strcmp(last_entity()->name, "Orc") && hex_eq(last_entity()->tile, (Hex){ 7, 7 }));

    /* choosing a move's tile ends when creation starts, and when placing starts: it would take the click */
    gh->testMode = true;
    Entity *walker = add_character((Hex){ 12, 12 }, 3, "");
    CHECK(move_ui_start(walker->id, MOVE_WALK) && move_ui_active());
    cc_start(NULL);
    CHECK(!move_ui_active());
    cc_set_name("Pip");
    cc_next();
    cc_next();
    cc_next();
    cc_set_picture(TEX_B, (Image){ 0 });
    cc_next();
    CHECK(move_ui_start(walker->id, MOVE_WALK) && move_ui_active()); /* chosen from the menu during the steps */
    cc_next();
    CHECK(c->placing && !move_ui_active());
    cc_cancel();
    gh->testMode = false;

    /* Cancel throws the draft away */
    cc_start(NULL);
    cc_set_name("Gone");
    cc_next();
    int count = app.entities.count;
    cc_cancel();
    CHECK(!c->active && c->name[0] == '\0' && app.entities.count == count);
    CHECK(strstr(stub_last_log, "Character creation cancelled"));

    /* a player asks the GM instead */
    stub_client = true;
    cc_start(NULL);
    cc_set_name("Kiri");
    cc_next();
    cc_next();
    cc_step_attr(ATTR_COG, 1);
    cc_next();
    Image small = { .w = 2, .h = 2, .px = calloc(16, 1) };
    cc_set_picture(TEX_A, small); /* the draft owns small now */
    cc_next();
    cc_next();
    int asks = stub_requests;
    count = app.entities.count;
    CHECK(cc_place((Hex){ 9, 9 }));
    CHECK(stub_requests == asks + 1 && !strcmp(stub_request_name, "Kiri") && stub_request_max_health == 12);
    CHECK(stub_request_attr[ATTR_COG] == 1 && hex_eq(stub_request_tile, (Hex){ 9, 9 }) && app.entities.count == count);
    CHECK(!c->active);

    /* the picture was chosen offline (no request copy): it is made from the texture's pixels when asking; a request
     * that is not sent keeps the draft and the placing, so the player can try again */
    uint8_t px[4 * 4 * 4] = { 0 };
    stub_tex_pixels = px;
    stub_tex_w = stub_tex_h = 4;
    cc_to_summary(NULL, "Kiri", TEX_A);
    cc_next();
    CHECK(c->placing && !c->small.px);
    stub_request_fail = true;
    asks = stub_requests;
    CHECK(cc_place((Hex){ 9, 9 }));
    CHECK(stub_requests == asks + 1 && stub_request_pic_w == 4 && strstr(stub_last_log, "Could not send that"));
    CHECK(c->active && c->placing && !strcmp(c->name, "Kiri") && c->picture == TEX_A);
    stub_request_fail = false;
    CHECK(cc_place((Hex){ 9, 9 }) && stub_requests == asks + 2 && !c->active);
    /* from the tile menu: a failed Create stays on the summary */
    cc_to_summary(&(Hex){ 7, 8 }, "Kiri", TEX_A);
    stub_request_fail = true;
    cc_next();
    CHECK(c->active && !c->placing && c->step == CC_SUMMARY);
    stub_request_fail = false;
    cc_next();
    CHECK(!c->active && hex_eq(stub_request_tile, (Hex){ 7, 8 }));
    /* no pixels to make the copy from: nothing is sent, the draft stays */
    stub_tex_pixels = NULL;
    cc_to_summary(NULL, "Kiri", TEX_A);
    cc_next();
    asks = stub_requests;
    CHECK(cc_place((Hex){ 9, 9 }) && stub_requests == asks && strstr(stub_last_log, "Could not encode the picture"));
    CHECK(c->active && c->placing);
    cc_cancel();

    /* the GM's Create from the tile menu, refused (a tile past the map's limit): the draft stays on the summary */
    stub_client = false;
    count = app.entities.count;
    cc_to_summary(&(Hex){ SAVEFMT_MAX_COORD + 1, 0 }, "Far", TEX_A);
    cc_next();
    CHECK(c->active && c->step == CC_SUMMARY && app.entities.count == count && c->picture == TEX_A);
    cc_cancel();

    /* shutting down lets go of the draft's picture without a log line */
    refs = stub_refs(TEX_B);
    cc_to_summary(NULL, "Last", TEX_B);
    CHECK(stub_refs(TEX_B) == refs + 1);
    int logs = stub_log_count;
    cc_shutdown();
    CHECK(!c->active && stub_refs(TEX_B) == refs && stub_log_count == logs);
    reset_table();
}

static void test_party_ops(void) {
    reset_table();
    Entity *hero = add_character((Hex){ 0, 0 }, 3, "Alice");
    Entity *orc = add_character((Hex){ 0, 2 }, 3, "");
    Entity *wall = add_wall((Hex){ 4, 4 });
    OpAuthor alice = player("Alice");

    Op pt = { .type = OP_SET_PARTY };
    snprintf(pt.party, sizeof(pt.party), "Heroes");
    da_push(&pt.ids, hero->id);
    da_push(&pt.ids, orc->id);
    da_push(&pt.ids, wall->id);
    CHECK_R(ops_check(&pt, &GM), OPR_OK);
    CHECK_R(ops_check(&pt, &alice), OPR_GM_ONLY); /* players can't, not even for their own characters */
    stub_last_log[0] = '\0';
    ops_apply(&pt);
    CHECK(!strcmp(hero->party, "Heroes") && !strcmp(orc->party, "Heroes") && wall->party[0] == '\0');
    CHECK(strstr(stub_last_log, ": party Heroes"));

    /* "" leaves the party; someone else's change logs nothing here */
    Op leave = { .type = OP_SET_PARTY, .remote = true };
    da_push(&leave.ids, orc->id);
    CHECK_R(ops_check(&leave, &GM), OPR_OK);
    stub_last_log[0] = '\0';
    ops_apply(&leave);
    CHECK(orc->party[0] == '\0' && stub_last_log[0] == '\0');
    leave.remote = false;
    ops_apply(&leave);
    CHECK(strstr(stub_last_log, ": no party"));

    /* bad names are refused */
    Op bad = { .type = OP_SET_PARTY };
    snprintf(bad.party, sizeof(bad.party), "tab\there");
    da_push(&bad.ids, hero->id);
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);

    /* parties travel with spawned copies (paste); walls can't have one */
    Op sp = { .type = OP_SPAWN };
    EntitySpec s = op_spec_from_entity(hero);
    CHECK(!strcmp(s.party, "Heroes"));
    da_push(&sp.specs, s);
    CHECK_R(ops_check(&sp, &GM), OPR_OK);
    ops_apply(&sp);
    Entity *copy = entity_by_id(sp.ids.items[0]);
    CHECK(copy && !strcmp(copy->party, "Heroes"));
    EntitySpec w = op_spec_from_entity(wall);
    snprintf(w.party, sizeof(w.party), "Heroes");
    Op wsp = { .type = OP_SPAWN };
    da_push(&wsp.specs, w);
    CHECK_R(ops_check(&wsp, &GM), OPR_INVALID);

    op_free(&pt);
    op_free(&leave);
    op_free(&bad);
    op_free(&sp);
    op_free(&wsp);
    reset_table();
}

static bool near(float a, float b, float eps) { return fabsf(a - b) <= eps; }

static void test_bar_anim(void) {
    BarAnim a;
    bar_anim_reset(&a, 0.8f);
    CHECK(!bar_anim_step(&a, 0.8f, 0.1f) && a.shown == 0.8f && a.trail == 0.8f); /* at rest */

    /* a loss: fast ease-out, the trail holds 0.3 s, then everything stops */
    float t = 0;
    while (t < 0.25f - 1e-4f) { bar_anim_step(&a, 0.4f, 1.0f / 60); t += 1.0f / 60; }
    float done = (0.8f - a.shown) / 0.4f;
    CHECK(done > 0.9f && done < 0.99f);
    CHECK(a.trail == 0.8f);
    while (t < 0.29f) { bar_anim_step(&a, 0.4f, 1.0f / 60); t += 1.0f / 60; }
    CHECK(a.trail == 0.8f);
    bar_anim_step(&a, 0.4f, 0.1f);
    CHECK(a.trail < 0.8f && a.trail > a.shown);
    bool moving = true;
    for (int i = 0; i < 60 && moving; i++) moving = bar_anim_step(&a, 0.4f, 1.0f / 60); /* 1 s more */
    CHECK(!moving && a.shown == 0.4f && a.trail == 0.4f);

    /* a gain: no trail */
    bool trail_ok = true;
    for (int i = 0; i < 40; i++) {
        bar_anim_step(&a, 0.9f, 1.0f / 60);
        trail_ok = trail_ok && a.trail == a.shown;
    }
    CHECK(trail_ok && a.shown == 0.9f);

    /* a new target mid-way continues from where the fill is */
    bar_anim_reset(&a, 1.0f);
    for (int i = 0; i < 6; i++) bar_anim_step(&a, 0.0f, 1.0f / 60);
    float mid = a.shown;
    bar_anim_step(&a, 1.0f, 1.0f / 60);
    CHECK(mid > 0.05f && mid < 0.95f && a.shown > mid && a.shown - mid < 0.2f);

    /* independent of the frame rate */
    BarAnim fast, slow;
    bar_anim_reset(&fast, 1.0f);
    bar_anim_reset(&slow, 1.0f);
    for (int i = 0; i < 60; i++) bar_anim_step(&fast, 0.0f, 1.0f / 60);
    for (int i = 0; i < 6; i++) bar_anim_step(&slow, 0.0f, 1.0f / 6);
    CHECK(near(fast.shown, slow.shown, 0.01f));

    /* spans */
    float sl, sh, ll, lh;
    a = (BarAnim){ .shown = 0.4f, .trail = 0.7f };
    bar_anim_spans(&a, &sl, &sh, &ll, &lh);
    CHECK(sl == 0 && sh == 0.4f && ll == 0.4f && lh == 0.7f);
    a = (BarAnim){ .shown = -0.75f, .trail = -0.25f };
    bar_anim_spans(&a, &sl, &sh, &ll, &lh);
    CHECK(sl == -0.25f && sh == 0 && ll == -0.75f && lh == -0.25f);
    a = (BarAnim){ .shown = -0.2f, .trail = 0.3f };
    bar_anim_spans(&a, &sl, &sh, &ll, &lh);
    CHECK(sl == sh && ll == -0.2f && lh == 0.3f);

    /* the fraction a bar shows */
    CHECK(bar_fraction(10, 20) == 0.5f && bar_fraction(-30, 20) == -1.0f && bar_fraction(5, 0) == 0.0f);
}

static void test_parties(void) {
    reset_table();
    stub_client = false;
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "alice"); /* the stub player is "alice" */
    Entity *kiri = add_character((Hex){ 0, 2 }, 3, "ben");
    Entity *brann = add_character((Hex){ 0, 4 }, 3, "");     /* an NPC */
    Entity *orc = add_character((Hex){ 0, 6 }, 3, "");
    Entity *zed = add_character((Hex){ 0, 8 }, 3, "carl");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(kiri->name, sizeof(kiri->name), "Kiri");
    snprintf(mao->party, sizeof(mao->party), "Heroes");
    snprintf(kiri->party, sizeof(kiri->party), "heroes"); /* names ignore case */
    snprintf(brann->party, sizeof(brann->party), "Heroes");
    snprintf(zed->party, sizeof(zed->party), "Villains");

    CHECK(party_shared(mao, kiri) && party_shared(mao, brann) && !party_shared(mao, zed) && !party_shared(mao, orc));
    CHECK(!party_shared(orc, orc)); /* no party is not a party */
    CHECK(party_visible(kiri, "alice") && party_visible(brann, "ALICE") && party_visible(mao, "alice"));
    CHECK(!party_visible(zed, "alice") && !party_visible(orc, "alice") && !party_visible(kiri, "nobody"));

    /* the HUD: players see their party; with nothing selected still their own character */
    stub_client = true;
    CHECK(hud_can_see(mao) && hud_can_see(kiri) && hud_can_see(brann));
    CHECK(!hud_can_see(zed) && !hud_can_see(orc));
    da_clear(&app.selectedEntities);
    int others;
    bool sel;
    CHECK(hud_pick_character(&others, &sel) == mao && !sel);
    da_push(&app.selectedEntities, brann->id);
    da_push(&app.selectedEntities, zed->id);
    CHECK(hud_pick_character(&others, &sel) == brann && sel && others == 0);
    da_clear(&app.selectedEntities);
    mao->party[0] = '\0'; /* she left: Kiri is hidden again */
    CHECK(!hud_can_see(kiri) && !hud_can_see(brann) && hud_can_see(mao));
    snprintf(mao->party, sizeof(mao->party), "Heroes");

    /* :party lists parties in creation order, spelled as on their oldest member */
    char want[160];
    int before = stub_log_count;
    party_log(NULL); /* the GM: both parties, Villains last */
    snprintf(want, sizeof(want), "Villains: Character #%u (carl)", zed->id);
    CHECK(stub_log_count == before + 2 && !strcmp(stub_last_log, want));
    before = stub_log_count;
    party_log("alice"); /* a player: only hers */
    CHECK(stub_log_count == before + 1);
    snprintf(want, sizeof(want), "Heroes: Mao (alice), Kiri (ben), Character #%u (NPC)", brann->id);
    CHECK(!strcmp(stub_last_log, want));
    party_log("dave");
    CHECK(!strcmp(stub_last_log, "None of your characters is in a party"));
    entities_delete_type(2);
    party_log(NULL);
    CHECK(!strcmp(stub_last_log, "No parties"));

    stub_client = false;
    reset_table();
}

static void test_party_list(void) {
    reset_table();
    Entity *a = add_character((Hex){ 0, 0 }, 3, "alice");
    Entity *b = add_character((Hex){ 0, 1 }, 3, "");
    Entity *c = add_character((Hex){ 0, 2 }, 3, "bob");
    snprintf(a->name, sizeof(a->name), "Mao");
    snprintf(a->party, sizeof(a->party), "Heroes");
    snprintf(b->party, sizeof(b->party), "heroes"); /* same party */
    snprintf(c->party, sizeof(c->party), "Villains");
    PartyInfo p[4];
    CHECK(party_list(NULL, p, 4) == 2);
    CHECK(!strcmp(p[0].name, "Heroes") && p[0].count == 2 && !strcmp(p[1].name, "Villains") && p[1].count == 1);
    char want[128];
    snprintf(want, sizeof(want), "Mao (alice), Character #%u (NPC)", b->id);
    CHECK(!strcmp(p[0].members, want));
    CHECK(party_list("alice", p, 4) == 1 && !strcmp(p[0].name, "Heroes"));
    CHECK(party_list("dave", p, 4) == 0);
    CHECK(party_list(NULL, p, 1) == 2 && !strcmp(p[0].name, "Heroes")); /* the count, even with less room */
    CHECK(party_list(NULL, NULL, 0) == 2);
    reset_table();
}

static void test_hud_icons(void) {
    CHECK(hud_icon("placeholder") == NULL); /* not loaded yet */
    hud_icons_init("resources");
    Texture *t = hud_icon("placeholder");
    CHECK(t != NULL && stub_refs(t) == 1);
    CHECK(hud_icon("nope") == NULL);
    hud_icons_free();
    CHECK(hud_icon("placeholder") == NULL && stub_refs(t) == 0);
}

typedef struct { float x, y, w, h; Color c; } StubFill;
extern StubFill stub_fill_ring[32];
extern int stub_fills;
static bool fill_seen(int since, float x, float w, Color c) {
    for (int i = since; i < stub_fills; i++) {
        StubFill *f = &stub_fill_ring[i % 32];
        if (near(f->x, x, 0.01f) && near(f->w, w, 0.01f) && f->c.r == c.r && f->c.g == c.g && f->c.b == c.b &&
            f->c.a == c.a) return true;
    }
    return false;
}

static void test_hud_widgets(void) {
    const HudTheme *t = &HUD_THEME;
    const HudComponent *hc = HUD_COMPONENTS[HUD_HOTBAR], *sc = HUD_COMPONENTS[HUD_SLIDER];
    const HudComponent *bc = HUD_COMPONENTS[HUD_BAR], *pc = HUD_COMPONENTS[HUD_PILL];
    HudElement hb = { .type = HUD_HOTBAR, .key = "hb", .slots = 10 };
    HudElement thin = { .type = HUD_BAR, .key = "b", .thin = true }, thick = { .type = HUD_BAR, .key = "c" };
    HudElement pill = { .type = HUD_PILL, .key = "p" };
    HudElement sl = { .type = HUD_SLIDER, .key = "s", .label = "Value" };

    /* sizes come from the tokens and scale linearly */
    float hw = 10 * t->slot + 9 * t->slotGap;
    CHECK(near(hc->min_width(&hb, 1), hw, 0.01f) && near(hc->min_width(&hb, 2), 2 * hw, 0.01f));
    CHECK(near(hc->height(&hb, 1), t->slot, 0.01f));
    CHECK(near(bc->height(&thin, 1), t->thinBarH, 0.01f) && near(bc->height(&thick, 1), t->barH, 0.01f));
    CHECK(near(pc->min_width(&pill, 1), t->pillW, 0.01f) && near(pc->height(&pill, 1), t->pillH, 0.01f));
    CHECK(near(sc->height(&sl, 1), fmaxf(t->sliderKnob, t->font + t->sliderTextPad), 0.01f));
    CHECK(bc->flex && sc->flex && !pc->flex && !hc->flex);
    CHECK(bc->mouse && !pc->mouse && sc->mouse && hc->mouse); /* a bar with a label is clickable (D2) */

    /* hotbar slots: geometry and hit-testing */
    HudRect r = { 100, 50, hw, t->slot };
    HudRect s3 = hud_slot_rect(r, 2, 1), s4 = hud_slot_rect(r, 3, 1);
    CHECK(near(s3.x, 100 + 2 * (t->slot + t->slotGap), 0.01f) && near(s3.w, t->slot, 0.01f));
    CHECK(hud_slot_at(&hb, r, s3.x + 1, s3.y + 1, 1) == 2);
    CHECK(hud_slot_at(&hb, r, s3.x + t->slot + 1, s3.y + 1, 1) == -1); /* in the gap */
    CHECK(hud_slot_at(&hb, r, 99, 60, 1) == -1);
    HudSlot ok = { HUD_SLOT_AVAILABLE, "placeholder", 0, 0 }, cd = ok, off = ok, empty = { 0 };
    cd.cooldown = 2;
    off.state = HUD_SLOT_UNAVAILABLE;
    CHECK(hud_slot_usable(&ok) && !hud_slot_usable(&cd) && !hud_slot_usable(&off) && !hud_slot_usable(&empty));

    /* hotbar mouse: press and release on the same usable slot uses it */
    HudValue hv = { .type = HUD_HOTBAR };
    hv.slots[2] = ok;
    hv.slots[3] = off;
    HudUiState ui = { .hover = -1, .press = -1, .hoverSub = -1, .pressSub = -1, .focus = -1, .editText = "" };
    HudEvent ev = { 0 };
    ui.press = 7;
    CHECK(!hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_DOWN, s3.x + 5, s3.y + 5 }, &ui, 7, 1, &ev));
    CHECK(ui.pressSub == 2);
    CHECK(hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_UP, s3.x + 6, s3.y + 6 }, &ui, 7, 1, &ev));
    CHECK(ev.type == HUD_EV_SLOT_USED && ev.slot == 2);
    hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_DOWN, s3.x + 5, s3.y + 5 }, &ui, 7, 1, &ev);
    CHECK(!hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_UP, s4.x + 5, s4.y + 5 }, &ui, 7, 1, &ev)); /* elsewhere */
    hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_DOWN, s4.x + 5, s4.y + 5 }, &ui, 7, 1, &ev);
    CHECK(!hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_UP, s4.x + 5, s4.y + 5 }, &ui, 7, 1, &ev)); /* unavailable */
    ui.press = -1;
    hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_MOVE, s4.x + 5, s4.y + 5 }, &ui, 7, 1, &ev);
    CHECK(ui.hoverSub == 3);
    ui.press = 7;
    hc->mouse(&hb, r, &hv, (HudMouse){ HUD_MOUSE_MOVE, s3.x + 5, s3.y + 5 }, &ui, 7, 1, &ev);
    CHECK(ui.hoverSub == 2); /* follows the pointer while pressed too */
    ui.press = -1;

    /* slider: follows the pointer within its range while pressed, one event per new value */
    HudRect sr = { 0, 0, sc->min_width(&sl, 1) + 100, sc->height(&sl, 1) };
    HudValue sv = { .type = HUD_SLIDER, .slider = { "Value", 50, 0, 100 } };
    ui.press = 3;
    CHECK(sc->mouse(&sl, sr, &sv, (HudMouse){ HUD_MOUSE_DOWN, sr.w + 50, 5 }, &ui, 3, 1, &ev));
    CHECK(ev.type == HUD_EV_SLIDER_CHANGED && ev.value == 100 && sv.slider.value == 100);
    CHECK(!sc->mouse(&sl, sr, &sv, (HudMouse){ HUD_MOUSE_MOVE, sr.w + 80, 5 }, &ui, 3, 1, &ev)); /* still 100 */
    CHECK(sc->mouse(&sl, sr, &sv, (HudMouse){ HUD_MOUSE_MOVE, -500, 5 }, &ui, 3, 1, &ev) && ev.value == 0);
    ui.press = -1;
    sv.slider.value = 50;
    CHECK(!sc->mouse(&sl, sr, &sv, (HudMouse){ HUD_MOUSE_DOWN, sr.x + 5, 5 }, &ui, 3, 1, &ev) && sv.slider.value == 50);
    CHECK(!sc->mouse(&sl, sr, &sv, (HudMouse){ HUD_MOUSE_MOVE, sr.w, 5 }, &ui, 3, 1, &ev)); /* only hovering */
    CHECK(!sc->mouse(&sl, sr, NULL, (HudMouse){ HUD_MOUSE_DOWN, sr.w, 5 }, &ui, 3, 1, &ev)); /* no value */

    /* tab width: padding, icon, text (stub: 0.5 em per byte), close button */
    HudTarget tg = { .shown = true, .name = "Mao" };
    float w0 = 3 * t->tabPad + t->tabIcon + 0.5f * t->font * 3;
    CHECK(near(hud_tab_width(&tg, 1), w0, 0.01f));
    tg.canClose = true;
    CHECK(near(hud_tab_width(&tg, 1), w0 + t->closeSize + t->tabPad, 0.01f));
    snprintf(tg.extra, sizeof(tg.extra), "+2"); /* "Mao +2": 3 more bytes */
    CHECK(near(hud_tab_width(&tg, 2), 2 * (w0 + t->closeSize + t->tabPad + 0.5f * t->font * 3), 0.01f));

    /* drawing runs with and without values (the stubs draw nothing) */
    HudValue bv = { .type = HUD_BAR };
    bv.bar = (HudBar){ .solidLo = -0.3f, .solidHi = 0, .lightLo = -0.3f, .lightHi = 0.2f, .nmarkers = 2,
                       .markers = { { 0.5f, HUD_MARK_LINE }, { -0.5f, HUD_MARK_TICK } }, .text = "-3/10" };
    HudElement two = { .type = HUD_BAR, .key = "hp", .two_sided = true };
    bc->draw(&two, r, &bv, &ui, 0, 1);
    bc->draw(&thick, r, &bv, &ui, 0, 1);
    bc->draw(&thin, r, NULL, &ui, 0, 1);
    HudValue pv = { .type = HUD_PILL, .pill = { "STR", "3" } };
    pc->draw(&pill, r, &pv, &ui, 1, 1);
    pc->draw(&pill, r, NULL, &ui, 1, 1);
    sc->draw(&sl, sr, &sv, &ui, 3, 1);
    sc->draw(&sl, sr, NULL, &ui, 3, 1);
    hc->draw(&hb, r, &hv, &ui, 7, 1);
    hc->draw(&hb, r, NULL, &ui, 7, 1);
    hud_draw_panel(r, 1);
    hud_draw_tab(r, r, &tg, &ui, 1);

    /* drawing maths: a two-sided bar's frame is the right half; the zone below 0 reaches left of it */
    HudRect br = { 100, 50, 400, 20 };
    HudValue lv = { .type = HUD_BAR };
    lv.bar.solidLo = -0.3f;
    int since = stub_fills;
    bc->draw(&two, br, &lv, &ui, 0, 1);
    CHECK(fill_seen(since, 240, 60, t->accent[HUD_ACCENT_RED]));
    since = stub_fills;
    bc->draw(&two, br, NULL, &ui, 0, 1);
    CHECK(!fill_seen(since, 240, 60, t->accent[HUD_ACCENT_RED]) && stub_fills > since);
}

static void test_hud_values(void) {
    char err[128];
    CHECK(hud_config_check(HUD_ROWS, HUD_NROWS, err, sizeof(err)) == 0);

    static const HudElement twice[] = { { .type = HUD_PILL, .key = "a" }, { .type = HUD_PILL, .key = "a" } };
    static const HudElement no_key[] = { { .type = HUD_PILL } };
    static const HudElement big_hotbar[] = { { .type = HUD_HOTBAR, .key = "h", .slots = 11 } };
    static const HudElement hotbar1[] = { { .type = HUD_HOTBAR, .key = "h1", .slots = 10 } };
    static const HudElement hotbar2[] = { { .type = HUD_HOTBAR, .key = "h2", .slots = 2 } };
    static const HudElement bad_type[] = { { .type = HUD_ELEMENT_COUNT, .key = "x" } };
    static const HudElement bad_accent[] = { { .type = HUD_PILL, .key = "x", .accent = HUD_ACCENT_COUNT } };
    static const HudElement other_a[] = { { .type = HUD_BAR, .key = "a" } };
    const HudRow r_twice[] = { { twice, 2 } }, r_no_key[] = { { no_key, 1 } }, r_big[] = { { big_hotbar, 1 } };
    const HudRow r_two_hotbars[] = { { hotbar1, 1 }, { hotbar2, 1 } }, r_bad_type[] = { { bad_type, 1 } };
    const HudRow r_empty_row[] = { { hotbar1, 0 } }, r_across[] = { { twice, 1 }, { other_a, 1 } };
    const HudRow r_bad_accent[] = { { bad_accent, 1 } };
    CHECK(hud_config_check(r_twice, 1, err, sizeof(err)) != 0 && strstr(err, "twice"));
    CHECK(hud_config_check(r_across, 2, err, sizeof(err)) != 0 && strstr(err, "twice")); /* across rows */
    CHECK(hud_config_check(r_no_key, 1, err, sizeof(err)) != 0);
    CHECK(hud_config_check(r_big, 1, err, sizeof(err)) != 0 && strstr(err, "slots"));
    CHECK(hud_config_check(r_two_hotbars, 2, err, sizeof(err)) != 0 && strstr(err, "hotbars"));
    CHECK(hud_config_check(r_bad_type, 1, err, sizeof(err)) != 0 && strstr(err, "type"));
    CHECK(hud_config_check(r_bad_accent, 1, err, sizeof(err)) != 0 && strstr(err, "accent"));
    CHECK(hud_config_check(r_empty_row, 1, err, sizeof(err)) != 0);
    CHECK(hud_config_check(HUD_ROWS, HUD_MAX_ROWS + 1, err, sizeof(err)) != 0 && strstr(err, "rows"));

    hud_begin_frame();
    CHECK(hud_value("hp") == NULL && !hud_target()->shown);
    HudBar b = { .solidHi = 0.5f, .text = "5/10" };
    hud_set_bar("hp", &b);
    hud_set_pill("pill.left", "STR", "3");
    hud_set_slider("value", "Value", 40, 0, 100);
    HudSlot sl = { HUD_SLOT_AVAILABLE, "placeholder", 2, 0 };
    hud_set_slot("hotbar", 4, &sl);
    hud_set_target("Mao", "+1", true);
    const HudValue *v = hud_value("hp");
    CHECK(v && v->type == HUD_BAR && v->bar.solidHi == 0.5f && !strcmp(v->bar.text, "5/10"));
    CHECK(!strcmp(hud_value("pill.left")->pill.label, "STR") && !strcmp(hud_value("pill.left")->pill.value, "3"));
    CHECK(hud_value("value")->slider.value == 40 && hud_value("value")->slider.max == 100);
    v = hud_value("hotbar");
    CHECK(v && v->type == HUD_HOTBAR && v->slots[4].count == 2 && v->slots[0].state == HUD_SLOT_EMPTY);
    HudSlot sl0 = sl;
    sl0.count = 0;
    hud_set_slot("hotbar", 0, &sl0);
    CHECK(hud_value("hotbar")->slots[4].count == 2 && hud_value("hotbar")->slots[0].state == HUD_SLOT_AVAILABLE);
    hud_set_slot("hotbar", 10, &sl); /* out of range: ignored */
    b.solidHi = 0.25f;
    hud_set_bar("hp", &b); /* replaces the earlier value */
    CHECK(hud_value("hp")->bar.solidHi == 0.25f);
    hud_set_pill("hp", "", "x"); /* another type under the same key replaces it too */
    CHECK(hud_value("hp")->type == HUD_PILL);
    const HudTarget *tg = hud_target();
    CHECK(tg->shown && !strcmp(tg->name, "Mao") && !strcmp(tg->extra, "+1") && tg->canClose);

    /* at most HUD_MAX_VALUES values (4 are there already) */
    for (int i = 0; i < HUD_MAX_VALUES; i++) {
        char k[16];
        snprintf(k, sizeof(k), "k%d", i);
        hud_set_pill(k, "", "x");
    }
    CHECK(hud_value("k0") != NULL && hud_value("k27") != NULL && hud_value("k28") == NULL);
    hud_begin_frame();
    CHECK(hud_value("pill.left") == NULL && hud_value("k0") == NULL && !hud_target()->shown);
}

static void test_hud_layout(void) {
    const HudTheme *t = &HUD_THEME;
    hud_use_config(NULL, 0);
    hud_set_visible(true);
    hud_begin_frame();
    HudScreen s = { 1000, 700, 700, 32, 1 };
    hud_set_screen(&s);
    HudRect panel, hb, hp, st, s3, tab, close;
    float pw = 10 * t->slot + 9 * t->slotGap + 2 * t->padding; /* the hotbar is the widest row */
    float ph = 2 * t->padding + t->barH + t->thinBarH + t->slot + 2 * t->rowGap;
    CHECK(hud_part_rect("panel", &panel));
    CHECK(near(panel.w, pw, 0.01f) && near(panel.h, ph, 0.01f) && near(panel.x, (1000 - pw) / 2, 0.01f));
    CHECK(near(panel.y + panel.h, 700 - t->margin, 0.01f));
    CHECK(hud_part_rect("hotbar", &hb) && near(hb.x, panel.x + t->padding, 0.01f));
    CHECK(near(hb.y + hb.h, panel.y + panel.h - t->padding, 0.01f));
    /* the HP bar takes the resources row's free width; the stamina bar the whole row */
    CHECK(hud_part_rect("hp", &hp) && near(hp.w, pw - 2 * t->padding - 2 * t->pillW - 2 * t->elemGap, 0.01f));
    CHECK(hud_part_rect("stamina", &st) && near(st.w, pw - 2 * t->padding, 0.01f));
    CHECK(near(hp.x + hp.w / 2, st.x + st.w / 2, 0.01f)); /* the 0 points line up */
    CHECK(hud_part_rect("hotbar.3", &s3) && near(s3.x, hb.x + 2 * (t->slot + t->slotGap), 0.01f));
    CHECK(!hud_part_rect("hotbar.11", &s3) && !hud_part_rect("hotbar.0", &s3) && !hud_part_rect("nope", &s3));
    CHECK(!hud_part_rect("tab", &tab)); /* no target */
    CHECK(hud_contains(panel.x + 1, panel.y + 1) && !hud_contains(panel.x - 1, panel.y + 1));

    /* the cache: same inputs, no new layout; a change recomputes */
    int n = hud_layout_count();
    CHECK(hud_part_rect("panel", &panel) && hud_layout_count() == n);
    s.bottom = 600; /* the console opened */
    hud_set_screen(&s);
    CHECK(hud_part_rect("panel", &panel) && hud_layout_count() == n + 1);
    CHECK(near(panel.y + panel.h, 600 - t->margin, 0.01f));

    /* the tab: centred above the panel, the close button at its right end */
    hud_set_target("Mao", "", true);
    CHECK(hud_part_rect("tab", &tab) && hud_layout_count() == n + 2);
    CHECK(near(tab.x + tab.w / 2, panel.x + panel.w / 2, 0.01f) && near(tab.y + tab.h, panel.y - t->tabGap, 0.01f));
    CHECK(near(tab.w, hud_tab_width(hud_target(), 1), 0.01f));
    CHECK(hud_part_rect("tab.close", &close) && near(close.x + close.w, tab.x + tab.w - t->tabPad, 0.01f));
    CHECK(hud_contains(tab.x + 1, tab.y + 1));
    hud_set_target("Mao", "", false);
    CHECK(hud_part_rect("tab", &tab) && !hud_part_rect("tab.close", &close));

    /* clear of the toolbox: centred it would start at 33, but toolbox + margin is 44 */
    s = (HudScreen){ 580, 700, 700, 32, 1 };
    hud_set_screen(&s);
    CHECK(hud_part_rect("panel", &panel) && near(panel.x, 32 + t->margin, 0.01f) && hud_layout_scale() == 1);
    /* narrow: shrinks to fit, but not below minScale */
    s.winW = 400;
    hud_set_screen(&s);
    float want = (400 - 32 - 2 * t->margin) / pw;
    CHECK(hud_part_rect("panel", &panel) && near(hud_layout_scale(), want, 0.001f));
    CHECK(near(panel.w, pw * want, 0.05f));
    s.winW = 200;
    hud_set_screen(&s);
    CHECK(hud_part_rect("panel", &panel) && near(hud_layout_scale(), t->minScale, 0.001f));
    /* the scale follows the screen (Ctrl + / -) */
    s = (HudScreen){ 2000, 1000, 1000, 32, 1.5f };
    hud_set_screen(&s);
    CHECK(hud_part_rect("panel", &panel) && near(panel.w, pw * 1.5f, 0.01f));
    /* hidden: no parts */
    hud_set_visible(false);
    CHECK(!hud_part_rect("panel", &panel) && !hud_contains(1000, 990));
    hud_set_visible(true);
    hud_begin_frame();
}

static HudEvent hud_events[32];
static int hud_nevents;
static void hud_record(const HudEvent *ev) {
    if (hud_nevents < 32) hud_events[hud_nevents] = *ev;
    hud_nevents++;
}

static void test_hud_tab_click(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    hud_select(NULL);
    hud_use_config(NULL, 0);
    hud_set_screen(&scr);
    hud_set_visible(true);
    hud_set_event_handler(hud_record);
    hud_begin_frame();
    hud_set_target("Mao", "", true);
    HudRect tab, close;
    CHECK(hud_part_rect("tab", &tab) && hud_part_rect("tab.close", &close));
    float x = tab.x + 4, y = tab.y + tab.h / 2; /* the name, not the ✕ */
    hud_nevents = 0;
    hud_mouse_down(x, y);
    hud_mouse_up(x, y);
    CHECK(hud_nevents == 1 && hud_events[0].type == HUD_EV_TARGET_CLICKED);
    hud_mouse_down(close.x + close.w / 2, close.y + close.h / 2);
    hud_mouse_up(close.x + close.w / 2, close.y + close.h / 2);
    CHECK(hud_nevents == 2 && hud_events[1].type == HUD_EV_TARGET_CLOSED);
    hud_set_event_handler(NULL);
}

static void test_bar_click(void) {
    static const HudElement bars[] = {
        { .type = HUD_BAR, .key = "hp", .accent = HUD_ACCENT_RED, .label = "Click: change HP" },
        { .type = HUD_BAR, .key = "plain", .accent = HUD_ACCENT_GREEN },
    };
    static const HudRow rows[] = { { &bars[0], 1 }, { &bars[1], 1 } };
    HudScreen scr = { 800, 600, 600, 32, 1 };
    hud_select(NULL);
    hud_use_config(rows, 2);
    hud_set_screen(&scr);
    hud_set_visible(true);
    hud_set_event_handler(hud_record);
    hud_begin_frame();
    HudBar b = { .solidHi = 1 };
    hud_set_bar("hp", &b);
    hud_set_bar("plain", &b);
    HudRect r;
    CHECK(hud_part_rect("hp", &r));
    hud_nevents = 0;
    hud_mouse_move(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(hud_tooltip() && !strcmp(hud_tooltip(), "Click: change HP"));
    hud_mouse_down(r.x + r.w / 2, r.y + r.h / 2);
    hud_mouse_up(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(hud_nevents == 1 && hud_events[0].type == HUD_EV_BUTTON && !strcmp(hud_events[0].key, "hp"));
    CHECK(hud_part_rect("plain", &r)); /* a bar without a label isn't clickable */
    hud_mouse_down(r.x + r.w / 2, r.y + r.h / 2);
    hud_mouse_up(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(hud_nevents == 1);
    hud_set_event_handler(NULL);
    hud_use_config(NULL, 0);
}

/* The game's config has no slider; the input tests add one ("value") above the hotbar, the last row. */
static void use_config_with_slider(void) {
    static const HudElement slider[] = {
        { .type = HUD_SLIDER, .key = "value", .accent = HUD_ACCENT_GOLD, .label = "Value" },
    };
    static HudRow rows[HUD_MAX_ROWS];
    int n = 0;
    for (int i = 0; i < HUD_NROWS - 1; i++) rows[n++] = HUD_ROWS[i];
    rows[n++] = (HudRow){ slider, 1 };
    rows[n++] = HUD_ROWS[HUD_NROWS - 1];
    hud_use_config(rows, n);
}

static void test_hud_input(void) {
    use_config_with_slider();
    hud_set_visible(true);
    hud_set_event_handler(hud_record);
    HudScreen s = { 1000, 700, 700, 32, 1 };
    hud_set_screen(&s);
    hud_begin_frame();
    HudSlot ok = { HUD_SLOT_AVAILABLE, "placeholder", 0, 0 }, off = { HUD_SLOT_UNAVAILABLE, "placeholder", 0, 0 };
    hud_set_slot("hotbar", 0, &ok);
    hud_set_slot("hotbar", 1, &off);
    hud_set_slider("value", "Value", 50, 0, 100);
    hud_set_target("Mao", "", true);
    HudRect panel, s1, s2, close, slider, pill;
    CHECK(hud_part_rect("panel", &panel) && hud_part_rect("hotbar.1", &s1) && hud_part_rect("hotbar.2", &s2));
    CHECK(hud_part_rect("tab.close", &close) && hud_part_rect("value", &slider) && hud_part_rect("pill.left", &pill));
    float ox = panel.x - 5, oy = panel.y - 50; /* outside the panel and left of the tab */
    hud_nevents = 0;

    /* a click on a usable slot uses it; the map never sees the click */
    CHECK(hud_mouse_down(s1.x + 5, s1.y + 5) && hud_mouse_up(s1.x + 5, s1.y + 5));
    CHECK(hud_nevents == 1 && hud_events[0].type == HUD_EV_SLOT_USED && hud_events[0].slot == 0);
    CHECK(!strcmp(hud_events[0].key, "hotbar"));
    /* an unavailable slot and a pill take the click without an event */
    CHECK(hud_mouse_down(s2.x + 5, s2.y + 5) && hud_mouse_up(s2.x + 5, s2.y + 5) && hud_nevents == 1);
    CHECK(hud_mouse_down(pill.x + 5, pill.y + 5) && hud_mouse_up(pill.x + 5, pill.y + 5) && hud_nevents == 1);
    /* outside: not taken */
    CHECK(!hud_mouse_down(ox, oy) && !hud_mouse_up(ox, oy) && !hud_mouse_move(ox, oy));
    /* hovering over the HUD is not a drag: the map keeps getting the motion */
    CHECK(!hud_mouse_move(s1.x + 5, s1.y + 5));

    /* the slider follows a drag, also outside the HUD, until the button is released */
    CHECK(hud_mouse_down(slider.x + slider.w - 1, slider.y + slider.h / 2));
    CHECK(hud_nevents == 2 && hud_events[1].type == HUD_EV_SLIDER_CHANGED && hud_events[1].value == 100);
    CHECK(!strcmp(hud_events[1].key, "value") && hud_value("value")->slider.value == 100);
    CHECK(hud_mouse_move(0, 0) && hud_nevents == 3 && hud_events[2].value == 0);
    CHECK(hud_mouse_up(0, 0) && !hud_mouse_move(0, 0) && hud_nevents == 3);

    /* the tab's close button; pressing it and releasing elsewhere does nothing */
    CHECK(hud_mouse_down(close.x + 2, close.y + 2) && hud_mouse_up(close.x + 2, close.y + 2));
    CHECK(hud_nevents == 4 && hud_events[3].type == HUD_EV_TARGET_CLOSED && hud_events[3].key == NULL);
    CHECK(hud_mouse_down(close.x + 2, close.y + 2) && hud_mouse_up(ox, oy) && hud_nevents == 4);

    /* number keys: only usable slots that exist */
    CHECK(hud_key(0) && hud_nevents == 5 && hud_events[4].slot == 0);
    CHECK(!hud_key(1) && !hud_key(2) && !hud_key(10) && !hud_key(-1) && hud_nevents == 5);

    /* hidden: nothing is taken */
    hud_set_visible(false);
    CHECK(!hud_mouse_down(s1.x + 5, s1.y + 5) && !hud_mouse_up(s1.x + 5, s1.y + 5) && !hud_key(0));
    CHECK(hud_nevents == 5);
    hud_set_visible(true);
    hud_mouse_move(s1.x + 5, s1.y + 5); /* hover, then draw with the stubs */
    hud_draw();
    hud_set_event_handler(NULL);
    hud_begin_frame();
}

static void test_hud_review(void) {
    const HudTheme *t = &HUD_THEME;
    use_config_with_slider();
    hud_set_visible(true);
    hud_set_event_handler(hud_record);
    HudScreen sc = { 1000, 700, 700, 32, 1 };
    hud_set_screen(&sc);
    hud_begin_frame();
    HudSlot ok = { HUD_SLOT_AVAILABLE, "placeholder", 0, 0 };
    hud_set_slot("hotbar", 0, &ok);
    hud_set_slider("value", "Value", 50, 0, 100);
    hud_set_target("Mao", "", true);
    HudRect panel, slider, close, tab, r;
    CHECK(hud_part_rect("panel", &panel) && hud_part_rect("value", &slider) && hud_part_rect("tab.close", &close));
    CHECK(hud_part_rect("tab", &tab));
    hud_nevents = 0;

    /* 1: a press on the slider label, then motion: no jump */
    CHECK(hud_mouse_down(slider.x + 3, slider.y + slider.h / 2));
    CHECK(hud_mouse_move(slider.x + slider.w - 1, slider.y + slider.h / 2));
    CHECK(hud_mouse_up(slider.x + slider.w - 1, slider.y + slider.h / 2));
    CHECK(hud_nevents == 0 && hud_value("value")->slider.value == 50);

    /* 2: a lost mouse-up does not capture the next press */
    CHECK(hud_mouse_down(panel.x + 1, panel.y + 1));
    CHECK(!hud_mouse_down(panel.x - 5, panel.y - 80) && !hud_mouse_move(panel.x - 5, panel.y - 80) &&
          !hud_mouse_up(panel.x - 5, panel.y - 80));
    CHECK(hud_mouse_down(tab.x + 1, tab.y + 1) && hud_mouse_up(close.x + 2, close.y + 2) && hud_nevents == 0);
    hud_cancel_press();
    CHECK(!hud_mouse_up(0, 0));

    /* press on the tab, release over the panel: nothing */
    CHECK(hud_mouse_down(close.x + 2, close.y + 2) && hud_mouse_up(panel.x + 1, panel.y + 1) && hud_nevents == 0);

    /* 4: the close button's pressed look follows the pointer */
    CHECK(hud_mouse_down(close.x + 2, close.y + 2));
    CHECK(hud_mouse_move(0, 0) && hud_mouse_up(0, 0));

    /* 6: slot part names are strict */
    CHECK(!hud_part_rect("hotbar.+3", &r) && !hud_part_rect("hotbar. 3", &r) && !hud_part_rect("hotbar.03", &r));
    CHECK(hud_part_rect("hotbar.10", &r));

    /* 8: NULL texts */
    hud_set_pill("pill.left", NULL, NULL);
    hud_set_slider("value", NULL, 1, 0, 2);
    hud_set_target(NULL, NULL, false);
    CHECK(hud_value("pill.left")->pill.label[0] == 0 && hud_target()->shown);

    /* 9: a long name in a narrow window keeps the tab right of the toolbox */
    hud_begin_frame();
    char longname[HUD_TEXT_MAX];
    memset(longname, 'W', sizeof(longname) - 1);
    longname[sizeof(longname) - 1] = 0;
    hud_set_target(longname, "", true);
    sc = (HudScreen){ 300, 700, 700, 32, 1 };
    hud_set_screen(&sc);
    CHECK(hud_part_rect("tab", &tab) && tab.x >= 32 + t->margin - 0.01f);
    sc = (HudScreen){ 1000, 700, 700, 32, 1 };
    hud_set_screen(&sc);

    /* 11: per-frame cycle keeps the layout */
    hud_begin_frame();
    hud_set_target("Mao", "", true);
    CHECK(hud_part_rect("panel", &panel));
    int n = hud_layout_count();
    hud_begin_frame();
    hud_set_target("Mao", "", true);
    CHECK(hud_part_rect("panel", &panel) && hud_layout_count() == n);

    /* 3 and 7: an invalid config leaves the HUD without rows */
    static const HudElement two[] = { { .type = HUD_HOTBAR, .key = "a", .slots = 2 },
                                      { .type = HUD_HOTBAR, .key = "b", .slots = 2 } };
    static const HudRow bad[] = { { two, 2 } };
    hud_use_config(bad, 1);
    CHECK(!hud_part_rect("panel", &r) && !hud_mouse_down(500, 600) && !hud_contains(500, 600) && !hud_key(0));
    hud_draw();
    hud_use_config(NULL, 0);
    CHECK(hud_part_rect("panel", &r));
    char err[160];
    static const HudElement res1[] = { { .type = HUD_PILL, .key = "tab" } };
    static const HudElement res2[] = { { .type = HUD_HOTBAR, .key = "bar", .slots = 3 }, { .type = HUD_PILL, .key = "bar.2" } };
    static const HudElement res3[] = { { .type = HUD_HOTBAR, .key = "bar", .slots = 3 }, { .type = HUD_PILL, .key = "bar.x" } };
    HudRow r1 = { res1, 1 }, r2 = { res2, 2 }, r3 = { res3, 2 };
    CHECK(hud_config_check(&r1, 1, err, sizeof(err)) == -1 && strstr(err, "reserved"));
    CHECK(hud_config_check(&r2, 1, err, sizeof(err)) == -1 && strstr(err, "reserved"));
    CHECK(hud_config_check(&r3, 1, err, sizeof(err)) == 0);

    /* 11: a row without flex elements is centred; two flex elements share the free width */
    static const HudElement lone[] = { { .type = HUD_PILL, .key = "p" } };
    static const HudElement flex2[] = { { .type = HUD_SLIDER, .key = "s1" }, { .type = HUD_SLIDER, .key = "s2" } };
    static const HudElement hb[] = { { .type = HUD_HOTBAR, .key = "hb", .slots = 6 } };
    static const HudRow cfg2[] = { { lone, 1 }, { flex2, 2 }, { hb, 1 } };
    hud_use_config(cfg2, 3);
    HudRect p, a, b, h;
    CHECK(hud_part_rect("panel", &p) && hud_part_rect("p", &a) && hud_part_rect("s1", &a) && hud_part_rect("s2", &b));
    CHECK(near(a.w, b.w, 0.01f) && near(a.w + b.w + t->elemGap, p.w - 2 * t->padding, 0.01f));
    CHECK(hud_part_rect("p", &a) && near(a.x + a.w / 2, p.x + p.w / 2, 0.01f) && a.w < p.w - 2 * t->padding);
    CHECK(hud_part_rect("hb", &h) && near(h.x + h.w / 2, p.x + p.w / 2, 0.01f));
    hud_use_config(NULL, 0);
    hud_set_event_handler(NULL);
    hud_begin_frame();
}

static const HudElement CTRL_A[] = {
    { .type = HUD_TEXTFIELD, .key = "name", .accent = HUD_ACCENT_GOLD, .label = "Name", .width = 200, .max_len = 6 },
    { .type = HUD_BUTTON, .key = "ok", .accent = HUD_ACCENT_GREEN, .label = "OK", .width = 60 },
};
static const HudElement CTRL_B[] = {
    { .type = HUD_STEPPER, .key = "str", .accent = HUD_ACCENT_RED, .width = 120 },
    { .type = HUD_CHOICE, .key = "size", .accent = HUD_ACCENT_BLUE, .width = 210 },
};
static const HudElement CTRL_C[] = {
    { .type = HUD_IMAGE, .key = "pic", .width = 44 },
    { .type = HUD_LABEL, .key = "line", .width = 100 },
    { .type = HUD_TEXTFIELD, .key = "note", .width = 40 }, /* narrow: a long text scrolls */
};
static const HudRow CTRL_ROWS[] = { { CTRL_A, 2 }, { CTRL_B, 2 }, { CTRL_C, 3 } };

static void click_part(const char *part) {
    HudRect r;
    CHECK(hud_part_rect(part, &r));
    float x = r.x + r.w / 2, y = r.y + r.h / 2;
    hud_mouse_move(x, y);
    hud_mouse_down(x, y);
    hud_mouse_up(x, y);
}

static void test_hud_controls(void) {
    char err[160];
    CHECK(hud_config_check(CTRL_ROWS, 3, err, sizeof(err)) == 0);
    static const HudElement NOWIDTH[] = { { .type = HUD_BUTTON, .key = "b" } };
    static const HudRow BAD[] = { { NOWIDTH, 1 } };
    CHECK(hud_config_check(BAD, 1, err, sizeof(err)) == -1 && strstr(err, "width"));
    static const HudElement LONG[] = { { .type = HUD_TEXTFIELD, .key = "t", .width = 50, .max_len = HUD_FIELD_MAX } };
    static const HudRow BAD2[] = { { LONG, 1 } };
    CHECK(hud_config_check(BAD2, 1, err, sizeof(err)) == -1);

    HudScreen scr = { 1000, 700, 700, 0, 1 };
    hud_set_screen(&scr);
    hud_use_config(CTRL_ROWS, 3);
    hud_set_visible(true);
    hud_set_event_handler(hud_record);
    hud_nevents = 0;
    hud_begin_frame();
    hud_set_textfield("name", "Ab");
    hud_set_button("ok", "OK", false, "Give a name");
    hud_set_stepper("str", "STR", 3, -2, 3);
    static const char *const OPTS[] = { "A", "B", "C" }, *const HINTS[] = { "a hint", "b hint", "c hint" };
    hud_set_choice("size", OPTS, HINTS, 3, 1);
    hud_set_label("line", "hello");

    /* a disabled button sends nothing */
    click_part("ok");
    CHECK(hud_nevents == 0);
    /* the field: a click focuses it with the published text; typing and editing send the new text */
    click_part("name");
    CHECK(hud_focused());
    CHECK(hud_text_input("c") && hud_nevents == 1 && hud_events[0].type == HUD_EV_TEXT && !strcmp(hud_events[0].key, "name"));
    CHECK(!strcmp(hud_events[0].text, "Abc"));
    CHECK(hud_text_key(HUD_EDIT_HOME) && hud_text_key(HUD_EDIT_DELETE) && !strcmp(hud_events[hud_nevents - 1].text, "bc"));
    CHECK(hud_text_key(HUD_EDIT_END) && hud_text_key(HUD_EDIT_BACKSPACE) && !strcmp(hud_events[hud_nevents - 1].text, "b"));
    CHECK(hud_text_input("\xc3\xa4") && hud_text_key(HUD_EDIT_BACKSPACE) && !strcmp(hud_events[hud_nevents - 1].text, "b"));
    int n = hud_nevents;
    CHECK(hud_text_input("123456") && hud_nevents == n); /* over max_len (6): ignored, still used */
    CHECK(hud_text_key(HUD_EDIT_ENTER) && hud_events[hud_nevents - 1].type == HUD_EV_SUBMIT);
    CHECK(hud_text_key(HUD_EDIT_ESCAPE) && !hud_focused());
    CHECK(!hud_text_input("x") && !hud_text_key(HUD_EDIT_LEFT)); /* not focused: not used */
    CHECK(hud_focus("name") && hud_focused() && !hud_focus("ok"));
    hud_mouse_down(5, 5); /* outside the HUD: blurs */
    hud_mouse_up(5, 5);
    CHECK(!hud_focused());

    /* stepper: + at the maximum does nothing, - sends -1 */
    n = hud_nevents;
    click_part("str.plus");
    CHECK(hud_nevents == n);
    click_part("str.minus");
    CHECK(hud_nevents == n + 1 && hud_events[n].type == HUD_EV_STEP && hud_events[n].value == -1);

    /* choice: a click on another option sends its index */
    HudRect c;
    CHECK(hud_part_rect("size", &c));
    float x = c.x + c.w * 5 / 6, y = c.y + c.h / 2; /* the third option */
    hud_mouse_move(x, y);
    hud_mouse_down(x, y);
    hud_mouse_up(x, y);
    CHECK(hud_events[hud_nevents - 1].type == HUD_EV_CHOICE && hud_events[hud_nevents - 1].value == 2);
    hud_mouse_move(x, y);
    CHECK(hud_tooltip() && !strcmp(hud_tooltip(), "c hint"));

    /* an enabled button sends HUD_EV_BUTTON; a disabled one's tooltip is its reason */
    HudRect ok;
    CHECK(hud_part_rect("ok", &ok));
    hud_mouse_move(ok.x + 2, ok.y + 2);
    CHECK(hud_tooltip() && !strcmp(hud_tooltip(), "Give a name"));
    hud_begin_frame();
    hud_set_button("ok", "OK", true, NULL);
    n = hud_nevents;
    click_part("ok");
    CHECK(hud_nevents == n + 1 && hud_events[n].type == HUD_EV_BUTTON && !strcmp(hud_events[n].key, "ok"));

    /* the caret moves over a whole multi-byte character; text up to exactly max_len fits */
    hud_set_textfield("name", "a\xc3\xa4" "b");
    CHECK(hud_focus("name") && !hud_text_input(NULL));
    CHECK(hud_text_key(HUD_EDIT_LEFT) && hud_text_key(HUD_EDIT_LEFT) && hud_text_input("x"));
    CHECK(!strcmp(hud_events[hud_nevents - 1].text, "ax\xc3\xa4" "b"));
    CHECK(hud_text_key(HUD_EDIT_RIGHT) && hud_text_input("y")); /* 6 bytes: max_len */
    CHECK(!strcmp(hud_events[hud_nevents - 1].text, "ax\xc3\xa4y" "b"));
    n = hud_nevents;
    CHECK(hud_text_input("z") && hud_nevents == n);
    int clips = stub_clip_sets;
    hud_draw(); /* a focused field: text and caret, clipped */
    CHECK(stub_clip_sets > clips && !stub_clip_on);
    /* a press on the focused field keeps the edited text */
    click_part("name");
    CHECK(hud_focused() && hud_text_key(HUD_EDIT_END) && hud_text_key(HUD_EDIT_BACKSPACE));
    CHECK(!strcmp(hud_events[hud_nevents - 1].text, "ax\xc3\xa4y"));
    /* a long text in a narrow field: drawn with the caret at the end and at the start */
    hud_set_textfield("note", "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW");
    CHECK(hud_focus("note"));
    hud_draw();
    CHECK(hud_text_key(HUD_EDIT_HOME));
    hud_draw();
    CHECK(!stub_clip_on);
    /* a new config or hiding the HUD drops the focus */
    hud_use_config(CTRL_ROWS, 3);
    CHECK(!hud_focused() && hud_focus("name"));
    hud_set_visible(false);
    hud_set_visible(true);
    CHECK(!hud_focused());

    /* a label is clipped only when its text is wider than the element */
    clips = stub_clip_sets;
    hud_draw(); /* the text field clips; the short label does not */
    int short_clips = stub_clip_sets - clips;
    char longline[HUD_LABEL_MAX];
    memset(longline, 'W', sizeof(longline) - 1);
    longline[sizeof(longline) - 1] = '\0';
    hud_set_label("line", longline);
    clips = stub_clip_sets;
    hud_draw();
    CHECK(stub_clip_sets - clips == short_clips + 1 && !stub_clip_on);

    hud_draw(); /* every component draws with and without values */
    hud_begin_frame();
    hud_draw();
    hud_set_event_handler(NULL);
    hud_use_config(NULL, 0);
}

static void test_hud_plus(void) {
    HudScreen scr = { 1000, 700, 700, 0, 1 };
    hud_set_screen(&scr);
    hud_use_config(NULL, 0);
    hud_set_visible(true);
    hud_set_event_handler(hud_record);
    hud_nevents = 0;
    hud_begin_frame();
    HudRect plus, panel;
    CHECK(!hud_part_rect("plus", &plus)); /* not published this frame */
    hud_set_plus(true);
    CHECK(hud_part_rect("plus", &plus) && hud_part_rect("panel", &panel));
    CHECK(plus.x + plus.w < panel.x && near(plus.y + plus.h, panel.y + panel.h, 0.01f)); /* bottom left of the bar */
    CHECK(hud_contains(plus.x + 2, plus.y + 2));
    click_part("plus");
    CHECK(hud_nevents == 1 && hud_events[0].type == HUD_EV_PLUS);
    /* a press on "+" released elsewhere does nothing */
    hud_mouse_down(plus.x + 2, plus.y + 2);
    hud_mouse_up(5, 5);
    CHECK(hud_nevents == 1);
    /* the tab's tooltip */
    hud_set_target("Mao", "", false);
    hud_set_target_tip("COG 1 \xc2\xb7 SPI 0");
    HudRect tab;
    CHECK(hud_part_rect("tab", &tab));
    hud_mouse_move(tab.x + 2, tab.y + 2);
    CHECK(hud_tooltip() && !strcmp(hud_tooltip(), "COG 1 \xc2\xb7 SPI 0"));
    hud_draw();
    /* a narrow window: the bar moves right to make room for "+" */
    HudScreen narrow = { 420, 700, 700, 32, 1 };
    hud_set_screen(&narrow);
    CHECK(hud_part_rect("plus", &plus) && plus.x >= 32);
    hud_set_event_handler(NULL);
    hud_begin_frame();
}

static void test_hud_game(void) {
    reset_table();
    app.winW = 1000;
    app.winH = 700;
    app.console.fontSize = 16;
    app.console.active = false;
    app.toolbox.size = 32;
    stub_client = false;
    hud_use_config(NULL, 0);
    hud_set_visible(true);
    hud_game_init("resources");
    da_clear(&app.selectedEntities);
    Entity *a = add_character((Hex){ 2, 2 }, 3, "bob"); /* oldest */
    Entity *b = add_character((Hex){ 2, 4 }, 3, "alice");
    Entity *c = add_character((Hex){ 2, 6 }, 3, "");
    int others;
    bool sel;

    /* the GM with nothing selected: no character, but the hotbar */
    CHECK(hud_pick_character(&others, &sel) == NULL);
    hud_game_update(0);
    CHECK(!hud_target()->shown && hud_value("hp") == NULL && hud_value("value") == NULL && hud_value("hotbar"));
    CHECK(hud_value("pill.left") == NULL);

    /* selected: the oldest visible one (duplicates count once), "+N" for the others */
    da_push(&app.selectedEntities, c->id);
    da_push(&app.selectedEntities, a->id);
    da_push(&app.selectedEntities, a->id);
    CHECK(hud_pick_character(&others, &sel) == a && others == 1 && sel);
    a->maxHealth = 20;
    a->health = -5;
    a->maxStamina = 9;
    a->stamina = 0;
    snprintf(a->name, sizeof(a->name), "Mao");
    hud_game_update(0);
    const HudTarget *tg = hud_target();
    CHECK(tg->shown && !strcmp(tg->name, "Mao") && !strcmp(tg->extra, "+1 (exhausted)") && tg->canClose);
    const HudValue *hp = hud_value("hp");
    CHECK(hp && !strcmp(hp->bar.text, "-5/20") && near(hp->bar.solidLo, -0.25f, 0.001f) &&
          near(hp->bar.solidHi, 0, 0.001f));
    CHECK(hp->bar.nmarkers == 2 && hp->bar.markers[0].style == HUD_MARK_LINE && near(hp->bar.markers[0].at, 0.5f, 0.001f));
    CHECK(hp->bar.markers[1].style == HUD_MARK_TICK && near(hp->bar.markers[1].at, -0.5f, 0.001f));
    CHECK(hud_value("stamina") && !strcmp(hud_value("stamina")->bar.text, "0/9"));
    a->health = -20;
    hud_game_update(0);
    CHECK(!strcmp(hud_target()->extra, "+1 (dead)"));
    /* no stamina stat: no stamina value */
    a->health = -5;
    a->maxStamina = 0;
    hud_game_update(0);
    CHECK(hud_value("stamina") == NULL && !strcmp(hud_target()->extra, "+1"));

    /* a change animates; the update reports it until the bar is still */
    a->health = 10;
    CHECK(hud_game_update(0.016f));
    bool moving = true;
    for (int i = 0; i < 200 && moving; i++) moving = hud_game_update(0.016f);
    CHECK(!moving && near(hud_value("hp")->bar.solidHi, 0.5f, 0.001f));

    /* the close button clears the selection */
    HudRect close;
    CHECK(hud_part_rect("tab.close", &close));
    Vec2 p = { close.x + 2, close.y + 2 };
    CHECK(hud_game_mouse_down(p) && hud_game_mouse_up(p) && app.selectedEntities.count == 0);
    CHECK(hud_game_contains(p) && !hud_game_contains((Vec2){ 5, 5 }));

    /* players see their own characters only; with nothing selected the oldest own one, without close button */
    stub_client = true; /* the stub's name is "alice" */
    CHECK(!hud_can_see(a) && hud_can_see(b) && !hud_can_see(c));
    CHECK(hud_pick_character(&others, &sel) == b && !sel && others == 0);
    hud_game_update(0);
    CHECK(hud_target()->shown && !hud_target()->canClose);
    da_push(&app.selectedEntities, a->id); /* bob's: not hers, so she still sees her own */
    CHECK(hud_pick_character(&others, &sel) == b && !sel);
    stub_client = false;
    CHECK(hud_can_see(a) && hud_can_see(c));
    da_clear(&app.selectedEntities);

    /* number keys (the hotbar, F3): only with the console closed and without Ctrl / Alt. Test mode lets the
     * default slots run without an initiative order; slot 0 is empty. */
    app.testMode = true;
    hotbar_load(); /* the defaults */
    a->maxStamina = a->stamina = 8;
    da_push(&app.selectedEntities, a->id);
    hud_game_update(0);
    CHECK(hud_game_key(SDLK_1) && move_ui_active());
    move_ui_cancel();
    da_push(&app.selectedEntities, a->id); /* the move cleared it */
    hud_game_update(0);
    CHECK(hud_game_key(SDLK_KP_2) && move_ui_active());
    move_ui_cancel();
    da_push(&app.selectedEntities, a->id);
    hud_game_update(0);
    CHECK(!hud_game_key(SDLK_0)); /* empty */
    app.console.active = true;
    CHECK(!hud_game_key(SDLK_1));
    app.console.active = false;
    app.isCtrlDown = true;
    CHECK(!hud_game_key(SDLK_1));
    app.isCtrlDown = false;
    CHECK(!move_ui_active());
    da_clear(&app.selectedEntities);
    app.testMode = false;

    /* the outline follows the colour theme's border colour */
    Color def = hud_border();
    CHECK(def.r == HUD_THEME.border.r && def.g == HUD_THEME.border.g && def.a == HUD_THEME.border.a);
    app.nthemes = 1;
    app.currentTheme = 0;
    app.themes[0].secondary = (Color){ 0xda, 0x80, 0xff, 255 };
    hud_game_update(0);
    Color themed = hud_border();
    CHECK(themed.r == 0xda && themed.g == 0x80 && themed.b == 0xff && themed.a == 255);
    app.nthemes = 0;

    /* hidden: nothing published, nothing moving */
    hud_set_visible(false);
    CHECK(!hud_game_update(0.016f) && hud_value("hotbar") == NULL);
    hud_set_visible(true);
    hud_game_shutdown();
    reset_table();
}

/* Text wrapping; the stub's text is 0.5 em per byte, so at size 10 a line of width 50 holds 10 bytes. */
static bool span_is(const char *s, TextSpan sp, const char *want) {
    return sp.len == (int)strlen(want) && strncmp(s + sp.start, want, (size_t)sp.len) == 0;
}

static void test_text_wrap(void) {
    TextSpan sp[8];
    const char *a = "Heroes: Mao (anna), Kiri";
    CHECK(text_wrap(FONT_PLAIN, 10, a, 50, sp, 8) == 4);
    CHECK(span_is(a, sp[0], "Heroes:") && span_is(a, sp[1], "Mao") && span_is(a, sp[2], "(anna),") &&
          span_is(a, sp[3], "Kiri"));
    const char *b = "one two three four";
    CHECK(text_wrap(FONT_PLAIN, 10, b, 50, sp, 8) == 2);
    CHECK(span_is(b, sp[0], "one two") && span_is(b, sp[1], "three four"));
    /* fits: one line; "" is one empty line */
    CHECK(text_wrap(FONT_PLAIN, 10, "short", 50, sp, 8) == 1 && sp[0].start == 0 && sp[0].len == 5);
    CHECK(text_wrap(FONT_PLAIN, 10, "", 50, sp, 8) == 1 && sp[0].len == 0);
    /* a long word is split; never inside a UTF-8 sequence (\xc3\xa4 is one character) */
    const char *c = "abcdefghij\xc3\xa4klm";
    CHECK(text_wrap(FONT_PLAIN, 10, c, 50, sp, 8) == 2);
    CHECK(span_is(c, sp[0], "abcdefghij") && span_is(c, sp[1], "\xc3\xa4klm"));
    const char *d = "abcdefghi\xc3\xa4klm"; /* the 2-byte character does not fit after 9 bytes */
    CHECK(text_wrap(FONT_PLAIN, 10, d, 50, sp, 8) == 2 && span_is(d, sp[0], "abcdefghi"));
    /* line breaks; more lines than room: the count is still right */
    const char *e = "a\n\nb";
    CHECK(text_wrap(FONT_PLAIN, 10, e, 50, sp, 8) == 3 && span_is(e, sp[0], "a") && sp[1].len == 0 && span_is(e, sp[2], "b"));
    CHECK(text_wrap(FONT_PLAIN, 10, "a b c d e f", 5, sp, 2) == 6);
    /* narrower than one character: still one character per line */
    CHECK(text_wrap(FONT_PLAIN, 10, "abc", 1, sp, 8) == 3 && span_is("abc", sp[2], "c"));
}

/* ---- radial menu ---- */

static RadialEvent rad_events[16];
static int rad_nevents;
static void rad_record(const RadialEvent *ev) {
    if (rad_nevents < 16) rad_events[rad_nevents++] = *ev;
}

static bool rad_click(const char *part) {
    float x, y;
    if (!radial_part_point(part, &x, &y)) return false;
    radial_mouse_down(x, y);
    radial_mouse_up(x, y);
    return true;
}

static void rad_settle(void) {
    for (int i = 0; i < 200 && radial_update(0.05f); i++) {}
}

/* ---- move actions (moves.h) ---------------------------------------------------------------- */

static Op action_op(const Entity *e, MoveAction a, Hex to) {
    return (Op){ .type = OP_MOVE_ACTION, .id = e->id, .action = a, .tile = to };
}

/* :i next as the GM (phases.h: in the resolution phase it resolves the current character) */
static void init_next(void) {
    Op n = { .type = OP_INIT_NEXT, .id = gh->currentTurn ? gh->currentTurn->id : 0 };
    ops_apply(&n);
    da_free(&n.values);
}

/* :i next until the next round's declaration starts (with the first character): the rest of this round's
 * declaration and all of its resolution */
static void next_round(void) {
    do init_next();
    while (!(gh->phase == PHASE_DECLARE && gh->currentTurnIndex == 0));
}

/* :i next until the resolution phase starts */
static void to_resolution(void) {
    while (gh->phase != PHASE_RESOLVE) init_next();
}

/* the tile `n` steps away in direction dir */
static Hex steps_dir(Hex h, int dir, int n) {
    for (int i = 0; i < n; i++) h = hex_neighbor_raw(h, dir);
    return h;
}
static Hex steps_from(Hex h, int n) { return steps_dir(h, 0, n); }

static void test_move_actions(void) {
    reset_table();
    stub_client = false;
    Entity *hero = add_character((Hex){ 10, 10 }, 6, "Alice");
    Entity *orc = add_character((Hex){ 30, 30 }, 5, "Bob");
    hero->maxStamina = hero->stamina = 8;
    OpAuthor alice = player("Alice"), bob = player("Bob");

    /* the table: ids, slots, distances */
    for (int i = 0; i < MOVE_COUNT; i++) CHECK(move_action_by_id(MOVE_ACTIONS[i].id) == i);
    CHECK(move_action_by_id("move.fly") == -1 && move_action_by_id(NULL) == -1);
    CHECK(move_distance(hero, MOVE_STEP) == 1 && move_distance(hero, MOVE_WALK) == 3 && move_distance(hero, MOVE_RUN) == 6);
    CHECK(move_distance(orc, MOVE_WALK) == 3 && move_distance(orc, MOVE_CRAWL) == 3 && move_distance(orc, MOVE_SPRINT) == 5);

    /* no initiative: no move actions (free moves as before) */
    Op walk = action_op(hero, MOVE_WALK, steps_from(hero->tile, 3));
    CHECK_R(ops_check(&walk, &alice), OPR_NOT_IN_COMBAT);
    CHECK_R(ops_check(&walk, &GM), OPR_NOT_IN_COMBAT);

    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    CHECK_R(ops_check(&walk, &alice), OPR_NOT_YOUR_TURN); /* the first turn has not started */
    hero->turnUsed = TURN_ALL;
    game_next_turn();
    CHECK(gh->currentTurn == hero && hero->turnUsed == 0); /* its turn starts with every action free */

    /* who and where */
    CHECK_R(ops_check(&walk, &bob), OPR_NOT_YOURS);
    Op orc_walk = action_op(orc, MOVE_WALK, steps_from(orc->tile, 1));
    CHECK_R(ops_check(&orc_walk, &bob), OPR_NOT_YOUR_TURN);
    Op far = action_op(hero, MOVE_WALK, steps_from(hero->tile, 4)), still = action_op(hero, MOVE_WALK, hero->tile);
    CHECK_R(ops_check(&far, &alice), OPR_OUT_OF_RANGE);
    CHECK_R(ops_check(&still, &alice), OPR_OUT_OF_RANGE);
    Op bad = action_op(hero, MOVE_COUNT, steps_from(hero->tile, 1));
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    Op sprint = action_op(hero, MOVE_SPRINT, steps_from(hero->tile, 2));
    CHECK_R(ops_check(&sprint, &alice), OPR_MOVE_FIRST); /* needs another move action first */

    /* Walk: the Major action, no stamina */
    Hex to = walk.tile;
    CHECK_R(ops_check(&walk, &alice), OPR_OK);
    ops_apply(&walk);
    CHECK(hex_eq(hero->tile, to) && hero->stamina == 8 && hero->turnUsed == (TURN_MAJOR | TURN_MOVED));
    Op run = action_op(hero, MOVE_RUN, steps_from(hero->tile, 2));
    CHECK_R(ops_check(&run, &alice), OPR_ACTION_USED);

    /* Sprint after it: the Minor action, 3 stamina; then nothing is left */
    sprint = action_op(hero, MOVE_SPRINT, steps_from(hero->tile, 5));
    CHECK_R(ops_check(&sprint, &alice), OPR_OK);
    ops_apply(&sprint);
    CHECK(hero->stamina == 5 && hero->turnUsed == TURN_ALL && gh->currentTurn == hero);
    Op step = action_op(hero, MOVE_STEP, steps_from(hero->tile, 1));
    CHECK_R(ops_check(&step, &alice), OPR_ACTION_USED);

    /* the next turn: a Minor action can use the Major slot (two Steps), then no Major action is left */
    game_next_turn();
    CHECK(gh->currentTurn == orc && orc->turnUsed == 0);
    next_round();
    CHECK(gh->currentTurn == hero && hero->turnUsed == 0);
    step = action_op(hero, MOVE_STEP, steps_from(hero->tile, 1));
    ops_apply(&step);
    CHECK(hero->turnUsed == (TURN_MINOR | TURN_MOVED) && move_slot(hero, MOVE_STEP) == SLOT_MAJOR);
    step = action_op(hero, MOVE_STEP, steps_from(hero->tile, 1));
    CHECK_R(ops_check(&step, &alice), OPR_OK);
    ops_apply(&step);
    CHECK(hero->turnUsed == TURN_ALL && hero->stamina == 3 && move_slot(hero, MOVE_WALK) < 0);

    /* not enough stamina; reaching 0 makes it exhausted and ends the turn */
    next_round();
    hero->stamina = 1;
    run = action_op(hero, MOVE_RUN, steps_from(hero->tile, 6));
    CHECK_R(ops_check(&run, &alice), OPR_NO_STAMINA);
    hero->stamina = 2;
    CHECK_R(ops_check(&run, &alice), OPR_OK);
    ops_apply(&run);
    CHECK(hero->stamina == 0 && gh->currentTurn == orc && strstr(stub_last_log, "exhausted"));

    /* without a stamina stat (max 0) nothing is paid and nobody gets exhausted; speed 0 can't walk */
    CHECK(orc->maxStamina == 0);
    Op orc_run = action_op(orc, MOVE_RUN, steps_from(orc->tile, 5));
    CHECK_R(ops_check(&orc_run, &bob), OPR_OK);
    ops_apply(&orc_run);
    CHECK(gh->currentTurn == orc && orc->stamina == 0 && orc->turnUsed == (TURN_MAJOR | TURN_MOVED));
    orc->speed = 0;
    CHECK(move_check(orc, MOVE_CRAWL) == OPR_ACTION_USED && move_check(orc, MOVE_STEP) == OPR_OK);
    orc->turnUsed = 0;
    CHECK(move_check(orc, MOVE_CRAWL) == OPR_CANT_MOVE);
    orc->speed = 5;

    /* a wall in the way: the range goes around it, a blocked tile is out of range */
    Hex next = steps_from(orc->tile, 1);
    Entity *wall = add_wall(next);
    Op into_wall = action_op(orc, MOVE_STEP, next);
    CHECK_R(ops_check(&into_wall, &bob), OPR_OUT_OF_RANGE);

    /* choosing the tile (move_ui.c): the range, a click inside moves, outside cancels */
    CHECK(move_ui_start(orc->id, MOVE_WALK) && move_ui_active() && ts_has(&gh->moveMode.range, steps_dir(orc->tile, 3, 3)));
    CHECK(hex_distance(orc->tile, steps_dir(orc->tile, 3, 3)) == 3);
    CHECK(!ts_has(&gh->moveMode.range, next) && !ts_has(&gh->moveMode.range, steps_dir(orc->tile, 3, 4)));
    CHECK(!ts_has(&gh->moveMode.range, steps_from(orc->tile, 3))); /* behind the wall: 4 steps around it */
    CHECK(move_ui_click(steps_from(orc->tile, 9)) && !move_ui_active()); /* outside: cancelled */
    Hex dest = hex_neighbor_raw(orc->tile, 3);
    CHECK(move_ui_start(orc->id, MOVE_WALK) && move_ui_click(dest) && !move_ui_active() && hex_eq(orc->tile, dest));
    CHECK(orc->turnUsed == (TURN_MAJOR | TURN_MOVED) && gh->selectedEntities.count == 1);
    CHECK(!move_ui_start(orc->id, MOVE_RUN) && !move_ui_active()); /* no Major action left */
    CHECK(strstr(stub_last_log, "No action of that kind left"));
    CHECK(move_ui_start(orc->id, MOVE_STEP));
    game_next_turn(); /* the turn ends while choosing: the mode ends */
    move_ui_update();
    CHECK(!move_ui_active());

    /* players: only their own characters' menu; the move entries say why they are disabled */
    int nr;
    const RadialRule *rules = radial_game_rules(&nr);
    for (int i = 0; i < MOVE_COUNT; i++) {
        bool found = false;
        for (int k = 0; k < nr; k++) found |= rules[k].check && !strcmp(rules[k].key, MOVE_ACTIONS[i].id) && rules[k].arg == i;
        CHECK(found);
    }
    CHECK(radial_game_controls(hero) && radial_game_controls(orc) && !radial_game_controls(NULL));
    CHECK(!radial_game_controls(wall));
    stub_client = true; /* "alice" */
    CHECK(radial_game_controls(hero) && !radial_game_controls(orc));
    stub_client = false;

    /* a free move by a player is refused during initiative, and works again after it */
    Op free_move = move_op(hero, hex_neighbor_raw(hero->tile, 0));
    CHECK_R(ops_check(&free_move, &alice), OPR_USE_ACTION);
    game_clear_initiative();
    CHECK_R(ops_check(&free_move, &alice), OPR_OK);
    CHECK(move_check(hero, MOVE_STEP) == OPR_NOT_IN_COMBAT);
    CHECK(!strcmp(move_result_text(OPR_NOT_IN_COMBAT), "Only during initiative"));
    radial_game_shutdown();
}

/* :tm lifts the requirements of move actions for the whole table; the effects stay */
/* netmsg.c isn't in the core tests: the arrays presence_collect fills */
static void presence_free(NetPresence *p) {
    free(p->tiles);
    free(p->entities);
    free(p->path);
    free(p->footprint);
    free(p->lines);
    memset(p, 0, sizeof(*p));
}

/* The others see a move action's chosen way like the Shift preview (presence.h): the path and the footprint */
static void test_presence_move_action(void) {
    reset_table();
    stub_client = false;
    gh->testMode = true; /* move actions outside initiative */
    Entity *hero = add_character((Hex){ 4, 4 }, 4, "Alice");
    NetPresence p;
    CHECK(move_ui_start(hero->id, MOVE_WALK));
    gh->tileUnderMouse = (Hex){ 4, 6 };
    gh->hasTileUnderMouse = true;
    move_ui_update();
    CHECK(gh->moveMode.path.count == 3);
    presence_collect(&p);
    CHECK(p.npath == 3 && p.path[0].row == 4 && p.path[0].col == 4 && p.path[2].row == 4 && p.path[2].col == 6);
    CHECK(p.nfootprint == 1 && p.footprint[0].row == 4 && p.footprint[0].col == 6);
    presence_free(&p);
    /* outside the range: no way, nothing shown */
    gh->tileUnderMouse = (Hex){ 4, 20 };
    move_ui_update();
    presence_collect(&p);
    CHECK(p.npath == 0 && p.nfootprint == 0);
    presence_free(&p);
    /* cancelled: nothing either */
    gh->tileUnderMouse = (Hex){ 4, 6 };
    move_ui_update();
    move_ui_cancel();
    presence_collect(&p);
    CHECK(p.npath == 0 && p.nfootprint == 0);
    presence_free(&p);
    gh->testMode = false;
    gh->hasTileUnderMouse = false;
    reset_table();
}

static void test_test_mode(void) {
    reset_table();
    stub_client = false;
    Entity *hero = add_character((Hex){ 10, 10 }, 6, "Alice");
    Entity *orc = add_character((Hex){ 30, 30 }, 5, "Bob");
    hero->maxStamina = hero->stamina = 4;
    OpAuthor alice = player("Alice");

    /* only the GM switches it; 0 or 1 */
    Op on = { .type = OP_SET_TEST_MODE, .value = 1 }, off = { .type = OP_SET_TEST_MODE, .value = 0 };
    Op two = { .type = OP_SET_TEST_MODE, .value = 2 };
    CHECK_R(ops_check(&on, &alice), OPR_GM_ONLY);
    CHECK_R(ops_check(&two, &GM), OPR_INVALID);
    CHECK_R(ops_check(&on, &GM), OPR_OK);
    Op walk = action_op(hero, MOVE_WALK, steps_from(hero->tile, 3));
    CHECK_R(ops_check(&walk, &alice), OPR_NOT_IN_COMBAT);
    ops_apply(&on);
    CHECK(gh->testMode && strstr(stub_last_log, "Test mode on"));

    /* outside initiative: move actions work; the slot is still marked */
    CHECK_R(ops_check(&walk, &alice), OPR_OK);
    ops_apply(&walk);
    CHECK(hero->turnUsed == (TURN_MAJOR | TURN_MOVED));
    Op run = action_op(hero, MOVE_RUN, steps_from(hero->tile, 6)); /* the Major action is used: still allowed */
    CHECK_R(ops_check(&run, &alice), OPR_OK);
    ops_apply(&run);
    CHECK(hero->stamina == 2 && hero->turnUsed == (TURN_MAJOR | TURN_MOVED));

    /* ownership, range and speed 0 still hold */
    Op not_hers = action_op(orc, MOVE_WALK, steps_from(orc->tile, 1));
    CHECK_R(ops_check(&not_hers, &alice), OPR_NOT_YOURS);
    Op far = action_op(hero, MOVE_STEP, steps_from(hero->tile, 2));
    CHECK_R(ops_check(&far, &alice), OPR_OUT_OF_RANGE);
    orc->speed = 0;
    CHECK(move_check(orc, MOVE_STEP) == OPR_OK && move_check(orc, MOVE_WALK) == OPR_CANT_MOVE);
    orc->speed = 5;
    /* players' free moves keep their rules */
    Op free_move = move_op(hero, steps_from(hero->tile, 7));
    CHECK_R(ops_check(&free_move, &alice), OPR_OUT_OF_RANGE);

    /* attacks outside initiative, with the Major action used; the newest replaces the attacker's marks */
    Op atk = { .type = OP_ATTACK_ACTION, .id = hero->id, .action = ATTACK_TEST,
               .tile = hex_neighbor_raw(hero->tile, 0), .value = DIR_UP };
    CHECK_R(ops_check(&atk, &alice), OPR_OK);
    ops_apply(&atk);
    atk.tile = hex_neighbor_raw(hero->tile, 3);
    CHECK_R(ops_check(&atk, &alice), OPR_OK);
    ops_apply(&atk);
    CHECK(gh->attackMarks.count == 1 && hex_eq(gh->attackMarks.items[0].tile, atk.tile));
    /* the range, ownership and the direction still hold */
    Op far_atk = atk;
    far_atk.tile = steps_from(hero->tile, 2);
    CHECK_R(ops_check(&far_atk, &alice), OPR_OUT_OF_RANGE);
    far_atk = atk;
    far_atk.value = DIR_COUNT;
    CHECK_R(ops_check(&far_atk, &alice), OPR_INVALID);
    Op orc_atk = { .type = OP_ATTACK_ACTION, .id = orc->id, .action = ATTACK_TEST,
                   .tile = hex_neighbor_raw(orc->tile, 0), .value = DIR_NEUTRAL };
    CHECK_R(ops_check(&orc_atk, &alice), OPR_NOT_YOURS);
    op_free(&atk);

    /* during initiative: off-turn, Sprint first, too little stamina */
    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    game_next_turn();
    CHECK(gh->currentTurn == hero && hero->turnUsed == 0);
    Op orc_step = action_op(orc, MOVE_STEP, steps_from(orc->tile, 1));
    CHECK_R(ops_check(&orc_step, &GM), OPR_OK); /* not its turn */
    Hex orc_was = orc->tile;
    ops_apply(&orc_step);
    CHECK(gh->currentTurn == hero);
    /* taking it back off-turn too (phases.h), then declaring it again */
    Op orc_back = { .type = OP_TAKE_BACK, .id = orc->id };
    CHECK_R(ops_check(&orc_back, &GM), OPR_OK);
    ops_apply(&orc_back);
    CHECK(hex_eq(orc->tile, orc_was) && orc->turnUsed == 0 && !orc->hasShown);
    CHECK_R(ops_check(&orc_back, &GM), OPR_NOTHING_DECLARED);
    ops_apply(&orc_step);
    Op sprint = action_op(hero, MOVE_SPRINT, steps_from(hero->tile, 6));
    CHECK_R(ops_check(&sprint, &alice), OPR_OK); /* no move before it, 2 stamina for 3 */
    ops_apply(&sprint);
    CHECK(hero->stamina == 0 && gh->currentTurn == orc && strstr(stub_last_log, "exhausted")); /* not below 0 */
    next_round();
    Op step = action_op(hero, MOVE_STEP, steps_from(hero->tile, 1));
    CHECK_R(ops_check(&step, &alice), OPR_OK); /* at 0 stamina */
    ops_apply(&step);
    CHECK(hero->stamina == 0 && gh->currentTurn == hero); /* already exhausted: the turn doesn't end again */

    /* an attack and a block off-turn */
    orc_atk.tile = hex_neighbor_raw(orc->tile, 0); /* it stepped */
    CHECK_R(ops_check(&orc_atk, &GM), OPR_OK);
    Op orc_blk = { .type = OP_BLOCK_ACTION, .id = orc->id, .action = BLOCK_TEST, .tile = orc->tile,
                   .value = DIR_BIT(DIR_UP) };
    CHECK_R(ops_check(&orc_blk, &GM), OPR_OK);
    Hex orc_to = hex_neighbor_raw(orc->tile, 0); /* a dodge off-turn, also without stamina; not two tiles away */
    if (!dodge_in_range(orc, DODGE_BASIC, orc_to)) orc_to = hex_neighbor_raw(orc->tile, 3);
    Op orc_dg = { .type = OP_DODGE_ACTION, .id = orc->id, .action = DODGE_BASIC, .tile = orc_to };
    CHECK_R(ops_check(&orc_dg, &GM), OPR_OK);
    orc_dg.tile = steps_dir(orc->tile, 2, 2);
    CHECK_R(ops_check(&orc_dg, &GM), OPR_OUT_OF_RANGE); /* adjacency still holds */
    orc_dg.tile = orc_to;

    /* the resolution phase: nothing can be declared or taken back, not even in test mode */
    ops_apply(&orc_step);
    to_resolution();
    CHECK_R(ops_check(&orc_atk, &GM), OPR_RESOLVING);
    CHECK_R(ops_check(&orc_blk, &GM), OPR_RESOLVING);
    CHECK_R(ops_check(&orc_dg, &GM), OPR_RESOLVING);
    CHECK_R(ops_check(&orc_back, &GM), OPR_RESOLVING);
    next_round();
    CHECK(gh->currentTurn == hero && gh->phase == PHASE_DECLARE);
    orc_atk.tile = hex_neighbor_raw(orc->tile, 0);
    orc_blk.tile = orc->tile;
    orc_dg.tile = hex_neighbor_raw(orc->tile, 0);
    if (!dodge_in_range(orc, DODGE_BASIC, orc_dg.tile)) orc_dg.tile = hex_neighbor_raw(orc->tile, 3);
    orc_step = action_op(orc, MOVE_STEP, steps_from(orc->tile, 1));

    /* off again: the rules are back */
    ops_apply(&off);
    CHECK(!gh->testMode && strstr(stub_last_log, "Test mode off"));
    CHECK_R(ops_check(&step, &alice), OPR_NO_STAMINA);
    CHECK_R(ops_check(&orc_step, &GM), OPR_NOT_YOUR_TURN);
    CHECK_R(ops_check(&orc_atk, &GM), OPR_NOT_YOUR_TURN);
    CHECK_R(ops_check(&orc_blk, &GM), OPR_NOT_YOUR_TURN);
    CHECK_R(ops_check(&orc_dg, &GM), OPR_NOT_YOUR_TURN);
    ops_apply(&orc_step); /* (applied without a check) */
    CHECK_R(ops_check(&orc_back, &GM), OPR_NOT_YOUR_TURN);
    game_clear_initiative();
}

/* the action menu: opened on a character you control, the actions run through the real adapter */
static void test_claim_entry(void) {
    reset_table();
    stub_client = true; /* "alice" */
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    Entity *e = add_character((Hex){ 4, 4 }, 3, "");
    CHECK(!strcmp(radial_game_menu_for(e->tile), "character")); /* not hers: the character menu */
    /* the rule */
    int nr;
    const RadialRule *rules = radial_game_rules(&nr), *unowned = NULL;
    for (int k = 0; k < nr; k++)
        if (!strcmp(rules[k].key, "unowned")) unowned = &rules[k];
    RadialTarget t = { 4, 4 };
    CHECK(unowned && unowned->fn && unowned->fn(&t));
    snprintf(e->owner, sizeof(e->owner), "bob");
    CHECK(!unowned->fn(&t));
    e->owner[0] = '\0';
    /* the entry: the second one a player sees (Character sheet, Claim, …) */
    stub_claimed = 0;
    CHECK(radial_game_open(hex_center(e->tile)) && !strcmp(radial_menu_id(), "character"));
    rad_settle();
    CHECK(rad_click("ring.2") && stub_claimed == e->id);
    radial_close();
    rad_settle();
    /* the GM doesn't get it: her menu on a character is the action menu */
    stub_client = false;
    CHECK(!strcmp(radial_game_menu_for(e->tile), "actions"));
    radial_game_shutdown();
    reset_table();
}

static void test_action_menu(void) {
    reset_table();
    stub_client = false;
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    Entity *hero = add_character((Hex){ 4, 4 }, 4, "Alice");
    hero->maxStamina = hero->stamina = 8;
    float x, y;

    /* outside initiative the move entries are disabled */
    CHECK(radial_game_open(hex_center(hero->tile)) && !strcmp(radial_menu_id(), "actions"));
    CHECK(radial_game_actor() == hero->id);
    /* four entries, clockwise from the top: Minor, Take back, Mental, Major (no Info, no Delete) */
    CHECK(radial_part_point("ring.4", &x, &y) && !radial_part_point("ring.5", &x, &y));
    CHECK(rad_click("ring.4") && radial_depth() == 1 && !strcmp(radial_submenu_id(), "major"));
    /* Major: Move, Attack, Block, Dodge, Interact (the rulebook's types) */
    CHECK(radial_part_point("ring.5", &x, &y) && !radial_part_point("ring.6", &x, &y));
    CHECK(rad_click("ring.1") && radial_depth() == 2 && !strcmp(radial_submenu_id(), "major.move"));
    CHECK(rad_click("ring.1") && radial_is_open() && !move_ui_active()); /* Walk is disabled: nothing happens */
    radial_close();
    rad_settle();

    Entity *order[1] = { hero };
    double values[1] = { 1 };
    game_initiative_list(order, values, 1);
    game_next_turn();
    /* the Mental action: its types (Attack, Interact, Instant) have nothing in them yet */
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.3") && radial_depth() == 1 && !strcmp(radial_submenu_id(), "mental"));
    CHECK(radial_part_point("ring.3", &x, &y) && !radial_part_point("ring.4", &x, &y));
    CHECK(rad_click("ring.1") && rad_click("ring.2") && rad_click("ring.3") && radial_depth() == 1); /* all greyed */
    radial_close();
    rad_settle();
    /* Major -> Move -> Walk: choosing a tile starts */
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.1") && rad_click("ring.1") && !radial_is_open());
    CHECK(move_ui_active() && gh->moveMode.id == hero->id && gh->moveMode.action == MOVE_WALK);
    rad_settle();
    /* opening the menu again cancels it; Minor (Move, Interact, Instant) -> Move -> Step */
    CHECK(radial_game_open(hex_center(hero->tile)) && !move_ui_active());
    CHECK(rad_click("ring.1") && !strcmp(radial_submenu_id(), "minor"));
    CHECK(radial_part_point("ring.3", &x, &y) && !radial_part_point("ring.4", &x, &y));
    CHECK(rad_click("ring.3") && !strcmp(radial_submenu_id(), "minor")); /* Instant: empty, greyed out */
    CHECK(rad_click("ring.1") && !strcmp(radial_submenu_id(), "minor.move") && rad_click("ring.1"));
    CHECK(move_ui_active() && gh->moveMode.action == MOVE_STEP);
    move_ui_cancel();
    rad_settle();
    /* Take back (on the right): nothing declared yet, disabled */
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.2") && radial_is_open());
    radial_close();
    rad_settle();
    /* Major -> Interact, which holds only Full Recover, so it is Full Recover itself (never opens): at full stamina it
     * is disabled; below, it is declared at once (phases.h) */
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.5") && radial_is_open() && radial_depth() == 1); /* disabled */
    radial_close();
    rad_settle();
    hero->stamina = 2;
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.5") && !radial_is_open() && !move_ui_active());
    CHECK(hero->stamina == 2 && (hero->turnUsed & TURN_MAJOR) && strstr(stub_last_log, "declares Full Recover"));
    rad_settle();
    /* ...and taken back again from the menu */
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.2") && !radial_is_open() && hero->turnUsed == 0 && gh->declared.count == 0);
    CHECK(strstr(stub_last_log, "takes back Full Recover"));
    rad_settle();

    /* Major -> Attack, which holds only Test attack, so it starts at once: the range shows; a tile in it opens the
     * direction menu there */
    hero->turnUsed = 0;
    Entity *orc = add_character(hex_neighbor_raw(hero->tile, 2), 4, "Bob");
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.2") && !radial_is_open() && target_ui_active());
    CHECK(gh->targetMode.id == hero->id);
    CHECK(ts_has(&gh->targetMode.range, orc->tile) && !ts_has(&gh->targetMode.range, hero->tile));
    rad_settle();
    CHECK(target_ui_click(orc->tile) && gh->targetMode.hasTarget && !strcmp(radial_menu_id(), "direction"));
    CHECK(radial_part_point("ring.4", &x, &y) && !radial_part_point("ring.5", &x, &y)); /* four directions */
    /* closing it goes back to choosing a tile */
    radial_close();
    rad_settle();
    CHECK(target_ui_active() && !gh->targetMode.hasTarget);
    /* Right (the second entry) attacks the tile */
    CHECK(target_ui_click(orc->tile) && rad_click("ring.2") && !target_ui_active());
    CHECK(orc->health == 10 && (hero->turnUsed & TURN_MAJOR) && gh->attackMarks.count == 1 &&
          gh->attackMarks.items[0].dir == DIR_RIGHT && hex_eq(gh->attackMarks.items[0].tile, orc->tile) &&
          gh->attackMarks.items[0].pending);
    rad_settle();
    /* used up: the entry is disabled */
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.2") && radial_is_open() && !target_ui_active());
    radial_close();
    rad_settle();
    /* a click outside the range cancels */
    hero->turnUsed = 0;
    CHECK(target_ui_start(TARGET_ATTACK, hero->id, ATTACK_TEST) && target_ui_click(steps_from(hero->tile, 3)) && !target_ui_active());
    CHECK(strstr(stub_last_log, "Attack cancelled"));

    /* Major -> Block -> Test block: its own tile, so the toggle ring opens there at once */
    hero->turnUsed = 0;
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.3") && !strcmp(radial_submenu_id(), "major.block"));
    CHECK(rad_click("ring.1") && radial_is_open() && !strcmp(radial_menu_id(), "block") && target_ui_active());
    CHECK(gh->targetMode.hasTarget && hex_eq(gh->targetMode.target, hero->tile));
    rad_settle();
    CHECK(rad_click("center") && radial_is_open() && gh->blocks.count == 0); /* nothing on yet */
    CHECK(rad_click("ring.1") && rad_click("ring.3") && radial_toggled("block.up") && radial_toggled("block.left"));
    CHECK(rad_click("center") && !target_ui_active() && gh->blocks.count == 1);
    CHECK(gh->blocks.items[0].dirs == (DIR_BIT(DIR_UP) | DIR_BIT(DIR_LEFT)) && (hero->turnUsed & TURN_MAJOR));
    rad_settle();
    /* closing the ring of an own-tile block cancels it */
    hero->turnUsed = 0;
    CHECK(target_ui_start(TARGET_BLOCK, hero->id, BLOCK_TEST) && radial_is_open());
    radial_close();
    rad_settle();
    CHECK(!target_ui_active() && strstr(stub_last_log, "Block cancelled"));
    /* Test block (range 1): choose the tile first, then the directions */
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.3") && rad_click("ring.2") && !radial_is_open() && target_ui_active());
    CHECK(ts_has(&gh->targetMode.range, orc->tile) && ts_has(&gh->targetMode.range, hero->tile));
    rad_settle();
    CHECK(target_ui_click(orc->tile) && !strcmp(radial_menu_id(), "block"));
    radial_close(); /* back to choosing the tile */
    rad_settle();
    CHECK(target_ui_active() && !gh->targetMode.hasTarget);
    CHECK(target_ui_click(orc->tile) && rad_click("ring.2") && rad_click("center") && !target_ui_active());
    CHECK(gh->blocks.count == 2 && hex_eq(gh->blocks.items[1].tile, orc->tile) &&
          gh->blocks.items[1].dirs == DIR_BIT(DIR_RIGHT) && !gh->blocks.items[1].occupied);
    rad_settle();

    /* Major -> Dodge (only Dodge in it, so it starts at once): the free neighbours light up, a click there dodges; a
     * click elsewhere cancels */
    hero->turnUsed = 0;
    Hex start = hero->tile;
    CHECK(radial_game_open(hex_center(hero->tile)));
    CHECK(rad_click("ring.4") && rad_click("ring.4") && !radial_is_open() && target_ui_active());
    CHECK(gh->targetMode.kind == TARGET_DODGE && !ts_has(&gh->targetMode.range, hero->tile) &&
          !ts_has(&gh->targetMode.range, orc->tile));
    rad_settle();
    CHECK(target_ui_click(steps_from(hero->tile, 3)) && !target_ui_active() && strstr(stub_last_log, "Dodge cancelled"));
    CHECK(target_ui_start(TARGET_DODGE, hero->id, DODGE_BASIC));
    Hex to = hex_neighbor_raw(start, 0);
    if (!ts_has(&gh->targetMode.range, to)) to = hex_neighbor_raw(start, 3);
    CHECK(target_ui_click(to) && !target_ui_active() && hex_eq(hero->tile, to) && gh->dodges.count == 1);
    game_clear_initiative();
    radial_game_shutdown();
}

static bool t_click(const char *id, const char *part); /* the panel tests' click (below) */

/* a top-level entry of a menu in RADIAL_MENUS */
static const RadialEntry *menu_entry(const char *menu, const char *id) {
    for (int m = 0; m < RADIAL_NMENUS; m++) {
        if (strcmp(RADIAL_MENUS[m].id, menu)) continue;
        for (int i = 0; i < RADIAL_MENUS[m].count; i++)
            if (!strcmp(RADIAL_MENUS[m].entries[i].id, id)) return &RADIAL_MENUS[m].entries[i];
    }
    return NULL;
}

static void test_delete_entries(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    Entity *hero = add_character((Hex){ 4, 4 }, 3, "");
    add_wall((Hex){ 6, 6 });
    const RadialEntry *wall = menu_entry("tile", "delete.wall");
    CHECK(!menu_entry("actions", "delete.actor") && !menu_entry("actions", "info")); /* the Delete tool does that */
    CHECK(wall && !strcmp(wall->enabled_if, "wall"));
    /* the character: the Delete tool's question (input.c) */
    cmd_confirm_delete_character(hero->id);
    panel_flush();
    CHECK(dialog_is_open());
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(true) == 0);
    panel_flush();
    rad_settle();
    /* the wall */
    CHECK(radial_game_open(hex_center((Hex){ 6, 6 })) && !strcmp(radial_menu_id(), "tile"));
    rad_settle();
    radial_emit_action(wall);
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(false) == 0);
    panel_flush();
    rad_settle();
    /* the sheet's Delete… */
    hero = add_character((Hex){ 4, 4 }, 3, "");
    sheet_ui_open(hero->id);
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.delete"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(true) == 0);
    panel_update(false);
    panel_flush();
    CHECK(!panel_find(SHEET_PANEL)); /* its character is gone */
    radial_game_shutdown();
    reset_table();
}

/* Recover and Full Recover (recover.h): the turn rules of move actions, a stamina stat and room to recover */
static void test_recover_actions(void) {
    reset_table();
    stub_client = false;
    Entity *hero = add_character((Hex){ 10, 10 }, 6, "Alice");
    Entity *orc = add_character((Hex){ 30, 30 }, 5, "Bob");
    hero->maxStamina = 8;
    hero->stamina = 1;
    OpAuthor alice = player("Alice"), bob = player("Bob");

    for (int i = 0; i < RECOVER_COUNT; i++) CHECK(recover_action_by_id(RECOVER_ACTIONS[i].id) == i);
    CHECK(recover_action_by_id("move.walk") == -1 && recover_action_by_id(NULL) == -1);
    CHECK(RECOVER_ACTIONS[RECOVER_SMALL].slot == SLOT_MINOR && RECOVER_ACTIONS[RECOVER_FULL].slot == SLOT_MAJOR);

    Op rec = { .type = OP_RECOVER_ACTION, .id = hero->id, .action = RECOVER_SMALL };
    Op full = { .type = OP_RECOVER_ACTION, .id = hero->id, .action = RECOVER_FULL };
    CHECK_R(ops_check(&rec, &alice), OPR_NOT_IN_COMBAT);
    CHECK_R(ops_check(&rec, &GM), OPR_NOT_IN_COMBAT);

    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    CHECK_R(ops_check(&rec, &alice), OPR_NOT_YOUR_TURN);
    game_next_turn();
    CHECK(gh->currentTurn == hero);

    /* who, and invalid ops */
    CHECK_R(ops_check(&rec, &bob), OPR_NOT_YOURS);
    Op bad = rec;
    bad.action = RECOVER_COUNT;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    bad = rec;
    bad.value = RECOVER_DIE + 1;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);

    /* Recover: the Minor action, declared (phases.h): the 1d4 is rolled when it resolves */
    CHECK_R(ops_check(&rec, &alice), OPR_OK);
    ops_apply(&rec);
    CHECK(hero->stamina == 1 && hero->turnUsed == TURN_MINOR && strstr(stub_last_log, "declares Recover"));
    /* a second Recover uses the Major action; then nothing is left, Full Recover neither */
    CHECK_R(ops_check(&rec, &alice), OPR_OK);
    ops_apply(&rec);
    CHECK(hero->turnUsed == (TURN_MINOR | TURN_MAJOR) && !(hero->turnUsed & TURN_MOVED));
    CHECK_R(ops_check(&rec, &alice), OPR_ACTION_USED);
    CHECK_R(ops_check(&full, &alice), OPR_ACTION_USED);

    /* resolving: the host rolls both (the results travel in the op), never past the maximum */
    to_resolution();
    CHECK(gh->currentTurn == hero);
    CHECK_R(ops_check(&rec, &alice), OPR_RESOLVING);
    Op res = { .type = OP_INIT_NEXT, .id = hero->id };
    CHECK_R(ops_check(&res, &alice), OPR_GM_ONLY); /* only the GM steps the resolution */
    CHECK_R(ops_check(&res, &GM), OPR_OK);
    ops_apply(&res);
    CHECK(res.values.count == 6 && res.values.items[0] == OP_RECOVER_ACTION && res.values.items[1] == RECOVER_SMALL);
    int r1 = (int)res.values.items[2], r2 = (int)res.values.items[5], want = 1 + r1 + r2 > 8 ? 8 : 1 + r1 + r2;
    CHECK(r1 >= 1 && r1 <= RECOVER_DIE && r2 >= 1 && r2 <= RECOVER_DIE);
    CHECK(hero->stamina == want && gh->currentTurn == orc);
    da_free(&res.values);

    /* a client applies the host's results instead of rolling; bad results are refused */
    next_round();
    hero->stamina = 2;
    ops_apply(&rec);
    to_resolution();
    Op res2 = { .type = OP_INIT_NEXT, .id = hero->id };
    double bad_roll[] = { OP_RECOVER_ACTION, RECOVER_SMALL, RECOVER_DIE + 1 };
    for (int k = 0; k < 3; k++) da_push(&res2.values, bad_roll[k]);
    CHECK_R(ops_check(&res2, &GM), OPR_INVALID);
    res2.values.items[2] = 3;
    CHECK_R(ops_check(&res2, &GM), OPR_OK);
    stub_client = true;
    ops_apply(&res2);
    stub_client = false;
    CHECK(hero->stamina == 5 && res2.values.items[2] == 3 && strstr(stub_last_log, "Recover 1d4 = 3"));
    da_free(&res2.values);

    /* Full Recover: the Major action, to the maximum (also from below 0) */
    next_round();
    hero->stamina = 8;
    CHECK_R(ops_check(&full, &alice), OPR_STAMINA_FULL); /* nothing to recover */
    hero->stamina = -3;
    CHECK_R(ops_check(&full, &alice), OPR_OK);
    ops_apply(&full);
    CHECK(hero->stamina == -3 && hero->turnUsed == TURN_MAJOR);
    CHECK_R(ops_check(&full, &alice), OPR_ACTION_USED);
    to_resolution();
    init_next();
    CHECK(hero->stamina == 8 && strstr(stub_last_log, "Full Recover"));

    /* without a stamina stat there is nothing to recover */
    next_round();
    game_next_turn();
    CHECK(gh->currentTurn == orc && orc->maxStamina == 0);
    Op orc_rec = { .type = OP_RECOVER_ACTION, .id = orc->id, .action = RECOVER_SMALL };
    CHECK_R(ops_check(&orc_rec, &bob), OPR_NO_STAMINA_STAT);

    /* test mode lifts the turn rules, not the stamina ones */
    Op on = { .type = OP_SET_TEST_MODE, .value = 1 }, off = { .type = OP_SET_TEST_MODE, .value = 0 };
    ops_apply(&on);
    hero->stamina = 1;
    hero->turnUsed = TURN_ALL;
    CHECK_R(ops_check(&full, &alice), OPR_OK); /* not its turn, no action left */
    hero->stamina = 8;
    CHECK_R(ops_check(&full, &alice), OPR_STAMINA_FULL);
    CHECK_R(ops_check(&orc_rec, &bob), OPR_NO_STAMINA_STAT);
    to_resolution();
    hero->stamina = 1;
    CHECK_R(ops_check(&full, &alice), OPR_RESOLVING); /* not even in test mode */
    game_clear_initiative();
    hero->stamina = 1;
    CHECK_R(ops_check(&rec, &alice), OPR_OK); /* outside initiative */
    ops_apply(&off);
    CHECK_R(ops_check(&rec, &alice), OPR_NOT_IN_COMBAT);
    CHECK(!strcmp(ops_result_text(OPR_STAMINA_FULL), "Stamina is already full"));
}

/* Attacks (attacks.h): tiles and directions, range, the checks, the contests, damage to every character on the
 * tile, the host's rolls and the tile marks */
static Op attack_op(const Entity *e, Hex tile, int dir) {
    return (Op){ .type = OP_ATTACK_ACTION, .id = e->id, .action = ATTACK_TEST, .tile = tile, .value = dir };
}

/* As the host sends it: the rolls, then a success for every character in op->ids. */
static void set_rolls(Op *op, double success, double scrape, double miss) {
    da_clear(&op->values);
    da_push(&op->values, success);
    da_push(&op->values, scrape);
    da_push(&op->values, miss);
    for (int i = 0; i < op->ids.count; i++) da_push(&op->values, OUTCOME_SUCCESS);
}

static bool adjacent(Hex a, Hex b) { return hex_distance(a, b) == 1; }

static void test_attack_directions(void) {
    reset_table();
    Hex a = { 10, 10 }, out[6];
    for (int flat = 1; flat >= 0; flat--) {
        app.isFlat = flat;
        for (int k = 0; k < 6; k++) {
            Hex t = hex_neighbor_raw(a, k);
            CHECK(attack_dir_tiles(a, t, DIR_NEUTRAL, out) == 1 && hex_eq(out[0], t));
            int n = attack_dir_tiles(a, t, DIR_UP, out);
            CHECK(n == 3);
            for (int i = 0; i < n; i++) CHECK(adjacent(out[i], t) && hex_distance(a, out[i]) == 2);
            /* left and right: the two tiles bordering both, one each */
            Hex l[6], r[6];
            CHECK(attack_dir_tiles(a, t, DIR_LEFT, l) == 1 && attack_dir_tiles(a, t, DIR_RIGHT, r) == 1);
            CHECK(!hex_eq(l[0], r[0]) && adjacent(l[0], a) && adjacent(l[0], t) && adjacent(r[0], a) &&
                  adjacent(r[0], t));
            /* as seen from the attacker: left is counter-clockwise on the screen (y points down) */
            Vec2 pa = hex_center(a), pt = hex_center(t), pl = hex_center(l[0]);
            CHECK((pt.x - pa.x) * (pl.y - pt.y) - (pt.y - pa.y) * (pl.x - pt.x) < 0);
        }
        /* at range: up is farther away, left and right stay at the same distance */
        Hex t = a;
        for (int s = 0; s < 3; s++) t = hex_neighbor_raw(t, 1);
        t = hex_neighbor_raw(t, 2); /* not on a straight line */
        int dist = hex_distance(a, t);
        CHECK(dist == 4);
        int n = attack_dir_tiles(a, t, DIR_UP, out);
        CHECK(n >= 2 && n <= 3);
        for (int i = 0; i < n; i++) CHECK(adjacent(out[i], t) && hex_distance(a, out[i]) == dist + 1);
        Hex l[6], r[6];
        CHECK(attack_dir_tiles(a, t, DIR_LEFT, l) == 1 && attack_dir_tiles(a, t, DIR_RIGHT, r) == 1);
        CHECK(!hex_eq(l[0], r[0]) && hex_distance(a, l[0]) == dist && hex_distance(a, r[0]) == dist);
        /* no direction from the tile itself, except neutral */
        CHECK(attack_dir_tiles(a, a, DIR_UP, out) == 0 && attack_dir_tiles(a, a, DIR_LEFT, out) == 0);
        CHECK(attack_dir_tiles(a, a, DIR_NEUTRAL, out) == 1);
    }
    app.isFlat = true;

    /* range: the neighbours, not the own tile; a Gigantic character attacks from its nearest tile */
    Entity *hero = add_character(a, 6, "Alice");
    TileSet range = { 0 };
    attack_range(hero, ATTACK_TEST, &range);
    int count = 0;
    for (int r = 0; r < 20; r++)
        for (int c = 0; c < 20; c++) count += ts_has(&range, (Hex){ r, c });
    CHECK(count == 6 && !ts_has(&range, a) && ts_has(&range, hex_neighbor_raw(a, 3)));
    Hex two = hex_neighbor_raw(hex_neighbor_raw(a, 3), 3);
    CHECK(!attack_in_range(hero, ATTACK_TEST, two) && !attack_in_range(hero, ATTACK_TEST, a));
    hero->size = SIZE_GIGANTIC; /* its tile and the 6 around it */
    attack_range(hero, ATTACK_TEST, &range);
    count = 0;
    for (int r = 0; r < 20; r++)
        for (int c = 0; c < 20; c++) count += ts_has(&range, (Hex){ r, c });
    CHECK(count == 12 && ts_has(&range, two) && !ts_has(&range, hex_neighbor_raw(a, 3)));
    CHECK(hex_eq(attack_origin(hero, two), hex_neighbor_raw(a, 3)));
    ts_free(&range);
}

static void test_attack_contests(void) {
    /* block: the right direction (neutral is always covered) wins with BV >= AV, else scrapes; a wrong one fails */
    CHECK(attack_block_contest(DIR_BIT(DIR_UP), 5, DIR_UP, 5) == OUTCOME_MISS);
    CHECK(attack_block_contest(DIR_BIT(DIR_UP), 4, DIR_UP, 5) == OUTCOME_SCRAPE);
    CHECK(attack_block_contest(DIR_BIT(DIR_UP), 9, DIR_LEFT, 5) == OUTCOME_SUCCESS);
    CHECK(attack_block_contest(DIR_BIT(DIR_LEFT) | DIR_BIT(DIR_RIGHT), 6, DIR_RIGHT, 5) == OUTCOME_MISS);
    CHECK(attack_block_contest(0, 6, DIR_NEUTRAL, 5) == OUTCOME_MISS);
    CHECK(attack_block_contest(DIR_BIT(DIR_UP), 2, DIR_NEUTRAL, 5) == OUTCOME_SCRAPE);
    /* dodge: won when DV >= AV + Evasion Threshold */
    CHECK(attack_dodge_contest(DIR_LEFT, 8, 3, DIR_UP, 5) == OUTCOME_MISS);    /* won, another direction */
    CHECK(attack_dodge_contest(DIR_UP, 8, 3, DIR_UP, 5) == OUTCOME_SCRAPE);    /* won, the same direction */
    CHECK(attack_dodge_contest(DIR_LEFT, 7, 3, DIR_UP, 5) == OUTCOME_SCRAPE);  /* lost, another direction */
    CHECK(attack_dodge_contest(DIR_UP, 7, 3, DIR_UP, 5) == OUTCOME_SUCCESS);   /* lost, the same direction */
    /* no blocks or dodges exist yet: every attack succeeds */
    for (int d = 0; d < DIR_COUNT; d++) CHECK(attack_resolve(NULL, (Hex){ 0, 1 }, (Hex){ 1, 1 }, (AttackDir)d, 0) == OUTCOME_SUCCESS);

    /* damage dice */
    CHECK(damage_min((Damage){ 1, 4, 0 }) == 1 && damage_max((Damage){ 1, 4, 0 }) == 4);
    CHECK(damage_min((Damage){ 2, 6, 3 }) == 5 && damage_max((Damage){ 2, 6, 3 }) == 15);
    CHECK(damage_min((Damage){ 0, 0, 1 }) == 1 && damage_max((Damage){ 0, 0, 1 }) == 1);
    CHECK(damage_min((Damage){ 0, 0, -3 }) == 0 && damage_max((Damage){ 1, 4, -9 }) == 0); /* never below 0 */
    CHECK(damage_max((Damage){ 1000, 1000, 0 }) == ATTACK_MAX_DAMAGE);
    for (int i = 0; i < 50; i++) {
        int rolled[OUTCOME_COUNT];
        attack_roll(ATTACK_TEST, rolled);
        CHECK(attack_rolls_ok(ATTACK_TEST, rolled) && rolled[OUTCOME_SCRAPE] == 1 && rolled[OUTCOME_MISS] == 0);
    }
    CHECK(!attack_rolls_ok(ATTACK_TEST, (int[]){ 5, 1, 0 }) && !attack_rolls_ok(ATTACK_TEST, (int[]){ 0, 1, 0 }));
    CHECK(!attack_rolls_ok(ATTACK_COUNT, (int[]){ 1, 1, 0 }));

    /* every row of the table */
    for (int i = 0; i < ATTACK_COUNT; i++) {
        const AttackActionDef *d = &ATTACK_ACTIONS[i];
        CHECK(attack_action_by_id(d->id) == i && d->range >= 1 && d->stamina >= 0);
        for (int o = 0; o < OUTCOME_COUNT; o++)
            CHECK(d->damage[o].num >= 0 && d->damage[o].num <= ATTACK_MAX_DICE && d->damage[o].sides >= 0);
    }
    CHECK(attack_action_by_id("move.walk") == -1 && attack_action_by_id(NULL) == -1);
}

static void test_attack_actions(void) {
    reset_table();
    stub_client = false;
    Hex a = { 10, 10 };
    Entity *hero = add_character(a, 6, "Alice");
    Hex target = hex_neighbor_raw(a, 2), empty = hex_neighbor_raw(a, 4);
    Entity *orc = add_character(target, 5, "Bob");
    Entity *wolf = add_character(target, 5, ""); /* a second character on the same tile */
    hero->maxStamina = hero->stamina = 4;
    OpAuthor alice = player("Alice"), bob = player("Bob");

    Op atk = attack_op(hero, target, DIR_LEFT);
    CHECK_R(ops_check(&atk, &alice), OPR_NOT_IN_COMBAT);
    CHECK_R(ops_check(&atk, &GM), OPR_NOT_IN_COMBAT); /* the rules hold for the GM too */
    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    CHECK_R(ops_check(&atk, &alice), OPR_NOT_YOUR_TURN);
    game_next_turn();
    CHECK(gh->currentTurn == hero);

    /* who, and invalid ops */
    CHECK_R(ops_check(&atk, &bob), OPR_NOT_YOURS);
    Op bad = atk;
    bad.action = ATTACK_COUNT;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    bad = atk;
    bad.value = DIR_COUNT;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    bad.value = -1;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    bad = attack_op(hero, hex_neighbor_raw(target, 2), DIR_UP);
    CHECK_R(ops_check(&bad, &alice), OPR_OUT_OF_RANGE);
    bad = attack_op(hero, a, DIR_NEUTRAL);
    CHECK_R(ops_check(&bad, &alice), OPR_OUT_OF_RANGE); /* not its own tile */
    bad = attack_op(hero, target, DIR_UP);
    da_push(&bad.values, 2);
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID); /* rolls: none or one per outcome */
    set_rolls(&bad, 5, 1, 0);
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID); /* 1d4 can't roll 5 */
    set_rolls(&bad, 2.5, 1, 0);
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    set_rolls(&bad, 3, 1, 0);
    CHECK_R(ops_check(&bad, &alice), OPR_OK);
    op_free(&bad);

    /* declared (phases.h): the slot is used and the tile marked (hollow until it resolves), nothing is rolled yet */
    CHECK_R(ops_check(&atk, &alice), OPR_OK);
    ops_apply(&atk);
    CHECK(atk.values.count == 0 && atk.ids.count == 0 && orc->health == 10 && wolf->health == 10);
    CHECK(hero->turnUsed == TURN_MAJOR && hero->stamina == 4); /* the Major slot; the test attack is free */
    CHECK(strstr(stub_last_log, "declares Test attack on ["));
    CHECK(gh->attackMarks.count == 1 && hex_eq(gh->attackMarks.items[0].tile, target) &&
          gh->attackMarks.items[0].dir == DIR_LEFT && gh->attackMarks.items[0].attacker == hero->id &&
          hex_eq(gh->attackMarks.items[0].from, a) && gh->attackMarks.items[0].pending);
    CHECK_R(ops_check(&atk, &alice), OPR_ACTION_USED); /* a Major attack can't use the Minor slot */
    /* the orc declares an attack back on its turn */
    game_next_turn();
    Op orc_atk = attack_op(orc, a, DIR_RIGHT);
    CHECK_R(ops_check(&orc_atk, &bob), OPR_OK);
    ops_apply(&orc_atk);
    CHECK(hero->health == 10 && gh->attackMarks.count == 2);

    /* resolving the hero: the host rolls; every character on the tile takes the damage of its outcome (a success);
     * the op carries the results for the players */
    game_next_turn();
    CHECK(gh->phase == PHASE_RESOLVE && gh->currentTurn == hero);
    Op res = { .type = OP_INIT_NEXT, .id = hero->id };
    ops_apply(&res);
    CHECK(res.values.count == 11 + 4 && res.values.items[0] == OP_ATTACK_ACTION && res.values.items[1] == ATTACK_TEST);
    CHECK(res.values.items[2] == target.row && res.values.items[3] == target.col && res.values.items[4] == DIR_LEFT);
    CHECK(res.values.items[5] == a.row && res.values.items[6] == a.col && res.values.items[10] == 2);
    CHECK(res.values.items[11] == orc->id && res.values.items[12] == OUTCOME_SUCCESS);
    CHECK(res.values.items[13] == wolf->id && res.values.items[14] == OUTCOME_SUCCESS);
    int dmg = (int)res.values.items[7];
    CHECK(dmg >= 1 && dmg <= 4 && orc->health == 10 - dmg && wolf->health == 10 - dmg && hero->health == 10);
    CHECK(strstr(stub_last_log, ": success, ") && strstr(stub_last_log, " damage, HP "));
    CHECK(!gh->attackMarks.items[0].pending && gh->attackMarks.items[1].pending && gh->currentTurn == orc);
    CHECK_R(ops_check(&res, &GM), OPR_STALE); /* the hero's resolution is over */

    /* a client applies the host's results as they are (the orc's attack scrapes) */
    Op res2 = { .type = OP_INIT_NEXT, .id = orc->id };
    double r2[] = { OP_ATTACK_ACTION, ATTACK_TEST, a.row, a.col, DIR_RIGHT, target.row, target.col, 3, 1, 0,
                    1, hero->id, OUTCOME_SCRAPE };
    for (size_t k = 0; k < sizeof(r2) / sizeof(r2[0]); k++) da_push(&res2.values, r2[k]);
    CHECK_R(ops_check(&res2, &GM), OPR_OK);
    res2.values.items[7] = 5; /* 1d4 can't roll 5 */
    CHECK_R(ops_check(&res2, &GM), OPR_INVALID);
    res2.values.items[7] = 3;
    res2.values.items[12] = OUTCOME_COUNT;
    CHECK_R(ops_check(&res2, &GM), OPR_INVALID);
    res2.values.items[12] = OUTCOME_SCRAPE;
    stub_client = true;
    ops_apply(&res2);
    stub_client = false;
    CHECK(hero->health == 9 && strstr(stub_last_log, ": scrape, 1 damage, HP 9/10") && gh->resolveDone);
    CHECK(!gh->attackMarks.items[1].pending);
    da_free(&res.values);
    da_free(&res2.values);

    /* the marks go when the next round's declaration starts */
    init_next();
    CHECK(gh->currentTurn == hero && gh->phase == PHASE_DECLARE && gh->attackMarks.count == 0);
    /* ...when the attacker is deleted, and when the initiative ends */
    ops_apply(&atk);
    game_next_turn();
    ops_apply(&orc_atk);
    CHECK(gh->attackMarks.count == 2);
    entity_delete(orc);
    CHECK(gh->attackMarks.count == 1 && gh->declared.count == 1);
    game_clear_initiative();
    CHECK(gh->attackMarks.count == 0 && gh->declared.count == 0);
    orc = add_character(target, 5, "Bob");
    orc->health = 10;

    /* outside initiative (test mode) it happens at once: the host rolls, the op carries the results */
    hero->turnUsed = 0;
    op_free(&atk);
    atk = attack_op(hero, target, DIR_LEFT);
    ops_apply(&atk);
    CHECK(atk.values.count == OUTCOME_COUNT + 2 && atk.values.items[0] >= 1 && atk.values.items[0] <= 4);
    CHECK(atk.ids.count == 2 && atk.ids.items[0] == wolf->id && atk.ids.items[1] == orc->id);
    CHECK(atk.values.items[OUTCOME_COUNT] == OUTCOME_SUCCESS && atk.values.items[OUTCOME_COUNT + 1] == OUTCOME_SUCCESS);
    CHECK(orc->health == 10 - (int)atk.values.items[0] && gh->attackMarks.count == 1 && !gh->attackMarks.items[0].pending);

    /* a client applies the host's rolls; HP may go below 0; the newest attack replaces the attacker's mark */
    hero->turnUsed = 0;
    wolf->health = 2;
    set_rolls(&atk, 3, 1, 0);
    stub_client = true;
    ops_apply(&atk);
    stub_client = false;
    CHECK(wolf->health == -1 && atk.values.items[0] == 3 && gh->attackMarks.count == 1);
    /* the client takes the host's outcomes as they are: the orc scrapes */
    atk.values.items[OUTCOME_COUNT + 1] = OUTCOME_SCRAPE;
    orc->health = 5;
    hero->turnUsed = 0;
    stub_client = true;
    ops_apply(&atk);
    stub_client = false;
    CHECK(orc->health == 4 && strstr(stub_last_log, ": scrape, 1 damage, HP 4/10") && wolf->health == -4);
    CHECK(strstr(stub_last_log, "HP 4/10"));

    /* a character without max HP has nothing to lose */
    orc->maxHealth = 0;
    orc->health = 0;
    hero->turnUsed = 0;
    ops_apply(&atk);
    CHECK(orc->health == 0 && strstr(stub_last_log, " damage (no HP)"));

    /* an empty tile: nobody is hurt */
    hero->turnUsed = 0;
    Op miss = attack_op(hero, empty, DIR_NEUTRAL);
    ops_apply(&miss);
    CHECK(strstr(stub_last_log, "Test attack on [") && strstr(stub_last_log, "] neutral, nobody there"));
    op_free(&miss);
    op_free(&atk);
    op_free(&orc_atk);
}

/* toggle entries (RADIAL_TOGGLE): a click switches one on or off and the menu stays open; the centre confirms */
static bool tog_any(const RadialTarget *t) { return (void)t, radial_toggled("t.a") || radial_toggled("t.b"); }

static void test_radial_toggle(void) {
    reset_table();
    static const RadialEntry toggles[] = {
        { .id = "t.a", .icon = "placeholder", .label = "A", .accent = HUD_ACCENT_BLUE, .kind = RADIAL_TOGGLE },
        { .id = "t.b", .icon = "placeholder", .label = "B", .accent = HUD_ACCENT_BLUE, .kind = RADIAL_TOGGLE },
    };
    static const RadialEntry ok = { .id = "t.ok", .icon = "placeholder", .label = "OK", .accent = HUD_ACCENT_BLUE,
                                    .kind = RADIAL_ACTION, .enabled_if = "any" };
    static const RadialMenu menus[] = { { "toggles", &ok, toggles, 2 } };
    static const RadialRule rules[] = { { "any", tog_any, "Choose one", "", NULL, 0 } };
    char err[128];
    CHECK(radial_config_check(menus, 1, rules, 1, err, sizeof(err)) == 0);
    radial_set_rules(rules, 1);
    radial_use_config(menus, 1);
    radial_set_event_handler(rad_record);
    RadialScreen scr = { 1000, 800, 1 };
    radial_set_screen(&scr);
    RadialTarget tg = { 3, 4 };

    CHECK(radial_open("toggles", &tg, 500, 400) && !radial_toggled("t.a") && !radial_toggled("t.b"));
    rad_settle();
    rad_nevents = 0;
    CHECK(rad_click("center") && radial_is_open() && rad_nevents == 0); /* the centre's rule: nothing is on */
    CHECK(rad_click("ring.1") && radial_is_open() && radial_toggled("t.a") && !radial_toggled("t.b") && rad_nevents == 0);
    CHECK(rad_click("ring.2") && rad_click("ring.1") && !radial_toggled("t.a") && radial_toggled("t.b")); /* off again */
    CHECK(rad_click("center") && rad_nevents == 2 && !strcmp(rad_events[0].id, "t.ok"));
    CHECK(radial_toggled("t.b")); /* still readable while it closes */
    rad_settle();
    CHECK(!radial_toggled("t.b"));
    /* a new menu starts with every toggle off */
    CHECK(radial_open("toggles", &tg, 500, 400) && !radial_toggled("t.b"));
    radial_close();
    rad_settle();
    radial_use_config(NULL, 0);
    radial_game_init();
}

/* Blocks (blocks.h): range, checks, the combined block on a tile, attacks against it, lifetime and the lock */
static Op block_op(const Entity *e, BlockAction a, Hex tile, int dirs) {
    return (Op){ .type = OP_BLOCK_ACTION, .id = e->id, .action = a, .tile = tile, .value = dirs };
}

static void test_block_actions(void) {
    reset_table();
    stub_client = false;
    Hex a = { 10, 10 };
    Entity *hero = add_character(a, 6, "Alice");
    Hex mid = hex_neighbor_raw(a, 2);
    Entity *orc = add_character(hex_neighbor_raw(mid, 2), 5, "Bob"); /* two tiles from the hero, past mid */
    Entity *ally = add_character(mid, 5, "Alice");
    OpAuthor alice = player("Alice"), bob = player("Bob");
    const int UP = DIR_BIT(DIR_UP), LEFT = DIR_BIT(DIR_LEFT), RIGHT = DIR_BIT(DIR_RIGHT);

    /* the table */
    for (int i = 0; i < BLOCK_COUNT; i++) CHECK(block_action_by_id(BLOCK_ACTIONS[i].id) == i);
    CHECK(block_action_by_id("attack.test") == -1 && block_action_by_id(NULL) == -1);
    CHECK(BLOCK_ACTIONS[BLOCK_TEST].range == 0 && BLOCK_ACTIONS[BLOCK_TEST_RANGE].range == 1);

    /* range: 0 = its own tiles, 1 = them and the tiles around */
    CHECK(block_in_range(hero, BLOCK_TEST, a) && !block_in_range(hero, BLOCK_TEST, mid));
    CHECK(block_in_range(hero, BLOCK_TEST_RANGE, a) && block_in_range(hero, BLOCK_TEST_RANGE, mid));
    CHECK(!block_in_range(hero, BLOCK_TEST_RANGE, orc->tile));
    TileSet range = { 0 };
    block_range(hero, BLOCK_TEST_RANGE, &range);
    int count = 0;
    for (int r = 0; r < 20; r++)
        for (int c = 0; c < 20; c++) count += ts_has(&range, (Hex){ r, c });
    CHECK(count == 7);
    ts_free(&range);

    /* checks */
    Op blk = block_op(hero, BLOCK_TEST, a, UP | LEFT);
    CHECK_R(ops_check(&blk, &alice), OPR_NOT_IN_COMBAT);
    Entity *order[3] = { hero, orc, ally };
    double values[3] = { 0.9, 0.5, 0.1 };
    game_initiative_list(order, values, 3);
    game_next_turn();
    CHECK(gh->currentTurn == hero);
    CHECK_R(ops_check(&blk, &bob), OPR_NOT_YOURS);
    Op bad = blk;
    bad.value = 0;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID); /* at least one direction */
    bad.value = DIR_BIT(DIR_NEUTRAL);
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID); /* neutral is always blocked, not chosen */
    bad = blk;
    bad.action = BLOCK_COUNT;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    bad = block_op(hero, BLOCK_TEST, mid, UP);
    CHECK_R(ops_check(&bad, &alice), OPR_OUT_OF_RANGE);

    /* a block on its own tile: up and left (and neutral), BV 2 */
    CHECK_R(ops_check(&blk, &alice), OPR_OK);
    ops_apply(&blk);
    CHECK(gh->blocks.count == 1 && hero->turnUsed == TURN_MAJOR && gh->blocks.items[0].occupied);
    CHECK(strstr(stub_last_log, "Test block on [10|10]: up, left and neutral, BV 2"));
    int dirs, bv;
    CHECK(block_on_tile(a, &dirs, &bv) && dirs == (UP | LEFT) && bv == 2 && !block_on_tile(mid, &dirs, &bv));
    /* a big character blocks all of its tiles */
    hero->turnUsed = 0;
    ally->size = SIZE_GIGANTIC;
    ally->turnUsed = 0;
    gh->testMode = true; /* not its turn */
    Op big = block_op(ally, BLOCK_TEST, mid, RIGHT);
    CHECK_R(ops_check(&big, &alice), OPR_OK);
    ops_apply(&big);
    CHECK(gh->blocks.count == 8 && strstr(stub_last_log, "on its 7 tiles: right and neutral"));
    /* several blocks on a tile: the directions combine, the highest BV applies */
    CHECK(block_on_tile(a, &dirs, &bv) && dirs == (UP | LEFT | RIGHT) && bv == 2);
    TileBlock low = { .tile = a, .dirs = UP, .value = -1, .blocker = orc->id, .occupied = false };
    da_push(&gh->blocks, low);
    CHECK(block_on_tile(a, &dirs, &bv) && bv == 2);
    gh->testMode = false;
    ally->size = SIZE_NORMAL;
    blocks_clear();

    /* attacks against a block: the right direction misses (BV 2 >= AV 0), another one succeeds */
    TileBlock b = { .tile = orc->tile, .dirs = UP, .value = 2, .blocker = 999, .occupied = true };
    da_push(&gh->blocks, b);
    CHECK(attack_resolve(orc, hex_neighbor_raw(orc->tile, 0), orc->tile, DIR_UP, 0) == OUTCOME_MISS);
    CHECK(attack_resolve(orc, hex_neighbor_raw(orc->tile, 0), orc->tile, DIR_NEUTRAL, 0) == OUTCOME_MISS); /* neutral is always covered */
    CHECK(attack_resolve(orc, hex_neighbor_raw(orc->tile, 0), orc->tile, DIR_LEFT, 0) == OUTCOME_SUCCESS);
    gh->blocks.items[0].value = -1; /* BV below the AV: a scrape */
    CHECK(attack_resolve(orc, hex_neighbor_raw(orc->tile, 0), orc->tile, DIR_UP, 0) == OUTCOME_SCRAPE);
    blocks_clear();

    /* through the ops: the hero blocks the ally's tile (not its own) up, at once for the whole round (phases.h) */
    hero->turnUsed = 0;
    Op guard = block_op(hero, BLOCK_TEST_RANGE, mid, UP);
    CHECK_R(ops_check(&guard, &alice), OPR_OK);
    ops_apply(&guard);
    CHECK(gh->blocks.count == 1 && !gh->blocks.items[0].occupied && strstr(stub_last_log, "Test block (range 1) on ["));
    /* the orc declares attacks on it up and (test mode: a second Major) left */
    game_next_turn();
    CHECK(gh->currentTurn == orc);
    Op hit = { .type = OP_ATTACK_ACTION, .id = orc->id, .action = ATTACK_TEST, .tile = mid, .value = DIR_UP };
    CHECK_R(ops_check(&hit, &bob), OPR_OK);
    ops_apply(&hit);
    hit.value = DIR_LEFT;
    gh->testMode = true;
    CHECK_R(ops_check(&hit, &bob), OPR_OK);
    ops_apply(&hit);
    gh->testMode = false;
    CHECK(ally->health == 10 && gh->blockLocks.count == 0);
    /* resolving: up misses; left is in another direction, a success, and the hero can't block that tile next round */
    to_resolution();
    init_next(); /* the hero: its block needs nothing */
    CHECK(gh->currentTurn == orc);
    Op res = { .type = OP_INIT_NEXT, .id = orc->id };
    ops_apply(&res);
    CHECK(res.values.count == 26 && res.values.items[10] == 1 && res.values.items[11] == ally->id);
    CHECK(res.values.items[12] == OUTCOME_MISS && res.values.items[24] == ally->id && res.values.items[25] == OUTCOME_SUCCESS);
    CHECK(ally->health < 10 && gh->blockLocks.count == 1 && gh->blockLocks.items[0].blocker == hero->id);
    da_free(&res.values);
    CHECK(gh->blocks.count == 1); /* still there until the next round */

    /* the next round: the block is gone, the tile is locked (also in test mode), other tiles are not */
    init_next();
    CHECK(gh->resolveDone);
    init_next();
    CHECK(gh->currentTurn == hero && gh->phase == PHASE_DECLARE && gh->blocks.count == 0);
    CHECK_R(ops_check(&guard, &alice), OPR_BLOCK_LOCKED);
    gh->testMode = true;
    CHECK_R(ops_check(&guard, &alice), OPR_BLOCK_LOCKED); /* test mode keeps the lock */
    gh->testMode = false;
    Op elsewhere = block_op(hero, BLOCK_TEST_RANGE, hex_neighbor_raw(a, 0), UP);
    CHECK_R(ops_check(&elsewhere, &alice), OPR_OK);
    hero->tile = mid; /* standing on it lifts the lock */
    CHECK_R(ops_check(&guard, &alice), OPR_OK);
    hero->tile = a;
    /* the round after: the lock is over */
    next_round();
    CHECK(gh->currentTurn == hero && gh->blockLocks.count == 0);
    CHECK_R(ops_check(&guard, &alice), OPR_OK);

    /* blocks stay when the blocker moves away, and go when it is deleted or the initiative ends */
    ops_apply(&guard);
    hero->tile = hex_neighbor_raw(a, 5);
    CHECK(block_on_tile(mid, &dirs, &bv));
    hero->tile = a;
    game_clear_initiative();
    CHECK(gh->blocks.count == 0 && gh->blockLocks.count == 0);

    /* outside initiative (test mode): a new block replaces the blocker's earlier ones and ends its locks */
    gh->testMode = true;
    hero->turnUsed = 0;
    ops_apply(&guard);
    BlockLock lock = { .tile = hex_neighbor_raw(a, 3), .blocker = hero->id, .armed = false };
    da_push(&gh->blockLocks, lock);
    Op again = block_op(hero, BLOCK_TEST, a, LEFT);
    CHECK_R(ops_check(&again, &alice), OPR_OK);
    ops_apply(&again);
    CHECK(gh->blocks.count == 1 && hex_eq(gh->blocks.items[0].tile, a) && gh->blockLocks.count == 0);
    entity_delete(hero);
    CHECK(gh->blocks.count == 0);
    gh->testMode = false;
    op_free(&hit);
}

/* Dodges (dodges.h) and the Evasion Threshold: the action, its checks, the roll, the direction of the step per
 * attacker, attacks on the tile left (alone and with a block), the lock, lifetime */
static void test_dodge_actions(void) {
    reset_table();
    stub_client = false;
    Hex a = { 10, 10 };
    Entity *hero = add_character(a, 6, "Alice");
    hero->attr[ATTR_AGI] = 2;
    hero->maxStamina = hero->stamina = 8;
    Hex orc_at = hex_neighbor_raw(a, 5); /* the hero's tile is the orc's neighbour in direction 2 */
    Entity *orc = add_character(orc_at, 5, "Bob");
    OpAuthor alice = player("Alice"), bob = player("Bob");

    /* the row: Notion's Dodge */
    CHECK(dodge_action_by_id("dodge") == DODGE_BASIC && dodge_action_by_id("block.test") == -1 &&
          dodge_action_by_id(NULL) == -1);
    const DodgeActionDef *def = &DODGE_ACTIONS[DODGE_BASIC];
    CHECK(def->slot == SLOT_MAJOR && def->stamina == 2 && def->dice == 1 && def->sides == 8 && def->attr == ATTR_AGI);
    CHECK(hero->evasion == EVASION_DEFAULT && EVASION_DEFAULT == 3);

    /* range: the free neighbours, not its own tile, not the orc's (a Normal character fills a tile) */
    TileSet range = { 0 };
    dodge_range(hero, DODGE_BASIC, &range);
    int count = 0;
    for (int r = 0; r < 20; r++)
        for (int c = 0; c < 20; c++) count += ts_has(&range, (Hex){ r, c });
    CHECK(count == 5 && !ts_has(&range, a) && !ts_has(&range, orc_at));
    ts_free(&range);
    CHECK(dodge_in_range(hero, DODGE_BASIC, hex_neighbor_raw(a, 2)));
    CHECK(!dodge_in_range(hero, DODGE_BASIC, hex_neighbor_raw(hex_neighbor_raw(a, 2), 2)));

    /* the roll: 1d8 */
    bool low = false, high = false;
    for (int i = 0; i < 400; i++) {
        int r = dodge_roll(DODGE_BASIC);
        CHECK(dodge_roll_ok(DODGE_BASIC, r));
        low |= r == 1, high |= r == 8;
    }
    CHECK(low && high && !dodge_roll_ok(DODGE_BASIC, 0) && !dodge_roll_ok(DODGE_BASIC, 9));
    CHECK(dodge_value(hero, DODGE_BASIC, 4) == 6); /* + AGI */

    /* the direction of the step, as the orc sees it: away = up, beside it = left / right, toward it = none */
    CHECK(dodge_dir(orc_at, a, 1) == DIR_UP && dodge_dir(orc_at, a, 2) == DIR_UP && dodge_dir(orc_at, a, 3) == DIR_UP);
    CHECK(dodge_dir(orc_at, a, 5) == DIR_COUNT);
    int d0 = dodge_dir(orc_at, a, 0), d4 = dodge_dir(orc_at, a, 4);
    CHECK((d0 == DIR_LEFT && d4 == DIR_RIGHT) || (d0 == DIR_RIGHT && d4 == DIR_LEFT));
    Hex side[6]; /* the same tile as the attack's direction */
    CHECK(attack_dir_tiles(orc_at, a, (AttackDir)d0, side) == 1 && hex_eq(side[0], hex_neighbor_raw(a, 0)));

    /* checks */
    Hex away = hex_neighbor_raw(a, 2);
    Op dg = { .type = OP_DODGE_ACTION, .id = hero->id, .action = DODGE_BASIC, .tile = away };
    CHECK_R(ops_check(&dg, &alice), OPR_NOT_IN_COMBAT);
    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    game_next_turn();
    CHECK(gh->currentTurn == hero);
    CHECK_R(ops_check(&dg, &bob), OPR_NOT_YOURS);
    Op bad = dg;
    bad.tile = hex_neighbor_raw(away, 2);
    CHECK_R(ops_check(&bad, &alice), OPR_OUT_OF_RANGE);
    bad = dg;
    bad.tile = orc_at;
    CHECK_R(ops_check(&bad, &alice), OPR_OUT_OF_RANGE); /* no room there */
    bad = dg;
    bad.value = 9;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID); /* not a d8 */
    bad.value = 8;
    CHECK_R(ops_check(&bad, &alice), OPR_OK);
    bad = dg;
    bad.action = DODGE_COUNT;
    CHECK_R(ops_check(&bad, &alice), OPR_INVALID);
    hero->stamina = 1;
    CHECK_R(ops_check(&dg, &alice), OPR_NO_STAMINA);
    hero->stamina = 8;

    /* the dodge: the host rolls, the hero moves and leaves its dodge on the tile it left */
    CHECK_R(ops_check(&dg, &alice), OPR_OK);
    ops_apply(&dg);
    CHECK(dodge_roll_ok(DODGE_BASIC, dg.value) && hex_eq(hero->tile, away) && hero->stamina == 6);
    CHECK((hero->turnUsed & TURN_MAJOR) && (hero->turnUsed & TURN_MOVED));
    CHECK(gh->dodges.count == 1 && gh->dodges.items[0].dodger == hero->id && gh->dodges.items[0].nfrom == 1 &&
          hex_eq(gh->dodges.items[0].from[0], a) && gh->dodges.items[0].step == 2 &&
          gh->dodges.items[0].value == dg.value + 2);
    char want[96];
    snprintf(want, sizeof(want), "Dodge from [10|10] to [%d|%d], DV %d (1d8: %d, AGI 2), stamina 6/8", away.row,
             away.col, dg.value + 2, dg.value);
    CHECK(strstr(stub_last_log, want));
    CHECK(dodge_find(hero, a) == &gh->dodges.items[0] && !dodge_find(hero, away) && !dodge_find(orc, a));
    CHECK_R(ops_check(&dg, &alice), OPR_ACTION_USED);
    /* a client applies the host's roll */
    hero->tile = a;
    hero->turnUsed = 0;
    dg.value = 5;
    stub_client = true;
    ops_apply(&dg);
    stub_client = false;
    CHECK(gh->dodges.count == 2 && gh->dodges.items[1].value == 7 && hex_eq(hero->tile, away));
    da_remove_at(&gh->dodges, 0);

    /* attacks on the tile it left meet the dodge (DV 7 >= AV 0 + ET 3: won; the step is up for the orc) */
    uint32_t ids[8];
    int outcomes[8];
    int n = attack_targets(attack_origin(orc, a), a, DIR_NEUTRAL, 0, ids, outcomes, 8);
    CHECK(n == 1 && ids[0] == hero->id && outcomes[0] == OUTCOME_MISS);     /* won, another direction */
    n = attack_targets(attack_origin(orc, a), a, DIR_UP, 0, ids, outcomes, 8);
    CHECK(n == 1 && outcomes[0] == OUTCOME_SCRAPE);                           /* won, the same direction */
    gh->dodges.items[0].value = 2;                                              /* lost: 2 < 0 + 3 */
    CHECK(attack_resolve(hero, orc_at, a, DIR_NEUTRAL, 0) == OUTCOME_SCRAPE); /* lost, another direction */
    CHECK(attack_resolve(hero, orc_at, a, DIR_UP, 0) == OUTCOME_SUCCESS);     /* lost, the same direction */
    hero->evasion = 0;                                                          /* 2 >= 0 + 0: won */
    CHECK(attack_resolve(hero, orc_at, a, DIR_UP, 0) == OUTCOME_SCRAPE);
    hero->evasion = 3;
    /* the tile it moved to: no dodge there */
    CHECK(attack_resolve(hero, hex_neighbor_raw(away, 2), away, DIR_UP, 0) == OUTCOME_SUCCESS);
    n = attack_targets(attack_origin(orc, away), away, DIR_UP, 0, ids, outcomes, 8);
    CHECK(n == 1 && outcomes[0] == OUTCOME_SUCCESS);

    /* a block on the tile as well: the better for the defender */
    gh->dodges.items[0].value = 7;
    TileBlock b = { .tile = a, .dirs = DIR_BIT(DIR_UP), .value = 2, .blocker = 999, .occupied = false };
    da_push(&gh->blocks, b);
    CHECK(attack_resolve(hero, orc_at, a, DIR_UP, 0) == OUTCOME_MISS);      /* block: miss, dodge: scrape */
    CHECK(attack_resolve(hero, orc_at, a, DIR_LEFT, 0) == OUTCOME_MISS);    /* block: success, dodge: miss */
    gh->dodges.items[0].value = 2;
    CHECK(attack_resolve(hero, orc_at, a, DIR_LEFT, 0) == OUTCOME_SCRAPE);  /* block: success, dodge: scrape */
    CHECK(attack_resolve(hero, orc_at, a, DIR_UP, 0) == OUTCOME_MISS);      /* block: miss, dodge: success */

    /* the failed block's lock: not when the dodge saved everyone hit */
    int rolled[OUTCOME_COUNT] = { 3, 1, 0 };
    uint32_t hit[1] = { hero->id };
    int scraped[1] = { OUTCOME_SCRAPE }, through[1] = { OUTCOME_SUCCESS };
    gh->testMode = true;
    hero->health = 10;
    attack_apply(orc, ATTACK_TEST, a, DIR_LEFT, rolled, hit, scraped, 1);
    CHECK(gh->blockLocks.count == 0 && hero->health == 9);
    CHECK(strstr(stub_last_log, " (dodged up, DV 2 against AV 0 + ET 3): scrape, 1 damage, HP 9/10"));
    attack_apply(orc, ATTACK_TEST, a, DIR_LEFT, rolled, hit, through, 1);
    CHECK(gh->blockLocks.count == 1 && hero->health == 6);
    gh->testMode = false;
    blocks_clear();

    /* a step toward the attacker matches no attack direction: every attack is in "another" one */
    gh->dodges.items[0].step = 5;
    for (int d = 0; d < DIR_COUNT; d++) {
        gh->dodges.items[0].value = 7;
        CHECK(attack_resolve(hero, orc_at, a, (AttackDir)d, 0) == OUTCOME_MISS);
        gh->dodges.items[0].value = 2;
        CHECK(attack_resolve(hero, orc_at, a, (AttackDir)d, 0) == OUTCOME_SCRAPE);
    }
    gh->dodges.items[0].step = 2;

    /* lifetime: through the resolution; the next round's declaration ends it */
    to_resolution();
    CHECK(gh->dodges.count == 1);
    next_round();
    CHECK(gh->currentTurn == hero && gh->dodges.count == 0 && !hero->hasShown);
    /* the initiative ending, too */
    hero->tile = a;
    ops_apply(&dg);
    CHECK(gh->dodges.count == 1);
    game_clear_initiative();
    CHECK(gh->dodges.count == 0);

    /* outside initiative (test mode): the next dodge replaces the earlier one; deleting the dodger ends it */
    gh->testMode = true;
    hero->tile = a;
    hero->turnUsed = 0;
    CHECK_R(ops_check(&dg, &alice), OPR_OK);
    ops_apply(&dg);
    Op back = dg;
    back.tile = a;
    hero->turnUsed = 0;
    CHECK_R(ops_check(&back, &alice), OPR_OK);
    ops_apply(&back);
    CHECK(gh->dodges.count == 1 && hex_eq(gh->dodges.items[0].from[0], away) && gh->dodges.items[0].step == 5);
    hero->stamina = 0; /* test mode: stamina never blocks, and stays at 0 */
    hero->turnUsed = 0;
    CHECK_R(ops_check(&dg, &alice), OPR_OK);
    ops_apply(&dg);
    CHECK(hero->stamina == 0);
    entity_delete(hero);
    CHECK(gh->dodges.count == 0);
    gh->testMode = false;
}

/* The phases of a round (phases.h): the order, planned tiles, the round-wide footprint, taking back, who steps */
static void test_phases(void) {
    reset_table();
    stub_client = false;
    Hex a = { 10, 10 }, dest = steps_dir(a, 0, 3);
    Entity *hero = add_character(a, 6, "Alice");
    Entity *orc = add_character((Hex){ 3, 3 }, 5, "Bob");
    snprintf(hero->name, sizeof(hero->name), "Mao");
    snprintf(orc->name, sizeof(orc->name), "Grak");
    hero->maxStamina = hero->stamina = 8;
    OpAuthor alice = player("Alice"), bob = player("Bob");
    char label[CHAR_NAME_MAX + 48];

    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    CHECK(!phases_label(label, sizeof(label))); /* the first turn has not started */
    init_next();
    CHECK(gh->currentTurn == hero && gh->phase == PHASE_DECLARE);
    CHECK(phases_label(label, sizeof(label)) && !strcmp(label, "DECLARATION · Mao"));

    /* a declared Walk: the planned tile is where it ends, the token stays where it stood */
    Op walk = action_op(hero, MOVE_WALK, dest);
    CHECK_R(ops_check(&walk, &alice), OPR_OK);
    ops_apply(&walk);
    CHECK(hex_eq(hero->tile, dest) && hero->hasShown && hex_eq(hero->shown, a) && strstr(stub_last_log, "declares Walk"));
    CHECK(phases_shown_on(hero, a) && !phases_shown_on(hero, dest) && phases_has_declared(hero->id));
    /* the round-wide footprint: start and end, and the tiles passed in the middle */
    CHECK(phases_presence(hero, a) == PRESENCE_STOP && phases_presence(hero, dest) == PRESENCE_STOP);
    CHECK(phases_presence(hero, steps_dir(a, 0, 1)) == PRESENCE_PASSED);
    CHECK(phases_presence(hero, steps_dir(a, 0, 2)) == PRESENCE_PASSED);
    CHECK(phases_presence(hero, steps_dir(a, 3, 1)) == PRESENCE_NONE);
    CHECK(phases_presence(orc, orc->tile) == PRESENCE_STOP); /* where it stays */

    /* later declarations start from the planned tile; taking back refunds the slot, stamina and tile */
    Op step = action_op(hero, MOVE_STEP, steps_dir(dest, 0, 1));
    CHECK_R(ops_check(&step, &alice), OPR_OK);
    ops_apply(&step);
    CHECK(hero->stamina == 7 && hex_eq(hero->tile, steps_dir(dest, 0, 1)) && hero->turnUsed == TURN_ALL);
    Op back = { .type = OP_TAKE_BACK, .id = hero->id };
    CHECK_R(ops_check(&back, &bob), OPR_NOT_YOURS);
    CHECK_R(ops_check(&back, &alice), OPR_OK);
    ops_apply(&back);
    CHECK(hero->stamina == 8 && hex_eq(hero->tile, dest) && hero->turnUsed == (TURN_MAJOR | TURN_MOVED));
    CHECK(hero->hasShown && hex_eq(back.tile, dest) && back.value == 8 && strstr(stub_last_log, "takes back Step"));
    /* a block and an attack go too */
    hero->turnUsed = 0;
    Op blk = block_op(hero, BLOCK_TEST, dest, DIR_BIT(DIR_UP));
    ops_apply(&blk);
    CHECK(gh->blocks.count == 1);
    ops_apply(&back);
    CHECK(gh->blocks.count == 0 && hero->turnUsed == 0);
    Op hatk = attack_op(hero, steps_dir(dest, 0, 1), DIR_NEUTRAL);
    ops_apply(&hatk);
    CHECK(gh->attackMarks.count == 1 && gh->attackMarks.items[0].pending);
    ops_apply(&back);
    CHECK(gh->attackMarks.count == 0);
    hero->turnUsed = TURN_MAJOR | TURN_MOVED;
    /* a client is told what to go back to (it may have joined this round and know no declarations) */
    ops_apply(&step);
    Op told = { .type = OP_TAKE_BACK, .id = hero->id, .tile = dest, .value = 8, .action = TURN_MAJOR | TURN_MOVED };
    phases_clear_of(hero->id); /* it knows nothing */
    stub_client = true;
    ops_apply(&told);
    stub_client = false;
    CHECK(hex_eq(hero->tile, dest) && hero->stamina == 8 && hero->turnUsed == (TURN_MAJOR | TURN_MOVED));
    ops_apply(&walk); /* declared again for the rest of the test (the start is the planned tile now: a no-op path) */
    phases_clear_of(hero->id);
    hero->tile = a;
    hero->hasShown = false;
    hero->turnUsed = 0;
    ops_apply(&walk);
    CHECK(phases_presence(hero, steps_dir(a, 0, 1)) == PRESENCE_PASSED);

    /* a player ends its own declaring turn, then can't take back any more */
    Op nx = { .type = OP_INIT_NEXT, .id = hero->id };
    CHECK_R(ops_check(&nx, &bob), OPR_NOT_YOUR_TURN);
    CHECK_R(ops_check(&nx, &alice), OPR_OK);
    ops_apply(&nx);
    CHECK(gh->currentTurn == orc && gh->phase == PHASE_DECLARE);
    CHECK_R(ops_check(&back, &alice), OPR_NOT_YOUR_TURN);

    /* the orc declares attacks on a tile the hero passes, its start, a tile beside the way and its end */
    Hex at[4] = { steps_dir(a, 0, 1), a, steps_dir(a, 3, 1), dest };
    gh->testMode = true; /* four Major actions */
    for (int k = 0; k < 4; k++) {
        Op o = attack_op(orc, at[k], DIR_NEUTRAL);
        ops_apply(&o);
        op_free(&o);
    }
    gh->testMode = false;
    CHECK(hero->health == 10 && gh->attackMarks.count == 4);
    nx.id = orc->id;
    CHECK_R(ops_check(&nx, &bob), OPR_OK);
    ops_apply(&nx);

    /* the resolution from the top; only the GM steps it */
    CHECK(gh->phase == PHASE_RESOLVE && gh->currentTurn == hero);
    CHECK(phases_label(label, sizeof(label)) && !strcmp(label, "RESOLUTION · Mao"));
    nx.id = hero->id;
    CHECK_R(ops_check(&nx, &alice), OPR_GM_ONLY);
    CHECK_R(ops_check(&step, &alice), OPR_RESOLVING);
    init_next(); /* the hero's Walk: the token goes to where it stands */
    CHECK(!hero->hasShown && hex_eq(hero->tile, dest) && strstr(stub_last_log, "Mao: Walk to [") && gh->currentTurn == orc);
    Op res = { .type = OP_INIT_NEXT, .id = orc->id };
    ops_apply(&res);
    /* passed: a scrape; the start and the end: the normal result (a success); beside the way: nobody */
    int k = 0, n[4] = { -1, -1, -1, -1 }, out[4] = { -1, -1, -1, -1 }, idx = 0;
    while (k < res.values.count && idx < 4) {
        const double *v = res.values.items + k;
        CHECK(v[0] == OP_ATTACK_ACTION);
        n[idx] = (int)v[10];
        if (n[idx] > 0) out[idx] = (int)v[12];
        k += 11 + 2 * n[idx];
        idx++;
    }
    CHECK(idx == 4 && k == res.values.count);
    CHECK(n[0] == 1 && out[0] == OUTCOME_SCRAPE && n[1] == 1 && out[1] == OUTCOME_SUCCESS);
    CHECK(n[2] == 0 && n[3] == 1 && out[3] == OUTCOME_SUCCESS && hero->health < 10);
    CHECK(gh->resolveDone && phases_label(label, sizeof(label)) && !strcmp(label, "RESOLUTION · done"));
    da_free(&res.values);
    /* malformed results are refused */
    double junk[] = { OP_ATTACK_ACTION, ATTACK_TEST, 1, 1, DIR_UP, 1, 1, 1, 1, 0, 3, 7, 0 }; /* 3 hit, 1 given */
    CHECK(!phases_results_ok(junk, 13) && !phases_results_ok(junk, 2) && phases_results_ok(junk, 0));
    double unknown[] = { OP_SET_NAME, 0 };
    CHECK(!phases_results_ok(unknown, 2));

    /* the next round: everything of the last one goes */
    init_next();
    CHECK(gh->phase == PHASE_DECLARE && gh->currentTurn == hero && hero->turnUsed == 0);
    CHECK(gh->declared.count == 0 && gh->attackMarks.count == 0 && !phases_has_declared(orc->id));
    CHECK(phases_presence(hero, a) == PRESENCE_NONE);

    /* removed from initiative: the last declarer -> the resolution starts; the last to resolve -> done */
    game_next_turn();
    CHECK(gh->currentTurn == orc);
    game_remove_from_initiative(orc);
    CHECK(gh->phase == PHASE_RESOLVE && gh->currentTurn == hero && !gh->resolveDone);
    game_initiative_list(order, values, 2);
    CHECK(gh->phase == PHASE_RESOLVE && gh->currentTurn == hero); /* joining keeps the phase and the turn */
    to_resolution();
    init_next();
    CHECK(gh->currentTurn == orc);
    game_remove_from_initiative(orc);
    CHECK(gh->currentTurn == hero && gh->resolveDone);
    game_clear_initiative();
    CHECK(gh->phase == PHASE_DECLARE && !gh->resolveDone && gh->declared.count == 0);

    /* outside initiative actions happen at once */
    hero->turnUsed = 0;
    Op now = action_op(hero, MOVE_STEP, steps_dir(hero->tile, 0, 1));
    ops_apply(&now);
    CHECK(!hero->hasShown && gh->declared.count == 0 && hex_eq(hero->tile, now.tile));
    op_free(&walk);
    op_free(&step);
}

/* The Evasion Threshold stat: new characters 3, OP_SET_STATS, spawn specs (snapshots, undo) */
static void test_evasion_stat(void) {
    reset_table();
    Entity *e = add_character((Hex){ 4, 4 }, 5, "Alice");
    CHECK(e->evasion == 3);
    OpAuthor alice = player("Alice");
    Op st = { .type = OP_SET_STATS, .statMask = STAT_EVASION, .evasion = 5 };
    da_push(&st.ids, e->id);
    CHECK_R(ops_check(&st, &alice), OPR_GM_ONLY);
    CHECK_R(ops_check(&st, &GM), OPR_OK);
    ops_apply(&st);
    CHECK(e->evasion == 5 && e->speed == 5 && e->maxHealth == 10); /* nothing else changes */
    st.evasion = EVASION_MAX + 1;
    CHECK_R(ops_check(&st, &GM), OPR_INVALID);
    st.evasion = -1;
    CHECK_R(ops_check(&st, &GM), OPR_INVALID);
    op_free(&st);
    /* attributes don't change it */
    Op agi = { .type = OP_SET_STATS, .statMask = STAT_AGI, .attr = { 0, 3, 0, 0 } };
    da_push(&agi.ids, e->id);
    ops_apply(&agi);
    CHECK(e->evasion == 5);
    op_free(&agi);
    /* a spawn keeps the spec's ET */
    EntitySpec s = op_spec_from_entity(e);
    CHECK(s.evasion == 5);
    Op sp = { .type = OP_SPAWN };
    da_push(&sp.specs, s);
    CHECK_R(ops_check(&sp, &GM), OPR_OK);
    ops_apply(&sp);
    CHECK(gh->entities.count == 2 && gh->entities.items[1]->evasion == 5);
    sp.specs.items[0].evasion = EVASION_MAX + 1;
    CHECK_R(ops_check(&sp, &GM), OPR_INVALID);
    op_free(&sp);
}

static void test_radial_config(void) {
    char err[160];
    int nr;
    const RadialRule *rules = radial_game_rules(&nr);
    CHECK(radial_config_check(RADIAL_MENUS, RADIAL_NMENUS, rules, nr, err, sizeof(err)) == 0);

    static const RadialEntry one[] = { { .id = "x", .icon = "i", .kind = RADIAL_ACTION } };
    static const RadialEntry twice[] = { { .id = "x", .icon = "i" }, { .id = "x", .icon = "i" } };
    static const RadialEntry no_id[] = { { .icon = "i" } };
    static const RadialEntry no_icon[] = { { .id = "x" } };
    static const RadialEntry bad_rule[] = { { .id = "x", .icon = "i", .enabled_if = "!nope" } };
    static const RadialEntry bad_kind[] = { { .id = "x", .icon = "i", .kind = RADIAL_KIND_COUNT } };
    static const RadialEntry bad_accent[] = { { .id = "x", .icon = "i", .accent = HUD_ACCENT_COUNT } };
    static const RadialEntry empty_sub[] = { { .id = "x", .icon = "i", .kind = RADIAL_SUBMENU } }; /* placeholder */
    static const RadialEntry zero_kids[] = { { .id = "x", .icon = "i", .kind = RADIAL_SUBMENU, .children = one } };
    static const RadialEntry action_kids[] = { { .id = "x", .icon = "i", RADIAL_CHILDREN(one) } };
    static const RadialEntry nested_twice[] = { { .id = "x", .icon = "i", .kind = RADIAL_SUBMENU, RADIAL_CHILDREN(one) } };
    static const RadialEntry too_many[RADIAL_MAX_ENTRIES + 1];
    static const RadialEntry center_sub = { .id = "c", .icon = "i", .kind = RADIAL_SUBMENU, RADIAL_CHILDREN(one) };
#define M(entries) { { "m", NULL, entries, (int)(sizeof(entries) / sizeof(entries[0])) } }
    const RadialMenu m_ok[] = M(one), m_twice[] = M(twice), m_no_id[] = M(no_id), m_no_icon[] = M(no_icon);
    const RadialMenu m_rule[] = M(bad_rule), m_kind[] = M(bad_kind), m_accent[] = M(bad_accent);
    const RadialMenu m_empty[] = M(empty_sub), m_kids[] = M(action_kids), m_many[] = M(too_many);
    const RadialMenu m_nested[] = M(nested_twice); /* "x" again inside its own submenu */
    const RadialMenu m_zero_kids[] = M(zero_kids), m_no_entries[] = { { "m", NULL, one, 0 } };
#undef M
    const RadialMenu m_center[] = { { "m", &center_sub, one, 1 } };
    const RadialMenu m_two[] = { { "m", NULL, one, 1 }, { "m", NULL, one, 1 } };
    CHECK(radial_config_check(m_ok, 1, rules, nr, err, sizeof(err)) == 0);
    CHECK(radial_config_check(m_twice, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "twice"));
    CHECK(radial_config_check(m_nested, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "twice"));
    CHECK(radial_config_check(m_no_id, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "id"));
    CHECK(radial_config_check(m_no_icon, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "icon"));
    CHECK(radial_config_check(m_rule, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "rule"));
    CHECK(radial_config_check(m_kind, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "kind"));
    CHECK(radial_config_check(m_accent, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "accent"));
    CHECK(radial_config_check(m_empty, 1, rules, nr, err, sizeof(err)) == 0);
    CHECK(radial_config_check(m_zero_kids, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "entries"));
    CHECK(radial_config_check(m_no_entries, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "entries"));
    CHECK(radial_config_check(m_kids, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "children"));
    CHECK(radial_config_check(m_many, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "entries"));
    CHECK(radial_config_check(m_center, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "centre"));
    CHECK(radial_config_check(m_two, 2, rules, nr, err, sizeof(err)) != 0 && strstr(err, "twice"));
    CHECK(radial_config_check(m_ok, 0, rules, nr, err, sizeof(err)) != 0);

    /* depth: RADIAL_MAX_DEPTH submenu levels below the top are fine, one more is not */
    RadialEntry chain[RADIAL_MAX_DEPTH + 2];
    char ids[RADIAL_MAX_DEPTH + 2][8];
    for (int i = 0; i < RADIAL_MAX_DEPTH + 2; i++) {
        snprintf(ids[i], sizeof(ids[i]), "d%d", i);
        chain[i] = (RadialEntry){ .id = ids[i], .icon = "i", .kind = RADIAL_SUBMENU, .children = &chain[i + 1],
                                  .nchildren = 1 };
    }
    chain[RADIAL_MAX_DEPTH + 1] = (RadialEntry){ .id = ids[RADIAL_MAX_DEPTH + 1], .icon = "i" };
    const RadialMenu deep[] = { { "m", NULL, chain, 1 } };
    CHECK(radial_config_check(deep, 1, rules, nr, err, sizeof(err)) != 0 && strstr(err, "deeper"));
    chain[RADIAL_MAX_DEPTH] = (RadialEntry){ .id = ids[RADIAL_MAX_DEPTH], .icon = "i" };
    CHECK(radial_config_check(deep, 1, rules, nr, err, sizeof(err)) == 0);

    /* segment geometry: 0 at the top, clockwise */
    CHECK(radial_segment_at(4, 0, -10) == 0 && radial_segment_at(4, 10, 0) == 1);
    CHECK(radial_segment_at(4, 0, 10) == 2 && radial_segment_at(4, -10, 0) == 3);
    CHECK(radial_segment_at(1, 3, 7) == 0 && radial_segment_at(6, 1, -10) == 0);
    float a0, a1;
    radial_segment_angles(0, 4, &a0, &a1);
    CHECK(near(a0, -135, 0.01f) && near(a1, -45, 0.01f));
}

/* the GM's "Create character" on an empty tile starts creation with the tile chosen */
static void test_create_character_menu(void) {
    reset_table();
    stub_client = false;
    const RadialMenu *tile = NULL;
    for (int i = 0; i < RADIAL_NMENUS; i++)
        if (!strcmp(RADIAL_MENUS[i].id, "tile")) tile = &RADIAL_MENUS[i];
    bool found = false;
    for (int i = 0; tile && i < tile->count; i++)
        if (!strcmp(tile->entries[i].id, "char.create")) {
            found = true;
            CHECK(!strcmp(tile->entries[i].visible_if, "gm") && !strcmp(tile->entries[i].enabled_if, "!occupied"));
        }
    CHECK(found);

    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    Hex empty = { 6, 6 };
    CHECK(radial_game_open(hex_center(empty)) && !strcmp(radial_menu_id(), "tile"));
    rad_settle();
    CHECK(rad_click("ring.3")); /* the GM's 3rd entry */
    const CharCreate *cc = cc_state();
    CHECK(cc->active && cc->hasTile && hex_eq(cc->tile, empty) && cc->step == CC_NAME);
    cc_cancel();
    rad_settle();
    /* a player doesn't see it */
    stub_client = true;
    CHECK(radial_game_open(hex_center(empty)));
    rad_settle();
    float px, py;
    CHECK(radial_part_point("ring.2", &px, &py) && !radial_part_point("ring.3", &px, &py)); /* Centre, Roll dice */
    radial_game_close();
    rad_settle();
    stub_client = false;
    reset_table();
}

/* G1: the tile and character menus hold real entries only */
static bool has_placeholder(const RadialEntry *e, int n) {
    for (int i = 0; i < n; i++) {
        if (!strncmp(e[i].id, "action.", 7) || !strncmp(e[i].id, "menu.", 5) || !strcmp(e[i].id, "center"))
            return true;
        if (e[i].children && has_placeholder(e[i].children, e[i].nchildren)) return true;
    }
    return false;
}

extern int stub_centered;

static void test_tile_menus(void) {
    reset_table();
    stub_client = false;
    for (int i = 0; i < RADIAL_NMENUS; i++) {
        const RadialMenu *m = &RADIAL_MENUS[i];
        CHECK(!has_placeholder(m->entries, m->count));
        if (!strcmp(m->id, "tile") || !strcmp(m->id, "character")) CHECK(m->center == NULL);
    }
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    /* the GM's tile menu: five entries; Centre moves the view, Roll dice opens the tray */
    Hex empty = { 6, 6 };
    CHECK(radial_game_open(hex_center(empty)) && !strcmp(radial_menu_id(), "tile"));
    rad_settle();
    float px, py;
    CHECK(radial_part_point("ring.5", &px, &py) && !radial_part_point("ring.6", &px, &py));
    stub_centered = 0;
    CHECK(rad_click("ring.1") && stub_centered == 1);
    rad_settle();
    CHECK(radial_game_open(hex_center(empty)));
    rad_settle();
    CHECK(rad_click("ring.2") && dice_ui_open());
    rad_settle();
    CHECK(radial_game_open(hex_center(empty)));
    rad_settle();
    CHECK(rad_click("ring.2") && dice_ui_open()); /* again: it stays open */
    rad_settle();
    dice_ui_toggle();
    panel_flush();
    /* a player on someone else's character: sheet, claim, centre */
    add_character((Hex){ 5, 5 }, 3, "");
    stub_client = true;
    CHECK(radial_game_open(hex_center((Hex){ 5, 5 })) && !strcmp(radial_menu_id(), "character"));
    rad_settle();
    CHECK(radial_part_point("ring.3", &px, &py) && !radial_part_point("ring.4", &px, &py));
    stub_centered = 0;
    CHECK(rad_click("ring.3") && stub_centered == 1);
    rad_settle();
    stub_client = false;
    reset_table();
}

/* The radial framework's own test menu: the old placeholder trees (a submenu with a nested submenu, a second
 * submenu to switch to, an entry that needs something on the tile and one only the GM sees). */
#define T_ACT(id_, label_, ...) \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = HUD_ACCENT_BLUE, .kind = RADIAL_ACTION, __VA_ARGS__ }
#define T_SUB(id_, label_, children_)                                                                      \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = HUD_ACCENT_BLUE, .kind = RADIAL_SUBMENU, \
      RADIAL_CHILDREN(children_) }
static const RadialEntry T_NESTED[] = { T_ACT("nested.1", "Nested 1"), T_ACT("nested.2", "Nested 2"),
                                        T_ACT("nested.3", "Nested 3") };
static const RadialEntry T_SUB_A[] = {
    T_ACT("a.1", "Option A1"), T_ACT("a.2", "Option A2"), T_SUB("a.more", "More (A)", T_NESTED),
    T_ACT("a.3", "Option A3"), T_ACT("a.4", "Option A4", .enabled_if = "occupied"),
    T_ACT("a.5", "Option A5"), T_ACT("a.6", "Option A6"),
};
static const RadialEntry T_SUB_B[] = { T_ACT("b.1", "Option B1"), T_ACT("b.2", "Option B2"),
                                       T_ACT("b.3", "Option B3"), T_ACT("b.4", "Option B4") };
static const RadialEntry T_CENTER = T_ACT("center", "Main action");
static const RadialEntry T_TILE[] = {
    T_ACT("action.1", "Action 1"),
    T_ACT("action.2", "Action 2"),
    T_SUB("menu.a", "Menu A", T_SUB_A),
    T_ACT("action.3", "Action 3 (needs something on the tile)", .enabled_if = "occupied"),
    T_SUB("menu.b", "Menu B", T_SUB_B),
    T_ACT("action.gm", "GM action", .visible_if = "gm"),
};
static const RadialMenu T_RADIAL[] = { { "tile", &T_CENTER, T_TILE, (int)(sizeof(T_TILE) / sizeof(T_TILE[0])) } };

static void test_radial_menu(void) {
    const HudTheme *t = &HUD_THEME;
    reset_table();
    stub_client = false;
    radial_game_init();
    radial_use_config(T_RADIAL, 1);
    radial_set_event_handler(rad_record);
    RadialScreen scr = { 1000, 800, 1 };
    radial_set_screen(&scr);
    RadialTarget tg = { 3, 4 }; /* an empty tile */
    float x, y;

    CHECK(!radial_open("nope", &tg, 500, 400) && !radial_is_open() && !radial_menu_id());
    CHECK(radial_open("tile", &tg, 500, 400) && radial_is_open() && !strcmp(radial_menu_id(), "tile"));
    CHECK(radial_update(0)); /* it animates in */
    CHECK(radial_part_point("ring.6", &x, &y));          /* the GM entry: the GM sees it */
    CHECK(radial_part_point("ring.6", &x, &y) && !radial_part_point("ring.7", &x, &y) && !radial_part_point("parent.1", &x, &y));
    CHECK(!radial_part_point("ring.0", &x, &y) && !radial_part_point("ring.x", &x, &y));
    CHECK(radial_part_point("ring.1", &x, &y) && near(x, 500, 0.5f) && y < 400); /* the first one is at the top */
    CHECK(radial_part_point("center", &x, &y) && near(x, 500, 0.01f) && near(y, 400, 0.01f));

    /* an action: one event with its id, the menu and the hex, then the menu closes */
    rad_nevents = 0;
    CHECK(rad_click("ring.1"));
    CHECK(rad_nevents == 2 && rad_events[0].type == RADIAL_EV_ACTION && !strcmp(rad_events[0].id, "action.1"));
    CHECK(!strcmp(rad_events[0].menu, "tile") && rad_events[0].target.row == 3 && rad_events[0].target.col == 4);
    CHECK(rad_events[1].type == RADIAL_EV_CLOSED && !radial_is_open());
    CHECK(radial_menu_id() != NULL); /* still fading out */
    rad_settle();
    CHECK(!radial_menu_id() && !radial_update(0.1f));

    /* a disabled entry: nothing happens, the menu stays */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(rad_click("ring.4") && rad_nevents == 0 && radial_is_open());

    /* submenus, without waiting for the animations: clicks go to where the rings are going */
    CHECK(rad_click("ring.3") && radial_depth() == 1 && !strcmp(radial_submenu_id(), "menu.a"));
    CHECK(radial_part_point("parent.3", &x, &y) && radial_part_point("ring.7", &x, &y));
    CHECK(rad_click("ring.3") && radial_depth() == 2 && !strcmp(radial_submenu_id(), "a.more")); /* nested */
    CHECK(radial_part_point("parent.7", &x, &y) && radial_part_point("ring.3", &x, &y));
    CHECK(rad_click("center") && radial_depth() == 1 && !strcmp(radial_submenu_id(), "menu.a")); /* back */
    CHECK(rad_click("parent.3") && radial_depth() == 0 && !radial_submenu_id()); /* the open one again: back */
    CHECK(rad_click("ring.3") && rad_click("parent.5") && radial_depth() == 1); /* another one: switched */
    CHECK(!strcmp(radial_submenu_id(), "menu.b"));
    rad_settle();
    CHECK(rad_click("ring.4") && rad_nevents == 2 && !strcmp(rad_events[0].id, "b.4") && !radial_is_open());
    rad_settle();

    /* a press released elsewhere does nothing; a gap inside the menu doesn't close it; outside does */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(radial_part_point("ring.1", &x, &y) && radial_mouse_down(x, y) && radial_mouse_up(x + 200, y));
    CHECK(rad_nevents == 0 && radial_is_open());
    float gap = (t->radialCenterR + t->radialAloneIn - t->radialSegGap / 2) / 2;
    CHECK(radial_mouse_down(500, 400 - gap) && radial_is_open() && radial_mouse_up(500, 400 - gap));
    CHECK(radial_contains(500, 400 - gap) && !radial_contains(900, 100));
    CHECK(radial_mouse_down(900, 100) && !radial_is_open() && rad_nevents == 1);
    CHECK(!radial_mouse_up(900, 100) && !radial_mouse_down(900, 100)); /* closed: the map gets it */

    /* the centre on the top level runs the menu's own action */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(rad_click("center") && rad_nevents == 2 && !strcmp(rad_events[0].id, "center"));

    /* close is animated and sent once */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    radial_close();
    radial_close();
    CHECK(rad_nevents == 1 && rad_events[0].type == RADIAL_EV_CLOSED && !radial_is_open());
    CHECK(!radial_mouse_move(500, 400)); /* closing: takes no input */

    /* rules: a player doesn't see the GM entry; with something on the tile the entry is enabled */
    stub_client = true;
    CHECK(radial_open("tile", &tg, 500, 400) && radial_part_point("ring.5", &x, &y));
    CHECK(!radial_part_point("ring.6", &x, &y));
    stub_client = false;
    add_wall((Hex){ 3, 4 });
    CHECK(radial_open("tile", &tg, 500, 400));
    rad_nevents = 0;
    CHECK(rad_click("ring.4") && rad_nevents == 2 && !strcmp(rad_events[0].id, "action.3"));
    CHECK(!strcmp(radial_game_menu_for((Hex){ 3, 4 }), "tile")); /* a wall is no character */
    add_character((Hex){ 5, 5 }, 3, "");
    CHECK(!strcmp(radial_game_menu_for((Hex){ 5, 5 }), "actions")); /* the GM controls every character */
    stub_client = true; /* a player ("alice"): only their own characters */
    CHECK(!strcmp(radial_game_menu_for((Hex){ 5, 5 }), "character"));
    add_character((Hex){ 6, 6 }, 3, "Alice");
    CHECK(!strcmp(radial_game_menu_for((Hex){ 6, 6 }), "actions"));
    stub_client = false;
    CHECK(!strcmp(radial_game_menu_for((Hex){ 9, 9 }), "tile"));

    /* nothing visible: it doesn't open */
    static const RadialEntry gm_only[] = { { .id = "g", .icon = "i", .visible_if = "gm" } };
    const RadialMenu m[] = { { "gm", NULL, gm_only, 1 } };
    radial_use_config(m, 1);
    stub_client = true;
    CHECK(!radial_open("gm", &tg, 500, 400) && !radial_is_open());
    stub_client = false;
    CHECK(radial_open("gm", &tg, 500, 400));
    rad_nevents = 0;
    CHECK(rad_click("center") && rad_nevents == 1 && rad_events[0].type == RADIAL_EV_CLOSED); /* no centre: close */
    /* an invalid config opens nothing */
    const RadialMenu bad[] = { { "bad", NULL, gm_only, 0 } };
    radial_use_config(bad, 1);
    CHECK(!radial_open("bad", &tg, 500, 400));
    radial_use_config(T_RADIAL, 1);

    /* near the window edge the menu moves inside */
    radial_open("tile", &tg, 5, 790);
    float e = t->radialOuterOut + t->radialHoverPop + t->radialMargin;
    CHECK(radial_part_point("center", &x, &y) && near(x, e, 0.01f) && near(y, 800 - e, 0.01f));
    radial_move_to(500, 400);
    CHECK(radial_part_point("center", &x, &y) && near(x, 500, 0.01f));

    /* drawing runs in every state (the stubs draw nothing, but check that the sectors are filled with convex parts) */
    extern int stub_polys, stub_bad_polys;
    int polys = stub_polys;
    radial_part_point("ring.2", &x, &y);
    CHECK(radial_mouse_move(x, y));
    radial_draw();
    rad_click("ring.3");
    radial_part_point("ring.5", &x, &y);
    radial_mouse_move(x, y); /* the disabled one: tooltip with the reason */
    radial_draw();
    rad_settle();
    radial_draw();
    radial_close();
    radial_draw();
    rad_settle();
    radial_draw();
    CHECK(stub_polys > polys + 50 && stub_bad_polys == 0);

    radial_game_shutdown();
    radial_set_event_handler(NULL);
    radial_use_config(NULL, 0); /* the game's menus for the tests after this */
    reset_table();
}

/* ---- settings ---- */

static char *read_all(const char *file) {
    static char buf[4096];
    FILE *f = fopen(file, "r");
    if (!f) return NULL;
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    return buf;
}

static void write_all(const char *file, const char *text) {
    FILE *f = fopen(file, "w");
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

static void test_settings(void) {
    const char *file = "build/settings_test.txt";
    remove(file);

    /* no file yet: nothing set; the first set creates it with a header */
    settings_init(file);
    CHECK(!settings_get("theme") && !strcmp(settings_path(), file));
    CHECK(settings_set("theme", "dark") && !strcmp(settings_get("theme"), "dark"));
    char *text = read_all(file);
    CHECK(text && text[0] == '#' && strstr(text, "\ntheme = dark\n"));
    settings_init(file);
    CHECK(!strcmp(settings_get("theme"), "dark"));
    CHECK(settings_set("theme", "red"));
    text = read_all(file);
    CHECK(text && strstr(text, "theme = red\n") && !strstr(text, "dark")); /* replaced, header not repeated */
    CHECK(strstr(text, "# Tales") == text && !strstr(text + 1, "# Tales"));

    /* hand-edited: comments, blank lines, other keys and junk stay; spaces are trimmed; the last one counts */
    write_all(file, "# mine\n\n  theme=green  \nfuture.key = 1 = 2\njunk line\n= no key\ntheme = purple\r\n");
    settings_init(file);
    CHECK(!strcmp(settings_get("theme"), "purple") && !strcmp(settings_get("future.key"), "1 = 2"));
    CHECK(!settings_get("junk line") && !settings_get(""));
    CHECK(settings_set("theme", " black "));
    text = read_all(file);
    CHECK(text && !strcmp(text, "# mine\n\n  theme=green  \nfuture.key = 1 = 2\njunk line\n= no key\ntheme = black\n"));
    CHECK(settings_set("new", "x"));
    text = read_all(file);
    CHECK(text && strstr(text, "theme = black\nnew = x\n"));

    /* refused: more than one line, '=' or '#' in the key, an empty key */
    CHECK(!settings_set("theme", "a\nb = c") && !settings_set("a=b", "c") && !settings_set("#a", "c"));
    CHECK(!settings_set("  ", "c") && !strcmp(settings_get("theme"), "black"));

    /* a line longer than the read buffer is kept but is no setting */
    char big[1500];
    memset(big, 'x', sizeof(big));
    memcpy(big, "long = ", 7);
    big[sizeof(big) - 1] = '\0';
    char content[1600];
    snprintf(content, sizeof(content), "%s\ntheme = red\n", big);
    write_all(file, content);
    settings_init(file);
    CHECK(!settings_get("long") && !strcmp(settings_get("theme"), "red"));

    /* the file can't be written: false, but the value is kept for this run */
    settings_init("build/no-such-dir/settings.txt");
    CHECK(!settings_set("theme", "red") && !strcmp(settings_get("theme"), "red"));

    /* no file: only in memory */
    settings_init(NULL);
    CHECK(!settings_path() && !settings_get("theme"));
    CHECK(settings_set("theme", "dark") && !strcmp(settings_get("theme"), "dark"));
    settings_free();
    CHECK(!settings_get("theme"));
    remove(file);
}

static void test_attribute_ops(void) {
    reset_table();
    OpAuthor alice = player("Alice");
    Entity *hero = add_character((Hex){ 0, 0 }, 3, "Alice");
    hero->maxHealth = hero->health = 15;
    snprintf(hero->name, sizeof(hero->name), "Mao");
    CHECK(hero->attr[ATTR_STR] == 0 && hero->attr[ATTR_SPI] == 0); /* new characters: all 0 */

    /* STR sets max HP; full HP stays full; GM only */
    Op str = { .type = OP_SET_STATS, .statMask = STAT_STR };
    str.attr[ATTR_STR] = 2;
    da_push(&str.ids, hero->id);
    CHECK_R(ops_check(&str, &alice), OPR_GM_ONLY);
    CHECK_R(ops_check(&str, &GM), OPR_OK);
    ops_apply(&str);
    CHECK(hero->attr[ATTR_STR] == 2 && hero->maxHealth == 18 && hero->health == 18);
    CHECK(strstr(stub_last_log, "Mao: STR 0 -> 2, max HP 15 -> 18"));

    /* AGI sets max stamina and speed; a speed given in the same op wins */
    hero->health = 5;
    Op agi = { .type = OP_SET_STATS, .statMask = STAT_AGI | STAT_SPEED, .speed = 9 };
    agi.attr[ATTR_AGI] = 2;
    da_push(&agi.ids, hero->id);
    ops_apply(&agi);
    CHECK(hero->maxStamina == 10 && hero->stamina == 10 && hero->speed == 9 && hero->health == 5);
    CHECK(strstr(stub_last_log, "Mao: AGI 0 -> 2, max stamina 0 -> 10, speed 3 -> 9"));

    /* COG sets initiative; SPI nothing */
    Op cog = { .type = OP_SET_STATS, .statMask = STAT_COG | STAT_SPI };
    cog.attr[ATTR_COG] = 1;
    cog.attr[ATTR_SPI] = -1;
    da_push(&cog.ids, hero->id);
    ops_apply(&cog);
    CHECK(hero->initiative == 1 && hero->attr[ATTR_SPI] == -1);
    CHECK(strstr(stub_last_log, "Mao: COG 0 -> 1, initiative 0 -> 1, SPI 0 -> -1"));

    /* someone else's op changes the values but logs nothing here */
    int logs = stub_log_count;
    cog.remote = true;
    cog.attr[ATTR_COG] = 2;
    ops_apply(&cog);
    CHECK(hero->initiative == 2 && stub_log_count == logs);

    /* out of range */
    str.attr[ATTR_STR] = ATTR_MAX + 1;
    CHECK_R(ops_check(&str, &GM), OPR_INVALID);
    str.attr[ATTR_STR] = ATTR_MIN - 1;
    CHECK_R(ops_check(&str, &GM), OPR_INVALID);

    /* spawns and copies keep the attributes */
    EntitySpec s = op_spec_from_entity(hero);
    CHECK(s.attr[ATTR_STR] == 2 && s.attr[ATTR_AGI] == 2 && s.attr[ATTR_SPI] == -1);
    s.tile = (Hex){ 0, 4 };
    Op sp = { .type = OP_SPAWN };
    da_push(&sp.specs, s);
    CHECK_R(ops_check(&sp, &GM), OPR_OK);
    ops_apply(&sp);
    Entity *copy = entity_by_id(sp.ids.items[0]);
    CHECK(copy && copy->attr[ATTR_COG] == 2 && copy->attr[ATTR_SPI] == -1);
    sp.specs.items[0].attr[ATTR_AGI] = ATTR_MAX + 1;
    CHECK_R(ops_check(&sp, &GM), OPR_INVALID);

    op_free(&str);
    op_free(&agi);
    op_free(&cog);
    op_free(&sp);
    reset_table();
}

/* The creation steps and the "no character" bar (hud_create.c through hud_game.c). */
static void test_hud_create(void) {
    reset_table();
    app.winW = 1000;
    app.winH = 700;
    app.console.fontSize = 16;
    app.console.active = false;
    app.toolbox.size = 32;
    stub_client = false;
    stub_pending = 0;
    hud_use_config(NULL, 0);
    hud_set_visible(true);
    hud_game_init("resources");
    da_clear(&app.selectedEntities);
    HudRect r;

    /* every step's rows and the empty rows pass the config check */
    char err[160];
    const HudRow *rows;
    int n;
    for (int w = 0; w <= 3; w++) {
        hud_create_empty_rows(w, &rows, &n);
        CHECK(n == 1 + w && hud_config_check(rows, n, err, sizeof(err)) == 0);
    }

    /* the GM with no character on the board: the Create button and "+" */
    hud_game_update(0);
    CHECK(hud_part_rect("cc.start", &r) && hud_part_rect("plus", &r));
    CHECK(hud_target()->shown && !strcmp(hud_target()->name, "No character"));
    click_part("cc.start");
    hud_game_update(0);
    const CharCreate *c = cc_state();
    CHECK(c->active && c->step == CC_NAME && !hud_part_rect("plus", &r)); /* "+" hides while creating */
    CHECK(!strcmp(hud_target()->name, "New character") && !strcmp(hud_target()->extra, "· 1/5"));
    CHECK(hud_focused()); /* the name field has the focus */
    hud_create_rows(&rows, &n); /* each step's rows are checked here as the test walks through them */
    CHECK(hud_config_check(rows, n, err, sizeof(err)) == 0);
    hud_text_input("Mao");
    CHECK(!strcmp(c->name, "Mao"));
    hud_game_update(0);
    CHECK(hud_focused()); /* the next frame keeps the focus */
    CHECK(hud_part_rect("cc.next", &r) && !hud_part_rect("cc.back", &r)); /* no Back on the first step */
    hud_text_key(HUD_EDIT_ENTER); /* Enter = Next */
    hud_game_update(0);
    CHECK(c->step == CC_SIZE && !strcmp(hud_value("cc.size")->choice.options[c->size - SIZE_MIN], "Normal"));
    click_part("cc.next");
    hud_game_update(0);
    CHECK(c->step == CC_ATTRS);
    click_part("cc.str.plus");
    hud_game_update(0);
    CHECK(c->attr[ATTR_STR] == 1 && strstr(hud_value("cc.derived")->label.text, "Max HP 15"));
    click_part("cc.next");
    hud_game_update(0);
    CHECK(c->step == CC_PICTURE && !hud_value("cc.next")->button.enabled);
    cc_set_picture(TEX_A, (Image){ 0 });
    hud_game_update(0);
    click_part("cc.next");
    hud_game_update(0);
    CHECK(c->step == CC_SUMMARY && !strcmp(hud_value("cc.next")->button.label, "Place"));
    CHECK(!strcmp(hud_value("cc.summary")->label.text, "Mao · Normal"));
    CHECK(!strcmp(hud_value("cc.stats")->label.text,
                  "STR 1 AGI 0 COG 0 SPI 0 · HP 15 · Stamina 8 · Speed 3 · Initiative 0 · ET 3"));
    /* the stats line is below the picture's row, as wide as the panel */
    HudRect pic, stats, panel;
    CHECK(hud_part_rect("cc.preview", &pic) && hud_part_rect("cc.stats", &stats) && stats.y >= pic.y + pic.h);
    CHECK(hud_part_rect("panel", &panel) && stats.w >= panel.w - 2 * HUD_THEME.padding - 0.5f);
    cc_set_name("Mao");
    click_part("cc.back"); /* Back keeps the draft */
    hud_game_update(0);
    CHECK(c->step == CC_PICTURE && c->attr[ATTR_STR] == 1 && !strcmp(c->name, "Mao"));
    click_part("cc.cancel");
    hud_game_update(0);
    CHECK(!c->active && hud_part_rect("cc.start", &r));

    /* the console takes the focus away */
    click_part("cc.start");
    hud_game_update(0);
    CHECK(hud_focused());
    app.console.active = true;
    hud_game_update(0);
    CHECK(!hud_focused());
    app.console.active = false;
    cc_cancel();

    /* a restart on the same step (the tile menu's Create character) is a new draft: the field gets the focus again
     * with the new draft's empty name, not the old text; a right press (opening the menu) takes the focus away */
    hud_game_update(0);
    click_part("cc.start");
    hud_game_update(0);
    hud_text_input("Mao");
    hud_game_update(0);
    CHECK(!hud_game_right_down((Vec2){ 5, 5 })); /* not on a slot */
    CHECK(!hud_focused());
    int logs = stub_log_count;
    cc_start(&(Hex){ 4, 4 });
    CHECK(stub_log_count == logs); /* nothing logged for a restart */
    hud_game_update(0);
    CHECK(hud_focused() && c->name[0] == '\0');
    hud_text_input("K");
    CHECK(!strcmp(c->name, "K"));
    hud_game_update(0);
    cc_start(NULL); /* again, while the field has the focus */
    hud_game_update(0);
    hud_text_input("L");
    CHECK(hud_focused() && !strcmp(c->name, "L"));
    cc_cancel();

    /* "+" starts creation while characters exist; the normal bar shows STR / AGI and the tab tooltip */
    Entity *a = add_character((Hex){ 2, 2 }, 3, "");
    a->attr[ATTR_STR] = 2;
    a->attr[ATTR_AGI] = -1;
    a->attr[ATTR_COG] = 1;
    da_push(&app.selectedEntities, a->id);
    hud_game_update(0);
    CHECK(!hud_part_rect("cc.start", &r) && hud_part_rect("plus", &r) && hud_value("hotbar"));
    CHECK(!strcmp(hud_value("pill.left")->pill.label, "STR") && !strcmp(hud_value("pill.left")->pill.value, "2"));
    CHECK(!strcmp(hud_value("pill.right")->pill.label, "AGI") && !strcmp(hud_value("pill.right")->pill.value, "-1"));
    CHECK(!strcmp(hud_target()->tip, "COG 1 · SPI 0 · Click: character sheet"));
    click_part("plus");
    hud_game_update(0);
    CHECK(c->active && c->step == CC_NAME);
    cc_cancel();
    da_clear(&app.selectedEntities);

    /* a player who owns none: Create, with a line per waiting request; full at SESSION_REQUESTS_MAX */
    stub_client = true; /* "alice" owns nothing */
    stub_pending = 2;
    hud_game_update(0);
    CHECK(hud_part_rect("cc.start", &r) && hud_part_rect("cc.wait.2", &r) && !hud_part_rect("cc.wait.3", &r));
    CHECK(!hud_part_rect("plus", &r)); /* players never get "+" */
    CHECK(!strcmp(hud_value("cc.wait.1")->label.text, "Waiting for the GM: Mao"));
    CHECK(hud_value("cc.start")->button.enabled);
    stub_pending = SESSION_REQUESTS_MAX;
    hud_game_update(0);
    CHECK(!hud_value("cc.start")->button.enabled && hud_value("cc.start")->button.why[0]);
    /* a player who owns one gets the normal bar */
    snprintf(a->owner, sizeof(a->owner), "alice");
    hud_game_update(0);
    CHECK(!hud_part_rect("cc.start", &r) && hud_value("hotbar") && hud_target()->shown);
    stub_pending = 0;
    stub_client = false;

    hud_game_shutdown();
    hud_use_config(NULL, 0);
    reset_table();
}

/* ---- HUD surfaces and panels (A1) ---- */

static const HudElement T_BTN[] = {
    { .type = HUD_BUTTON, .key = "t.ok", .accent = HUD_ACCENT_GREEN, .label = "OK", .width = 100 },
};
static const HudRow T_ROWS_BTN[] = { { T_BTN, 1 } };

static void test_hud_surfaces(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    HudSurface *a = hud_surface_new(T_ROWS_BTN, 1);
    CHECK(a && hud_selected() == hud_main());
    hud_begin_frame();
    hud_set_pill("pill.left", "STR", "1"); /* on the main surface */
    HudSurface *prev = hud_select(a);
    CHECK(prev == hud_main() && hud_selected() == a);
    hud_set_screen(&scr);
    hud_begin_frame();
    hud_set_button("t.ok", "OK", true, NULL);
    CHECK(hud_value("t.ok") && !hud_value("pill.left")); /* each surface has its own values */
    HudRect r;
    CHECK(hud_part_rect("t.ok", &r) && !hud_part_rect("hp", &r)); /* and its own rows */
    hud_select(NULL);
    CHECK(hud_selected() == hud_main() && hud_value("pill.left") && !hud_value("t.ok"));
    CHECK(hud_part_rect("hp", &r));
    hud_select(a);
    hud_surface_free(a); /* freeing the selected surface selects the main one */
    CHECK(hud_selected() == hud_main());
    hud_surface_free(hud_main()); /* ignored */
    CHECK(hud_part_rect("hp", &r));
}

static void test_hud_placement(void) {
    const HudTheme *t = &HUD_THEME;
    HudScreen scr = { 800, 600, 600, 32, 1 };
    float w = 100 + 2 * t->padding, h = t->controlH + 2 * t->padding;
    HudSurface *a = hud_surface_new(T_ROWS_BTN, 1);
    HudSurface *prev = hud_select(a);
    hud_set_screen(&scr);
    hud_begin_frame();
    HudRect r;
    CHECK(hud_part_rect("panel", &r)); /* new surfaces are centred right of the toolbox */
    CHECK(near(r.x, 32 + (800 - 32 - w) / 2, 0.01f) && near(r.y, (600 - h) / 2, 0.01f));
    hud_set_placement(HUD_PLACE_AT, 500, 100);
    CHECK(hud_part_rect("panel", &r) && near(r.x, 500, 0.01f) && near(r.y, 100, 0.01f));
    hud_set_placement(HUD_PLACE_AT, 790, 590); /* kept inside the window */
    CHECK(hud_part_rect("panel", &r) && near(r.x, 800 - t->margin - w, 0.01f) &&
          near(r.y, 600 - t->margin - h, 0.01f));
    hud_set_placement(HUD_PLACE_AT, 0, 0); /* and right of the toolbox */
    CHECK(hud_part_rect("panel", &r) && near(r.x, 32 + t->margin, 0.01f) && near(r.y, t->margin, 0.01f));
    hud_set_target("Title", "", true); /* the tab goes above the panel, inside the window */
    CHECK(hud_part_rect("panel", &r) && near(r.y, t->margin + t->tabH + t->tabGap, 0.01f));
    hud_set_placement(HUD_PLACE_BOTTOM, 0, 0);
    CHECK(hud_part_rect("panel", &r) && near(r.y, 600 - t->margin - h, 0.01f));
    hud_select(prev);
    hud_surface_free(a);
}

static const HudElement T_FIELDS[] = {
    { .type = HUD_TEXTFIELD, .key = "t.a", .width = 100 },
    { .type = HUD_TEXTFIELD, .key = "t.b", .width = 100, .max_len = 300 },
};
static const HudRow T_ROWS_FIELDS[] = { { T_FIELDS, 2 }, { T_BTN, 1 } };
static char t_field_key[HUD_KEY_MAX], t_field_text[HUD_FIELD_MAX];

static void t_field_events(const HudEvent *ev) {
    if (ev->type != HUD_EV_TEXT) return;
    snprintf(t_field_key, sizeof(t_field_key), "%s", ev->key);
    snprintf(t_field_text, sizeof(t_field_text), "%s", ev->text);
}

static void test_hud_focus_next(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    HudSurface *a = hud_surface_new(T_ROWS_FIELDS, 2);
    HudSurface *prev = hud_select(a);
    hud_set_screen(&scr);
    hud_set_event_handler(t_field_events);
    hud_begin_frame();
    hud_set_textfield("t.a", "x");
    hud_set_textfield("t.b", "");
    CHECK(!hud_focused() && hud_focus_next() && hud_focused()); /* the first field */
    hud_text_input("1");
    CHECK(!strcmp(t_field_key, "t.a") && !strcmp(t_field_text, "x1"));
    CHECK(hud_focus_next()); /* the second */
    char longer[301];
    memset(longer, 'k', 299);
    longer[299] = '\0';
    hud_text_input(longer); /* 299 bytes fit its max_len of 300 */
    CHECK(!strcmp(t_field_key, "t.b") && strlen(t_field_text) == 299);
    CHECK(hud_focus_next()); /* wraps to the first */
    hud_text_input("2");
    CHECK(!strcmp(t_field_key, "t.a") && !strcmp(t_field_text, "x2")); /* refocused: the published text again */
    hud_select(prev);
    hud_surface_free(a);
    HudSurface *b = hud_surface_new(T_ROWS_BTN, 1);
    prev = hud_select(b);
    CHECK(!hud_focus_next()); /* no field */
    hud_select(prev);
    hud_surface_free(b);
}

static void test_hud_label_lines(void) {
    const HudTheme *t = &HUD_THEME;
    const HudComponent *lc = HUD_COMPONENTS[HUD_LABEL];
    HudElement one = { .type = HUD_LABEL, .key = "l1", .width = 100 };
    HudElement three = { .type = HUD_LABEL, .key = "l3", .width = 100, .lines = 3 };
    CHECK(near(lc->height(&one, 1), t->controlH, 0.01f));
    CHECK(near(lc->height(&three, 2), 2 * 3 * t->font * HUD_LINE_HEIGHT, 0.01f));
    char err[160];
    HudElement too_many = three, on_button = { .type = HUD_BUTTON, .key = "b", .width = 50, .lines = 2 };
    too_many.lines = HUD_MAX_LABEL_LINES + 1;
    HudRow r1[] = { { &too_many, 1 } }, r2[] = { { &on_button, 1 } }, r3[] = { { &three, 1 } };
    CHECK(hud_config_check(r1, 1, err, sizeof(err)) != 0 && strstr(err, "lines"));
    CHECK(hud_config_check(r2, 1, err, sizeof(err)) != 0 && strstr(err, "lines"));
    CHECK(hud_config_check(r3, 1, err, sizeof(err)) == 0);
    /* drawing a long text wraps it without overflowing the lines (the stub measures 0.5 em per byte) */
    HudValue v = { .type = HUD_LABEL };
    memset(v.label.text, 'w', HUD_LABEL_MAX - 1);
    for (int i = 9; i < HUD_LABEL_MAX - 1; i += 10) v.label.text[i] = ' ';
    HudUiState ui = { .hover = -1, .press = -1, .hoverSub = -1, .pressSub = -1, .focus = -1, .editText = "" };
    lc->draw(&three, (HudRect){ 0, 0, 100, lc->height(&three, 1) }, &v, &ui, 0, 1);
    CHECK(HUD_MAX_ROWS >= 12 && HUD_LABEL_MAX >= 512);
}

static int t_events, t_closes;
static char t_last[32];

static void t_publish(Panel *p) { hud_set_button("t.ok", "OK", true, NULL); }
static void t_on_event(Panel *p, const HudEvent *ev) {
    t_events++;
    snprintf(t_last, sizeof(t_last), "%s", ev->key ? ev->key : "");
    if (ev->type == HUD_EV_BUTTON && !strcmp(ev->key, "t.ok")) panel_close(p);
}
static void t_on_close(Panel *p) { t_closes++; }

static const PanelDef T_MODAL = { .id = "t.modal", .rows = T_ROWS_BTN, .nrows = 1, .place = HUD_PLACE_CENTER,
                                  .modal = true, .title = "Modal", .defaultKey = "t.ok",
                                  .publish = t_publish, .on_event = t_on_event, .on_close = t_on_close };

static void test_panels(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    t_events = t_closes = 0;
    Panel *p = panel_open(&T_MODAL);
    CHECK(p && panel_find("t.modal") == p && panel_any_open() && panel_any_modal());
    CHECK(!strcmp(panel_id(p), "t.modal"));
    panel_update(false);
    CHECK(hud_selected() == hud_main()); /* publishing leaves the main surface selected */
    HudRect r, tab;
    CHECK(panel_part_rect("t.modal", "t.ok", &r) && panel_part_rect("t.modal", "tab", &tab));
    CHECK(!panel_part_rect("t.none", "t.ok", &r));
    panel_draw(); /* draws without crashing; the stub counts the fills (dim + panel) */
    /* a click on its button: the event comes after the press is done, the handler closes the panel */
    float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    CHECK(panel_mouse_down(cx, cy) && panel_mouse_up(cx, cy));
    CHECK(t_events == 1 && !strcmp(t_last, "t.ok") && t_closes == 1 && !panel_find("t.modal"));
    CHECK(!panel_any_open() && !panel_any_modal());
    /* the same id replaces the open panel */
    Panel *a = panel_open(&T_MODAL), *b = panel_open(&T_MODAL);
    CHECK(a && b && panel_find("t.modal") == b && t_closes == 2);
    panel_close_all();
    CHECK(!panel_any_open() && t_closes == 3);
    panel_flush();
}

static const PanelDef T_POPUP = { .id = "t.pop", .rows = T_ROWS_BTN, .nrows = 1, .place = HUD_PLACE_AT, .x = 100,
                                  .y = 100, .closeOnOutside = true, .publish = t_publish, .on_event = t_on_event,
                                  .on_close = t_on_close };
static const PanelDef T_PLAIN = { .id = "t.plain", .rows = T_ROWS_BTN, .nrows = 1, .place = HUD_PLACE_AT, .x = 400,
                                  .y = 300, .publish = t_publish, .on_event = t_on_event, .on_close = t_on_close };

static void t_publish_fields(Panel *p) {
    hud_set_textfield("t.a", "");
    hud_set_textfield("t.b", "");
    hud_set_button("t.ok", "OK", true, NULL);
}
static const PanelDef T_FORM = { .id = "t.form", .rows = T_ROWS_FIELDS, .nrows = 2, .place = HUD_PLACE_CENTER,
                                 .modal = true, .defaultKey = "t.ok", .publish = t_publish_fields,
                                 .on_event = t_on_event, .on_close = t_on_close };

static bool t_focus_next(const void *arg) { return hud_focus_next(); }
static bool t_type(const void *arg) { return hud_text_input((const char *)arg); }
static bool t_enter(const void *arg) { return hud_text_key(HUD_EDIT_ENTER); }

static void test_panel_input(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    t_events = t_closes = 0;
    /* a modal panel swallows presses, motion and the wheel outside it; Enter presses its default button */
    panel_open(&T_MODAL);
    panel_update(false);
    CHECK(panel_mouse_down(5, 5) && panel_find("t.modal"));
    CHECK(!panel_mouse_up(5, 5)); /* the press was not on a panel */
    CHECK(panel_mouse_move(5, 5, false) && panel_mouse_move(5, 5, true) && panel_contains(5, 5));
    CHECK(panel_right_down(5, 5));
    CHECK(panel_key(PANEL_KEY_ENTER) && t_events == 1 && !panel_find("t.modal"));
    /* Esc without a cancel key closes it */
    panel_open(&T_MODAL);
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find("t.modal") && t_events == 1);
    /* a plain panel lets presses outside it through; a camera drag crosses it */
    panel_open(&T_PLAIN);
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect("t.plain", "panel", &r));
    CHECK(!panel_mouse_down(5, 5) && !panel_contains(5, 5) && panel_find("t.plain"));
    CHECK(panel_mouse_move(r.x + 2, r.y + 2, false) && !panel_mouse_move(r.x + 2, r.y + 2, true));
    CHECK(!panel_key(PANEL_KEY_ENTER)); /* no default button: Enter goes on to the map */
    /* a popup closes on a press outside it, which the map doesn't get */
    panel_open(&T_POPUP);
    panel_update(false);
    CHECK(panel_mouse_down(700, 50) && !panel_find("t.pop") && panel_find("t.plain"));
    panel_mouse_up(700, 50);
    panel_open(&T_POPUP);
    panel_update(false);
    CHECK(panel_right_down(700, 50) && !panel_find("t.pop"));
    panel_close_all();
    /* fields: Tab focuses them, typing goes to the top panel, Enter in a field presses the default button */
    panel_open(&T_FORM);
    panel_update(false);
    CHECK(!panel_text_focused() && panel_key(PANEL_KEY_TAB) && panel_text_focused());
    CHECK(panel_run_on_top(t_type, "Mao"));
    CHECK(panel_run_on_top(t_enter, NULL) && !strcmp(t_last, "t.ok") && !panel_find("t.form"));
    panel_open(&T_FORM);
    panel_update(true); /* the console has the keyboard: no focus */
    CHECK(panel_run_on_top(t_focus_next, NULL) && panel_text_focused());
    panel_update(true);
    CHECK(!panel_text_focused());
    panel_close_all();
    panel_flush();
    CHECK(!panel_run_on_top(t_focus_next, NULL)); /* no panel */
}

static int t_answers;
static bool t_ok;
static void t_answer(bool ok, void *ctx) {
    t_answers++;
    t_ok = ok;
    CHECK(ctx == &t_answers);
}

static void test_dialogs(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    t_answers = 0;
    dialog_confirm("Unsaved changes", "Load anyway?", "Load", "Cancel", t_answer, &t_answers);
    CHECK(dialog_is_open() && panel_any_modal());
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect("dialog", "dialog.text", &r) && panel_part_rect("dialog", "dialog.cancel", &r));
    CHECK(panel_key(PANEL_KEY_ENTER) && t_answers == 1 && t_ok && !dialog_is_open()); /* Enter = the OK button */
    dialog_confirm("T", "Q?", "Yes", "No", t_answer, &t_answers);
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && t_answers == 2 && !t_ok); /* Esc = cancel */
    dialog_confirm("T", "Q?", "Yes", "No", t_answer, &t_answers);
    dialog_confirm("T", "Other?", "Yes", "No", t_answer, &t_answers); /* replaces the first: it is cancelled */
    CHECK(t_answers == 3 && !t_ok && dialog_is_open());
    panel_update(false);
    CHECK(panel_part_rect("dialog", "dialog.cancel", &r));
    panel_mouse_down(r.x + 2, r.y + 2);
    panel_mouse_up(r.x + 2, r.y + 2);
    CHECK(t_answers == 4 && !t_ok && !dialog_is_open());
    dialog_message("Saved", "The table was saved.");
    panel_update(false);
    CHECK(dialog_is_open() && !panel_part_rect("dialog", "dialog.cancel", &r)); /* only OK */
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !dialog_is_open() && t_answers == 4);
    panel_flush();
}

/* ---- shared commands (A2) ---- */

static void test_commands(void) {
    reset_table();
    settings_init(NULL); /* memory only */
    snprintf(app.themes[0].name, sizeof(app.themes[0].name), "light");
    snprintf(app.themes[1].name, sizeof(app.themes[1].name), "dark");
    app.nthemes = 2;
    app.currentTheme = 0;

    /* a theme is chosen and remembered; an unknown one changes nothing */
    cmd_theme_set("dark");
    CHECK(app.currentTheme == 1 && settings_get("theme") && !strcmp(settings_get("theme"), "dark"));
    cmd_theme_set("nope");
    CHECK(app.currentTheme == 1 && !strcmp(settings_get("theme"), "dark"));

    cmd_clear();
    CHECK(stub_log_clears == 1 && stub_history_clears == 1);

    bool dbg = app.debugMode;
    cmd_debug_toggle();
    CHECK(app.debugMode == !dbg);
    cmd_debug_toggle();

    /* the HUD: on, off, toggle; on the main surface even while another one is selected */
    HudSurface *a = hud_surface_new(T_ROWS_BTN, 1), *prev = hud_select(a);
    cmd_hud(0);
    hud_select(NULL);
    CHECK(!hud_visible());
    hud_select(a);
    cmd_hud(-1);
    hud_select(prev);
    hud_surface_free(a);
    CHECK(hud_visible());
    cmd_hud(1);
    CHECK(hud_visible());

    /* test mode: the GM switches it; "already" when it doesn't change; players can't */
    cmd_test_mode(1);
    CHECK(app.testMode);
    cmd_test_mode(1);
    CHECK(app.testMode && !strcmp(stub_last_log, "Test mode is already on"));
    cmd_test_mode(-1);
    CHECK(!app.testMode);
    stub_client = true;
    cmd_test_mode(1);
    CHECK(!app.testMode && !strcmp(stub_last_log, ops_result_text(OPR_GM_ONLY)));
    cmd_game_master_toggle();
    CHECK(stub_gm_toggles == 0 && !strcmp(stub_last_log, ops_result_text(OPR_GM_ONLY)));
    stub_client = false;
    cmd_game_master_toggle();
    CHECK(stub_gm_toggles == 1);
    settings_free();
}

/* ---- toasts (A3) ---- */

static void test_toasts(void) {
    toast_clear();
    CHECK(toast_visible(0) == 0);
    toast_push("one", 1000);
    toast_push("two", 1100);
    CHECK(toast_visible(1100) == 2 && !strcmp(toast_text(0), "one") && !strcmp(toast_text(1), "two"));
    CHECK(near(toast_alpha(0, 1000), 1, 0.001f));
    /* fades during the last TOAST_FADE_MS, then is gone */
    CHECK(near(toast_alpha(0, 1000 + TOAST_MS - TOAST_FADE_MS / 2), 0.5f, 0.01f));
    CHECK(toast_visible(1000 + TOAST_MS) == 1 && !strcmp(toast_text(0), "two"));
    /* at most TOAST_MAX: the oldest goes */
    toast_clear();
    char t[8];
    for (int i = 0; i < TOAST_MAX + 1; i++) {
        snprintf(t, sizeof(t), "m%d", i);
        toast_push(t, 5000);
    }
    CHECK(toast_visible(5000) == TOAST_MAX && !strcmp(toast_text(0), "m1"));
    CHECK(!strcmp(toast_text(TOAST_MAX - 1), "m4") && toast_text(TOAST_MAX)[0] == '\0');
    /* long texts are cut */
    char longer[TOAST_TEXT_MAX + 50];
    memset(longer, 'x', sizeof(longer) - 1);
    longer[sizeof(longer) - 1] = '\0';
    toast_push(longer, 5000);
    CHECK(strlen(toast_text(TOAST_MAX - 1)) == TOAST_TEXT_MAX - 1);
    /* the time running backwards (a new start of the clock) doesn't keep a toast forever */
    CHECK(toast_visible(10) == TOAST_MAX);
    toast_clear();
}

/* ---- questions as cards (A4) ---- */

static void test_question_card(void) {
    char t[HUD_LABEL_MAX];
    question_text("Bob wants to claim Mao. Allow? (y/n)", t, sizeof(t));
    CHECK(!strcmp(t, "Bob wants to claim Mao. Allow?"));
    question_text("Create 2 characters? (Y/N)  ", t, sizeof(t));
    CHECK(!strcmp(t, "Create 2 characters?"));
    question_text("No ending", t, sizeof(t));
    CHECK(!strcmp(t, "No ending"));

    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_answers = stub_answer_yes = 0;
    stub_question = NULL;
    question_ui_update();
    CHECK(!panel_find(QUESTION_PANEL));
    stub_question = "Bob wants to claim Mao. Allow? (y/n)";
    stub_waiting = 2;
    question_ui_update();
    CHECK(panel_find(QUESTION_PANEL) && !panel_any_modal()); /* it doesn't block the map */
    panel_update(false);
    HudRect r, yes;
    CHECK(panel_part_rect(QUESTION_PANEL, "panel", &r) && r.x + r.w > 700); /* top right */
    CHECK(panel_part_rect(QUESTION_PANEL, "q.yes", &yes) && !panel_part_rect(QUESTION_PANEL, "tab.close", &r));
    panel_mouse_down(yes.x + 2, yes.y + 2);
    panel_mouse_up(yes.x + 2, yes.y + 2);
    CHECK(stub_answers == 1 && stub_answer_yes == 1);
    question_ui_update(); /* answered: the card goes */
    CHECK(!panel_find(QUESTION_PANEL));
    stub_question = "Again? (y/n)";
    question_ui_update();
    panel_update(false);
    CHECK(panel_part_rect(QUESTION_PANEL, "q.no", &r));
    panel_mouse_down(r.x + 2, r.y + 2);
    panel_mouse_up(r.x + 2, r.y + 2);
    CHECK(stub_answers == 2 && stub_answer_yes == 1);
    question_ui_update();
    panel_close_all();
    panel_flush();
    stub_waiting = 0;
}

/* ---- the ☰ menu (B1) ---- */

/* Left click in the middle of a panel's part; false if there is no such part. */
static bool t_click(const char *id, const char *part) {
    HudRect r;
    if (!panel_part_rect(id, part, &r)) return false;
    float x = r.x + r.w / 2, y = r.y + r.h / 2;
    panel_mouse_down(x, y);
    panel_mouse_up(x, y);
    return true;
}

static void test_menu(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    cmd_hud(1);
    menu_ui_toggle(36, 4);
    CHECK(menu_ui_is_open() && panel_find(MENU_PANEL) && !panel_any_modal());
    panel_update(false);
    CHECK(t_click(MENU_PANEL, "menu.view") && panel_find(MENU_SUB_PANEL));
    panel_update(false);
    HudRect root, sub;
    CHECK(panel_part_rect(MENU_PANEL, "panel", &root) && panel_part_rect(MENU_SUB_PANEL, "panel", &sub));
    CHECK(sub.x >= root.x + root.w); /* the entries open beside the root menu */
    CHECK(t_click(MENU_SUB_PANEL, "menu.view.hud")); /* runs it and closes both */
    CHECK(!menu_ui_is_open() && !panel_find(MENU_SUB_PANEL));
    hud_select(NULL);
    CHECK(!hud_visible());
    menu_ui_toggle(36, 4);
    panel_update(false);
    t_click(MENU_PANEL, "menu.view");
    panel_update(false);
    bool lv = app.console.logView;
    CHECK(t_click(MENU_SUB_PANEL, "menu.view.log") && app.console.logView == !lv);
    app.console.logView = lv;
    /* ☰ again closes it; so does a press outside */
    menu_ui_toggle(36, 4);
    CHECK(menu_ui_is_open());
    menu_ui_toggle(36, 4);
    CHECK(!menu_ui_is_open());
    menu_ui_toggle(36, 4);
    panel_update(false);
    CHECK(panel_mouse_down(700, 500) && !menu_ui_is_open());
    panel_mouse_up(700, 500);
    panel_flush();
    cmd_hud(1);
}

static void open_group(const char *group) {
    menu_ui_close();
    menu_ui_toggle(36, 4);
    panel_update(false);
    t_click(MENU_PANEL, group);
    panel_update(false);
}

static void test_menu_file(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_client = false;
    stub_modified = false;
    stub_saves = stub_save_as = stub_loads = stub_forced_loads = 0;
    snprintf(stub_current_file, sizeof(stub_current_file), "/home/x/maps/mao.tuhh");
    char line[HUD_TEXT_MAX];
    menu_file_label(line, sizeof(line));
    CHECK(!strcmp(line, "mao.tuhh"));
    stub_modified = true;
    menu_file_label(line, sizeof(line));
    CHECK(!strcmp(line, "mao.tuhh · unsaved changes"));
    stub_current_file[0] = '\0';
    menu_file_label(line, sizeof(line));
    CHECK(!strcmp(line, "Unsaved table · unsaved changes"));

    open_group("menu.file");
    CHECK(t_click(MENU_SUB_PANEL, "menu.file.save") && stub_saves == 1 && !menu_ui_is_open());
    open_group("menu.file");
    CHECK(t_click(MENU_SUB_PANEL, "menu.file.saveas") && stub_save_as == 1);
    /* with unsaved changes Load asks first; Cancel loads nothing, Load anyway loads with force */
    open_group("menu.file");
    CHECK(t_click(MENU_SUB_PANEL, "menu.file.load") && dialog_is_open() && stub_loads == 0);
    panel_update(false);
    CHECK(t_click("dialog", "dialog.cancel") && stub_loads == 0 && !dialog_is_open());
    open_group("menu.file");
    t_click(MENU_SUB_PANEL, "menu.file.load");
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_loads == 1 && stub_forced_loads == 1);
    /* without changes it loads at once */
    stub_modified = false;
    open_group("menu.file");
    CHECK(t_click(MENU_SUB_PANEL, "menu.file.load") && !dialog_is_open() && stub_loads == 2 && stub_forced_loads == 1);
    /* players can't load */
    stub_client = true;
    open_group("menu.file");
    t_click(MENU_SUB_PANEL, "menu.file.load");
    CHECK(stub_loads == 2 && menu_ui_is_open()); /* greyed out: nothing happened, the menu stays */
    stub_client = false;
    stub_host = stub_client = false;
    open_group("menu.session");
    CHECK(t_click(MENU_SUB_PANEL, "menu.session.join") && panel_find(JOIN_PANEL));
    panel_close_all();
    stub_host = true; /* greyed out while hosting */
    open_group("menu.session");
    t_click(MENU_SUB_PANEL, "menu.session.host");
    CHECK(!panel_find(HOST_PANEL));
    stub_host = false;
    menu_ui_close();
    panel_flush();
}

static void test_table_menu(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    add_wall((Hex){ 1, 1 });
    add_wall((Hex){ 1, 2 });
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.walls"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(false) == 0);
    panel_flush();
    /* greyed out without characters */
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.chars"));
    panel_flush();
    CHECK(!dialog_is_open());
    panel_close_all();
    panel_flush();
    /* players don't get the group */
    stub_client = true;
    menu_ui_toggle(0, 40);
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(MENU_PANEL, "menu.table", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    reset_table();
}

static void test_table_background(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    /* the picture: the PNG dialog for the background */
    stub_file_requests = 0;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.bg") && stub_file_requests == 1 && stub_file_kind == ACTION_BACKGROUND);
    panel_flush();
    /* removing: greyed out without one; with one it sends OP_SET_BACKGROUND without an image */
    gh->backgroundImage = NULL;
    open_group("menu.table");
    Texture *fake = vkr_texture_create(2, 2, NULL, false);
    gfx_set_background_texture(fake);
    CHECK(stub_background == fake);
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.nobg") && stub_background == fake); /* greyed out: gh has none */
    panel_close_all();
    panel_flush();
    gh->backgroundImage = fake;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.nobg") && stub_background == NULL);
    gh->backgroundImage = NULL;
    vkr_texture_release(fake);
    panel_close_all();
    panel_flush();
    /* the grid */
    bool flat = gh->isFlat;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.grid") && gh->isFlat != flat);
    panel_close_all();
    panel_flush();
    cmd_grid_toggle();
    CHECK(gh->isFlat == flat);
    reset_table();
}

static void test_table_toggles(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    gh->testMode = false;
    stub_gm_toggles = 0;
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.gm") && stub_gm_toggles == 1);
    panel_close_all();
    panel_flush();
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.tm") && gh->testMode && strstr(stub_last_log, "Test mode on"));
    panel_close_all();
    panel_flush();
    open_group("menu.table");
    t_click(MENU_SUB_PANEL, "menu.table.tm");
    CHECK(!gh->testMode && strstr(stub_last_log, "Test mode off"));
    panel_close_all();
    panel_flush();
    /* the labels follow */
    char t[64];
    gh->gameMaster = true;
    menu_ui_item_label("menu.table.gm", t, sizeof(t));
    CHECK(!strcmp(t, "Turn off GM mode (free moves)"));
    gh->gameMaster = false;
    menu_ui_item_label("menu.table.gm", t, sizeof(t));
    CHECK(!strcmp(t, "Turn on GM mode (free moves)"));
    menu_ui_item_label("menu.table.tm", t, sizeof(t));
    CHECK(!strcmp(t, "Turn on test mode"));
    reset_table();
}

/* ---- Host and Join dialogs (B3) ---- */

static bool t_type_text(const void *arg) { return hud_text_input((const char *)arg); }

static void test_host_dialog(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_host = stub_client = stub_joining = false;
    stub_host_ok = true;
    stub_code_ready = false;
    stub_hosts = 0;
    session_ui_host_open();
    CHECK(panel_find(HOST_PANEL) && panel_any_modal());
    panel_update(false);
    CHECK(panel_text_focused()); /* the name field */
    panel_run_on_top(t_type_text, "2");
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ENTER)); /* Enter = Host */
    CHECK(stub_hosts == 1 && !strcmp(stub_host_name, "GM2") && !stub_host_direct);
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(HOST_PANEL, "host.copy", &r) && panel_part_rect(HOST_PANEL, "host.status", &r));
    stub_code_ready = true;
    panel_update(false);
    CHECK(t_click(HOST_PANEL, "host.close") && !panel_find(HOST_PANEL));
    /* a failed :host keeps the form */
    stub_host = false;
    stub_host_ok = false;
    session_ui_host_open();
    panel_update(false);
    CHECK(t_click(HOST_PANEL, "host.ok") && stub_hosts == 2 && panel_part_rect(HOST_PANEL, "host.name", &r));
    panel_close_all();
    panel_flush();
    stub_host_ok = true;
}

static void test_join_dialog(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_host = stub_client = stub_joining = false;
    stub_join_ok = true;
    stub_joins = stub_leaves = 0;
    session_ui_join_open();
    panel_update(false);
    CHECK(panel_text_focused());
    CHECK(!panel_key(PANEL_KEY_ENTER) || stub_joins == 0); /* greyed out while empty */
    panel_run_on_top(t_type_text, "toh1-ABCD");
    panel_key(PANEL_KEY_TAB);
    panel_run_on_top(t_type_text, "Bob");
    panel_update(false);
    /* a failed join keeps the dialog (it shows session_end_reason) */
    stub_join_ok = false;
    snprintf(stub_end_reason, sizeof(stub_end_reason), "That is not a valid join code.");
    CHECK(t_click(JOIN_PANEL, "join.ok") && stub_joins == 1);
    panel_update(false);
    CHECK(panel_find(JOIN_PANEL) && !stub_joining);
    stub_join_ok = true;
    stub_end_reason[0] = '\0';
    CHECK(t_click(JOIN_PANEL, "join.ok") && stub_joins == 2);
    CHECK(!strcmp(stub_join_code, "toh1-ABCD") && !strcmp(stub_join_name, "Bob"));
    panel_update(false);
    CHECK(panel_find(JOIN_PANEL)); /* joining */
    stub_joining = false; /* joined */
    stub_client = true;
    panel_update(false);
    CHECK(!panel_find(JOIN_PANEL));
    /* Cancel while joining stops it */
    stub_client = false;
    session_ui_join_open();
    panel_update(false);
    panel_run_on_top(t_type_text, "c");
    panel_key(PANEL_KEY_TAB);
    panel_run_on_top(t_type_text, "n");
    panel_update(false);
    t_click(JOIN_PANEL, "join.ok");
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && stub_leaves == 1 && !panel_find(JOIN_PANEL));
    panel_close_all();
    panel_flush();
    stub_client = stub_joining = false;
}

static void test_start_screen(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_host = stub_client = stub_joining = false;
    stub_loads = 0;
    start_ui_open();
    CHECK(panel_find(START_PANEL) && panel_any_modal());
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(START_PANEL, "start.quit", &r)); /* no Quit: :q */
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(START_PANEL)); /* Esc = Play */
    start_ui_open();
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.host") && panel_find(HOST_PANEL) && panel_find(START_PANEL));
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(HOST_PANEL) && panel_find(START_PANEL)); /* back to it */
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.load") && !panel_find(START_PANEL) && stub_loads == 1);
    start_ui_open();
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.settings") && panel_find(SETTINGS_PANEL) && panel_find(START_PANEL));
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(SETTINGS_PANEL) && panel_find(START_PANEL)); /* back */
    panel_flush();
    panel_update(false);
    CHECK(t_click(START_PANEL, "start.play") && !panel_find(START_PANEL));
    panel_flush();
}

/* The screen only needs redrawing while a toast fades */
static void test_toast_next_change(void) {
    const int still = TOAST_MS - TOAST_FADE_MS;
    toast_clear();
    CHECK(toast_next_change(1000) == -1);
    toast_push("one", 1000);
    toast_push("two", 1500);
    CHECK(toast_next_change(1500) == still - 500); /* the older one first */
    CHECK(toast_next_change(1000 + still - 1) == 1);
    CHECK(toast_next_change(1000 + still) == 0 && toast_next_change(1000 + TOAST_MS - 1) == 0);
    CHECK(toast_next_change(1000 + TOAST_MS) == 100); /* gone; "two" is next */
    CHECK(toast_next_change(1500 + TOAST_MS) == -1);
    toast_clear();
    toast_push("a", 1000);
    toast_push("b", 9000);
    CHECK(toast_next_change(9000) == still); /* the expired one doesn't count */
    toast_clear();
}

static void test_toast_switch(void) {
    toast_clear();
    toast_set_enabled(false);
    CHECK(!toast_enabled());
    toast_push("hidden", 100);
    CHECK(toast_visible(100) == 0);
    toast_push("a", 100);
    toast_set_enabled(true);
    CHECK(toast_enabled() && toast_visible(100) == 0); /* nothing comes back */
    toast_push("b", 100);
    CHECK(toast_visible(100) == 1);
    toast_push("c", 100);
    toast_set_enabled(false); /* turning them off clears what is shown */
    CHECK(toast_visible(100) == 0);
    toast_set_enabled(true);
    toast_clear();
}

/* ---- the Settings dialog (B4) ---- */

static void test_settings_dialog(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    settings_init(NULL); /* in memory only: test_settings left a file behind */
    static const char *const NAMES[] = { "purple", "red", "green", "yellow", "light", "dark", "black" };
    app.nthemes = 7;
    for (int i = 0; i < 7; i++) snprintf(app.themes[i].name, sizeof(app.themes[i].name), "%s", NAMES[i]);
    app.currentTheme = 4;
    stub_ui_steps = 0;
    stub_theme_changes = stub_log_clears = 0;
    toast_set_enabled(true);
    cmd_hud(1);
    settings_ui_open();
    CHECK(panel_find(SETTINGS_PANEL) && panel_any_modal());
    panel_update(false);
    /* the theme choice: option 5 is "dark" */
    HudEvent ev = { .type = HUD_EV_CHOICE, .key = "set.theme", .value = 5 };
    settings_ui_event(&ev);
    CHECK(stub_theme_changes == 1 && !strcmp(settings_get("theme"), "dark"));
    ev = (HudEvent){ .type = HUD_EV_STEP, .key = "set.ui", .value = 1 };
    settings_ui_event(&ev);
    CHECK(stub_ui_steps == 1);
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.toasts", .value = 1 }; /* Off */
    settings_ui_event(&ev);
    CHECK(!toast_enabled() && !strcmp(settings_get("toasts"), "off"));
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.hud", .value = 1 }; /* Hidden */
    settings_ui_event(&ev);
    hud_select(NULL);
    CHECK(!hud_visible());
    bool dbg = app.debugMode;
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.coords", .value = dbg ? 0 : 1 };
    settings_ui_event(&ev);
    CHECK(app.debugMode == !dbg);
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "set.coords", .value = app.debugMode ? 1 : 0 }; /* no change */
    settings_ui_event(&ev);
    CHECK(app.debugMode == !dbg);
    app.debugMode = dbg;
    CHECK(t_click(SETTINGS_PANEL, "set.clear") && stub_log_clears == 1);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(SETTINGS_PANEL));
    panel_flush();
    toast_set_enabled(true);
    cmd_hud(1);
    app.nthemes = 0;
}

/* ---- the Controls help (B5) ---- */

static void test_help(void) {
    CHECK(HELP_PAGES == 5 && !strcmp(help_page_name(0), "Map") && !strcmp(help_page_name(4), "Console"));
    for (int i = 0; i < HELP_PAGES; i++) {
        const char *t = help_page_text(i);
        CHECK(t && t[0] && strlen(t) < HUD_LABEL_MAX); /* fits a label */
        TextSpan sp[HUD_MAX_LABEL_LINES + 4];
        int lines = text_wrap(FONT_PLAIN, HUD_THEME.font, t, HELP_WIDTH, sp, HUD_MAX_LABEL_LINES + 4);
        CHECK(lines <= HUD_MAX_LABEL_LINES); /* nothing is cut off (with the test's text widths) */
    }
    CHECK(help_page_name(HELP_PAGES)[0] == '\0' && help_page_text(-1)[0] == '\0');
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    help_ui_open();
    CHECK(panel_find(HELP_PANEL) && panel_any_modal());
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(HELP_PANEL, "help.tabs", &r) && panel_part_rect(HELP_PANEL, "help.text", &r));
    HudEvent ev = { .type = HUD_EV_CHOICE, .key = "help.tabs", .value = 3 };
    help_ui_event(&ev);
    CHECK(help_ui_page() == 3);
    CHECK(t_click(HELP_PANEL, "help.close") && !panel_find(HELP_PANEL));
    help_ui_open(); /* opens on the last page */
    CHECK(help_ui_page() == 3);
    help_ui_open(); /* already open: nothing changes */
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find(HELP_PANEL));
    panel_flush();
    /* ☰ → Help → Controls… */
    open_group("menu.help");
    CHECK(t_click(MENU_SUB_PANEL, "menu.help.controls") && panel_find(HELP_PANEL));
    panel_close_all();
    panel_flush();
}

/* ---- the session chip (C1) ---- */

static void test_session_chip(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    char t[HUD_TEXT_MAX];
    stub_host = stub_client = stub_joining = false;
    CHECK(!session_chip_text(t, sizeof(t)));
    session_chip_update();
    CHECK(!panel_find(SESSION_CHIP_PANEL));
    stub_host = true;
    stub_code_ready = false;
    CHECK(session_chip_text(t, sizeof(t)) && !strcmp(t, "Hosting · connecting…"));
    stub_code_ready = true;
    stub_player_count = 0;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Hosting · no players"));
    stub_player_count = 1;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Hosting · 1 player"));
    stub_player_count = 3;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Hosting · 3 players"));
    session_chip_update();
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(SESSION_CHIP_PANEL, "panel", &r) && r.x + r.w > 760 && r.y < 20); /* top right */
    /* the chip's menu: Stop hosting asks first */
    CHECK(t_click(SESSION_CHIP_PANEL, "chip.btn") && panel_find(SESSION_CHIP_MENU));
    panel_update(false);
    CHECK(t_click(SESSION_CHIP_MENU, "chip.stop") && dialog_is_open() && stub_unhosts == 0);
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_unhosts == 1 && !stub_host);
    session_chip_update(); /* not hosting any more: the chip goes */
    CHECK(!panel_find(SESSION_CHIP_PANEL));
    /* a player */
    stub_client = true;
    stub_player_count = 2;
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "At the table as alice · 2 players"));
    stub_client = false;
    stub_joining = true; /* session_is_client, but not ready */
    session_chip_text(t, sizeof(t));
    CHECK(!strcmp(t, "Joining…"));
    session_chip_update();
    panel_update(false);
    t_click(SESSION_CHIP_PANEL, "chip.btn");
    panel_update(false);
    CHECK(t_click(SESSION_CHIP_MENU, "chip.leave") && dialog_is_open());
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_leaves >= 1 && !stub_joining);
    session_chip_update();
    panel_close_all();
    panel_flush();
    stub_player_count = 0;
}

/* ---- deleting without the console (D5) ---- */

static void test_delete_commands(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *a = add_character((Hex){ 0, 0 }, 3, "");
    add_character((Hex){ 0, 1 }, 3, "");
    add_wall((Hex){ 2, 2 });
    add_wall((Hex){ 2, 3 });
    CHECK(cmd_count(true) == 2 && cmd_count(false) == 2);
    uint32_t id = a->id;
    cmd_delete_ids(&id, 1);
    CHECK(cmd_count(true) == 1 && !entity_by_id(id));
    cmd_delete_all(false);
    CHECK(cmd_count(false) == 0 && cmd_count(true) == 1);
    /* the confirmed forms ask first */
    cmd_confirm_delete_all(true);
    panel_flush();
    CHECK(dialog_is_open() && cmd_count(true) == 1);
    panel_update(false);
    CHECK(t_click("dialog", "dialog.cancel") && cmd_count(true) == 1);
    panel_flush();
    cmd_confirm_delete_all(true);
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && cmd_count(true) == 0);
    panel_flush();
    /* players: refused, as :c delete is */
    add_wall((Hex){ 2, 2 });
    stub_client = true;
    cmd_delete_all(false);
    CHECK(cmd_count(false) == 1 && strstr(stub_last_log, "Only the GM"));
    stub_client = false;
    reset_table();
}

/* ---- give the selection to a player (C2) ---- */

static void test_give_selected(void) {
    reset_table();
    stub_client = false;
    Entity *a = add_character((Hex){ 0, 0 }, 3, ""), *b = add_character((Hex){ 0, 1 }, 3, "");
    add_wall((Hex){ 0, 2 });
    da_clear(&app.selectedEntities);
    CHECK(cmd_give_selected("bob") == 0 && strstr(stub_last_log, "Select characters first"));
    da_push(&app.selectedEntities, a->id);
    da_push(&app.selectedEntities, b->id);
    CHECK(cmd_give_selected("bob") == 2 && !strcmp(a->owner, "bob") && !strcmp(b->owner, "bob"));
    CHECK(strstr(stub_last_log, "2 character(s) now belong to bob"));
    da_clear(&app.selectedEntities);
    reset_table();
}

/* ---- the Players panel (C2) ---- */

static void t_player(int i, const char *name, bool gm, bool me) {
    stub_players[i] = (SessionPlayer){ .color = 0x3A7BFF, .colorName = gm ? "gold" : "blue", .gm = gm, .me = me };
    snprintf(stub_players[i].name, sizeof(stub_players[i].name), "%s", name);
}

static void test_players_panel(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_host = true;
    stub_client = false;
    stub_kicks = stub_bans_made = stub_unbans = 0;
    t_player(0, "anna", true, true);
    t_player(1, "bob", false, false);
    t_player(2, "kiri", false, false);
    stub_nplayers = 3;
    char line[HUD_TEXT_MAX];
    players_ui_line(&stub_players[0], line, sizeof(line));
    CHECK(!strcmp(line, "anna (GM, you) · gold"));
    players_ui_line(&stub_players[1], line, sizeof(line));
    CHECK(!strcmp(line, "bob · blue"));
    players_ui_open();
    CHECK(panel_find(PLAYERS_PANEL) && !panel_any_modal());
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(PLAYERS_PANEL, "pl.0.kick", &r)); /* not for the GM's own row */
    CHECK(panel_part_rect(PLAYERS_PANEL, "pl.1.kick", &r) && panel_part_rect(PLAYERS_PANEL, "pl.2.ban", &r));
    /* Give selected: greyed out without a selection, then gives */
    Entity *c = add_character((Hex){ 0, 0 }, 3, "");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, c->id);
    panel_update(false);
    CHECK(t_click(PLAYERS_PANEL, "pl.1.give") && !strcmp(c->owner, "bob"));
    /* Kick asks, then kicks the player of that row */
    CHECK(t_click(PLAYERS_PANEL, "pl.2.kick") && dialog_is_open() && stub_kicks == 0);
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_kicks == 1 && !strcmp(stub_kicked, "kiri"));
    panel_update(false);
    CHECK(t_click(PLAYERS_PANEL, "pl.1.ban"));
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && stub_bans_made == 1 && !strcmp(stub_banned, "bob"));
    /* pages: 8 people are two pages of 6 */
    for (int i = 3; i < 8; i++) t_player(i, "p", false, false);
    stub_nplayers = 8;
    panel_update(false);
    CHECK(t_click(PLAYERS_PANEL, "pl.next") && players_ui_page() == 1);
    panel_update(false);
    CHECK(!panel_part_rect(PLAYERS_PANEL, "pl.2.kick", &r)); /* page 2 has rows 0 and 1 only */
    /* the bans */
    stub_nbans = 1;
    snprintf(stub_ban_names[0], sizeof(stub_ban_names[0]), "max");
    CHECK(t_click(PLAYERS_PANEL, "pl.bans") && panel_find(BANS_PANEL));
    panel_update(false);
    CHECK(t_click(BANS_PANEL, "ban.0.unban") && stub_unbans == 1 && !strcmp(stub_unbanned, "max"));
    /* a player sees no buttons */
    panel_close_all();
    panel_flush();
    stub_host = false;
    stub_client = true;
    stub_nplayers = 3;
    players_ui_open();
    panel_update(false);
    CHECK(!panel_part_rect(PLAYERS_PANEL, "pl.1.kick", &r) && !panel_part_rect(PLAYERS_PANEL, "pl.bans", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    stub_nplayers = stub_nbans = 0;
    da_clear(&app.selectedEntities);
    reset_table();
}

/* ---- the character sheet's draft (D1) ---- */

static void test_sheet_draft(void) {
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    e->attr[ATTR_STR] = 1;
    e->maxHealth = 15;
    e->maxStamina = 8;
    snprintf(e->name, sizeof(e->name), "Mao");
    SheetDraft d;
    sheet_draft_open(&d, e);
    CHECK(d.id == e->id && !d.dirty && !strcmp(d.name, "Mao") && !strcmp(d.num[SHEET_MAXHP], "15"));
    /* not changed: follows the character */
    e->maxHealth = 20;
    sheet_draft_refresh(&d, e);
    CHECK(!strcmp(d.num[SHEET_MAXHP], "20"));
    /* a changed attribute shows the stats it gives where they weren't changed */
    sheet_draft_step_attr(&d, ATTR_STR, 1); /* STR 2: max HP 12 + 3 * 2 */
    sheet_draft_refresh(&d, e);
    CHECK(d.attr[ATTR_STR] == 2 && !strcmp(d.num[SHEET_MAXHP], "18") && (d.dirty & SHEET_DIRTY_ATTR(ATTR_STR)));
    /* a stat typed by hand wins */
    sheet_draft_set_num(&d, SHEET_MAXHP, "40");
    sheet_draft_refresh(&d, e);
    CHECK(!strcmp(d.num[SHEET_MAXHP], "40"));
    /* the ops: only the changed bits */
    Op ops[SHEET_OPS_MAX];
    char err[HUD_LABEL_MAX];
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1);
    CHECK(ops[0].type == OP_SET_STATS && ops[0].statMask == (STAT_STR | STAT_MAXHEALTH));
    CHECK(ops[0].attr[ATTR_STR] == 2 && ops[0].maxHealth == 40);
    CHECK(ops[0].ids.count == 1 && ops[0].ids.items[0] == e->id);
    op_free(&ops[0]);
    /* bad numbers and names say why */
    sheet_draft_set_num(&d, SHEET_SPEED, "fast");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == -1 && !strcmp(err, "Speed is a whole number from 0 to 1000"));
    sheet_draft_set_num(&d, SHEET_SPEED, "1001");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == -1);
    sheet_draft_set_num(&d, SHEET_SPEED, " 4 ");
    sheet_draft_set_name(&d, "");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == -1 && !strcmp(err, "Names are 1 to 32 bytes long"));
    sheet_draft_set_name(&d, "Mao Clausewitz");
    sheet_draft_set_size(&d, SIZE_HUGE);
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 2);
    CHECK((ops[0].statMask & STAT_SIZE) && ops[0].size == SIZE_HUGE && ops[0].speed == 4);
    CHECK(ops[1].type == OP_SET_NAME && !strcmp(ops[1].charName, "Mao Clausewitz") && ops[1].ids.count == 1);
    op_free(&ops[0]);
    op_free(&ops[1]);
    /* nothing changed: no ops */
    SheetDraft clean;
    sheet_draft_open(&clean, e);
    CHECK(sheet_draft_ops(&clean, ops, err, sizeof(err)) == 0);
    /* attributes stay in their range */
    for (int i = 0; i < 30; i++) sheet_draft_step_attr(&d, ATTR_AGI, 1);
    CHECK(d.attr[ATTR_AGI] == ATTR_MAX);
    /* revert */
    sheet_draft_open(&d, e);
    CHECK(!d.dirty && d.attr[ATTR_STR] == 1);
    /* the owner: "" = nobody */
    sheet_draft_open(&d, e);
    CHECK(!strcmp(d.owner, ""));
    snprintf(e->owner, sizeof(e->owner), "anna");
    sheet_draft_refresh(&d, e);
    CHECK(!strcmp(d.owner, "anna"));
    sheet_draft_set_owner(&d, "bob smith");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == -1 &&
          !strcmp(err, "Player names are 1 to 24 bytes long, without spaces"));
    sheet_draft_set_owner(&d, "bob");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1);
    CHECK(ops[0].type == OP_SET_OWNER && !strcmp(ops[0].name, "bob") && ops[0].ids.items[0] == e->id);
    op_free(&ops[0]);
    sheet_draft_set_owner(&d, "");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1 && ops[0].name[0] == '\0');
    op_free(&ops[0]);
    /* the party: "" = none */
    sheet_draft_open(&d, e);
    sheet_draft_set_party(&d, "Silver Hand");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1);
    CHECK(ops[0].type == OP_SET_PARTY && !strcmp(ops[0].party, "Silver Hand") && ops[0].ids.items[0] == e->id);
    op_free(&ops[0]);
    sheet_draft_set_party(&d, "");
    CHECK(sheet_draft_ops(&d, ops, err, sizeof(err)) == 1 && ops[0].party[0] == '\0');
    op_free(&ops[0]);
    reset_table();
}

/* ---- the sheet panel (D1) ---- */

static void test_sheet_panel(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    snprintf(e->name, sizeof(e->name), "Mao");
    e->maxHealth = 15;
    sheet_ui_open(e->id);
    CHECK(panel_find(SHEET_PANEL) && !panel_any_modal() && sheet_ui_character() == e->id);
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(SHEET_PANEL, "sh.maxhp", &r) && panel_part_rect(SHEET_PANEL, "sh.str", &r));
    CHECK(panel_part_rect(SHEET_PANEL, "panel", &r) && r.x + r.w > 950); /* the right edge */
    /* Apply is greyed out without changes */
    CHECK(t_click(SHEET_PANEL, "sh.apply") && e->attr[ATTR_STR] == 0);
    HudEvent ev = { .type = HUD_EV_STEP, .key = "sh.str", .value = 1 };
    sheet_ui_event(&ev);
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.apply") && e->attr[ATTR_STR] == 1 && e->maxHealth == 15); /* 12 + 3 */
    /* a typed number; a bad one keeps the draft and changes nothing */
    ev = (HudEvent){ .type = HUD_EV_TEXT, .key = "sh.speed", .text = "x" };
    sheet_ui_event(&ev);
    panel_update(false);
    t_click(SHEET_PANEL, "sh.apply");
    CHECK(e->speed == 3 && sheet_ui_dirty());
    CHECK(t_click(SHEET_PANEL, "sh.revert") && !sheet_ui_dirty());
    /* the picture at once */
    stub_icon_requests = 0;
    CHECK(t_click(SHEET_PANEL, "sh.picture") && stub_icon_requests == 1 && stub_icon_for == e->id);
    /* closing with changes asks first */
    ev = (HudEvent){ .type = HUD_EV_TEXT, .key = "sh.name", .text = "Kiri" };
    sheet_ui_event(&ev);
    CHECK(panel_key(PANEL_KEY_ESCAPE)); /* the top panel's cancel button: sh.close */
    panel_flush();
    CHECK(dialog_is_open() && panel_find(SHEET_PANEL));
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && !panel_find(SHEET_PANEL) && !strcmp(e->name, "Mao")); /* Discard */
    panel_flush();
    /* an owner gets the name field and no stats fields; a party member a read-only sheet */
    snprintf(e->owner, sizeof(e->owner), "alice");
    stub_client = true;
    sheet_ui_open(e->id);
    panel_update(false);
    CHECK(panel_part_rect(SHEET_PANEL, "sh.name", &r) && !panel_part_rect(SHEET_PANEL, "sh.maxhp", &r));
    panel_close_all();
    panel_flush();
    Entity *f = add_character((Hex){ 0, 1 }, 3, "bob");
    snprintf(f->party, sizeof(f->party), "Heroes");
    snprintf(e->party, sizeof(e->party), "Heroes");
    sheet_ui_open(f->id);
    panel_update(false);
    CHECK(!panel_part_rect(SHEET_PANEL, "sh.name", &r) && panel_part_rect(SHEET_PANEL, "sh.close", &r));
    /* the character goes away: the sheet closes */
    panel_close_all();
    panel_flush();
    stub_client = false;
    sheet_ui_open(f->id);
    Op del = { .type = OP_DELETE };
    da_push(&del.ids, f->id);
    ops_submit(&del);
    op_free(&del);
    panel_update(false);
    panel_flush();
    CHECK(!panel_find(SHEET_PANEL));
    reset_table();
}

static void test_sheet_owner(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    stub_nplayers = 2;
    stub_players[0] = (SessionPlayer){ .colorName = "gold", .gm = true, .me = true };
    snprintf(stub_players[0].name, sizeof(stub_players[0].name), "gm");
    stub_players[1] = (SessionPlayer){ .colorName = "blue" };
    snprintf(stub_players[1].name, sizeof(stub_players[1].name), "anna");
    sheet_ui_open(e->id);
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(SHEET_PANEL, "sh.owner", &r));
    CHECK(t_click(SHEET_PANEL, "sh.players") && panel_find(SHEET_OWNERS_PANEL));
    panel_update(false);
    CHECK(panel_part_rect(SHEET_OWNERS_PANEL, "own.1", &r) && !panel_part_rect(SHEET_OWNERS_PANEL, "own.0", &r));
    CHECK(t_click(SHEET_OWNERS_PANEL, "own.1") && !panel_find(SHEET_OWNERS_PANEL)); /* anna; the GM isn't listed */
    CHECK(sheet_ui_dirty() && e->owner[0] == '\0');                                  /* waits for Apply */
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.apply") && !strcmp(e->owner, "anna"));
    t_click(SHEET_PANEL, "sh.players");
    panel_update(false);
    CHECK(t_click(SHEET_OWNERS_PANEL, "own.none"));
    panel_update(false);
    t_click(SHEET_PANEL, "sh.apply");
    CHECK(e->owner[0] == '\0');
    /* a player's sheet has no Owner row */
    panel_close_all();
    panel_flush();
    snprintf(e->owner, sizeof(e->owner), "alice");
    stub_client = true;
    sheet_ui_open(e->id);
    panel_update(false);
    CHECK(!panel_part_rect(SHEET_PANEL, "sh.owner", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    stub_nplayers = 0;
    reset_table();
}

static void test_sheet_party(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    Entity *f = add_character((Hex){ 0, 1 }, 3, "");
    snprintf(f->party, sizeof(f->party), "Heroes");
    sheet_ui_open(e->id);
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.parties") && panel_find(SHEET_PARTIES_PANEL));
    panel_update(false);
    CHECK(t_click(SHEET_PARTIES_PANEL, "ptl.0") && !panel_find(SHEET_PARTIES_PANEL));
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.apply") && !strcmp(e->party, "Heroes"));
    t_click(SHEET_PANEL, "sh.parties");
    panel_update(false);
    t_click(SHEET_PARTIES_PANEL, "ptl.none");
    panel_update(false);
    t_click(SHEET_PANEL, "sh.apply");
    CHECK(e->party[0] == '\0');
    panel_close_all();
    panel_flush();
    reset_table();
}

static void test_parties_panel(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    for (int i = 0; i < 7; i++) { /* 7 parties: two pages */
        Entity *e = add_character((Hex){ 0, i }, 3, "");
        snprintf(e->party, sizeof(e->party), "P%d", i);
    }
    parties_ui_open();
    panel_update(false);
    HudRect r;
    CHECK(panel_find(PARTIES_PANEL) && panel_part_rect(PARTIES_PANEL, "pa.4", &r));
    t_click(PARTIES_PANEL, "pa.prev"); /* greyed out on the first page: no change */
    CHECK(parties_ui_page() == 0);
    CHECK(t_click(PARTIES_PANEL, "pa.next") && parties_ui_page() == 1);
    char line[PARTIES_LINE_MAX];
    parties_ui_line(0, line, sizeof(line));
    CHECK(!strncmp(line, "P5: ", 4));
    CHECK(t_click(PARTIES_PANEL, "pa.close") && !panel_find(PARTIES_PANEL));
    panel_flush();
    /* nothing to list */
    reset_table();
    parties_ui_open();
    panel_update(false);
    parties_ui_line(0, line, sizeof(line));
    CHECK(!strcmp(line, "No parties"));
    stub_client = true;
    parties_ui_line(0, line, sizeof(line));
    CHECK(!strcmp(line, "None of your characters is in a party"));
    stub_client = false;
    panel_close_all();
    panel_flush();
}

/* ---- quick HP and stamina changes (D2) ---- */

static void t_quick(const char *text, const char *button) {
    HudEvent ev = { .type = HUD_EV_TEXT, .key = "qk.n", .text = text };
    quick_ui_event(&ev);
    panel_update(false);
    t_click(QUICK_PANEL, button);
}

static void test_quick_change(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *e = add_character((Hex){ 0, 0 }, 3, "");
    e->maxHealth = e->health = 20;
    e->maxStamina = e->stamina = 9;
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    CHECK(panel_find(QUICK_PANEL) && !panel_any_modal());
    panel_update(false);
    CHECK(panel_text_focused());
    t_quick("4", "qk.minus");
    CHECK(e->health == 16 && !panel_find(QUICK_PANEL)); /* applied and closed */
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("2", "qk.plus");
    CHECK(e->health == 18);
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("-5", "qk.set");
    CHECK(e->health == -5);
    /* greyed out: not a number, or a negative damage */
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("x", "qk.minus");
    CHECK(e->health == -5 && panel_find(QUICK_PANEL));
    t_quick("-3", "qk.minus");
    CHECK(e->health == -5);
    panel_close_all();
    panel_flush();
    /* stamina: spend, recover (up to max), set; spending too much is refused */
    quick_ui_open(e->id, QUICK_STAMINA, 100, 500);
    t_quick("3", "qk.minus");
    CHECK(e->stamina == 6);
    quick_ui_open(e->id, QUICK_STAMINA, 100, 500);
    t_quick("10", "qk.plus");
    CHECK(e->stamina == 9);
    quick_ui_open(e->id, QUICK_STAMINA, 100, 500);
    t_quick("20", "qk.minus");
    CHECK(e->stamina == 9 && strstr(stub_last_log, "Not enough stamina"));
    panel_close_all();
    panel_flush();
    /* a player and someone else's character: greyed out */
    stub_client = true;
    snprintf(e->owner, sizeof(e->owner), "bob");
    quick_ui_open(e->id, QUICK_HP, 100, 500);
    t_quick("1", "qk.minus");
    CHECK(e->health == -5);
    panel_close_all();
    panel_flush();
    stub_client = false;
    reset_table();
}

/* ---- the wall tool (E1) ---- */

static int count_walls_on(Hex h) {
    int n = 0;
    for (int i = 0; i < gh->entities.count; i++)
        n += gh->entities.items[i]->type != ENTITY_CHARACTER && entity_occupies(gh->entities.items[i], h);
    return n;
}

static void test_wall_tool(void) {
    reset_table();
    stub_client = false;
    wall_tool_set_brush(NULL);
    CHECK(!wall_tool_begin(false)); /* no picture: no stroke */
    CHECK(!wall_tool_active());
    Texture *pic = vkr_texture_create(4, 4, NULL, false);
    wall_tool_set_brush(pic);
    vkr_texture_release(pic); /* the tool keeps its own reference */
    CHECK(wall_tool_brush() == pic);
    add_wall((Hex){ 0, 1 });
    /* paint: three tiles, one twice, one with a wall already */
    CHECK(wall_tool_begin(false) && wall_tool_active() && !wall_tool_erasing());
    wall_tool_add((Hex){ 0, 0 });
    wall_tool_add((Hex){ 0, 1 });
    wall_tool_add((Hex){ 0, 0 });
    wall_tool_add((Hex){ 0, 2 });
    CHECK(wall_tool_stroke()->count == 3);
    CHECK(wall_tool_paints((Hex){ 0, 0 }) && !wall_tool_paints((Hex){ 0, 1 }));
    int before = gh->entities.count;
    wall_tool_end();
    CHECK(!wall_tool_active() && gh->entities.count == before + 2);
    CHECK(count_walls_on((Hex){ 0, 0 }) == 1 && count_walls_on((Hex){ 0, 1 }) == 1 && count_walls_on((Hex){ 0, 2 }) == 1);
    /* erase: the walls on the stroke, nothing else */
    add_character((Hex){ 0, 3 }, 3, "");
    CHECK(wall_tool_begin(true) && wall_tool_erasing());
    wall_tool_add((Hex){ 0, 0 });
    wall_tool_add((Hex){ 0, 3 });
    wall_tool_add((Hex){ 5, 5 });
    wall_tool_end();
    CHECK(count_walls_on((Hex){ 0, 0 }) == 0 && count_walls_on((Hex){ 0, 1 }) == 1 && cmd_count(true) == 1);
    /* cancel: nothing */
    before = gh->entities.count;
    wall_tool_begin(false);
    wall_tool_add((Hex){ 4, 4 });
    wall_tool_cancel();
    CHECK(!wall_tool_active() && gh->entities.count == before);
    /* an empty stroke sends nothing */
    wall_tool_begin(false);
    wall_tool_end();
    CHECK(gh->entities.count == before);
    wall_tool_set_brush(NULL);
    reset_table();
}

extern int stub_wall_pictures, stub_tool_mode;

static void test_wall_strip(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    wall_ui_update(true, 36, 190);
    panel_update(false);
    CHECK(panel_find(WALL_STRIP_PANEL) && !panel_any_modal());
    HudRect r;
    CHECK(panel_part_rect(WALL_STRIP_PANEL, "panel", &r) && r.x >= 36 && r.x < 60);
    stub_wall_pictures = 0;
    CHECK(t_click(WALL_STRIP_PANEL, "wt.change") && stub_wall_pictures == 1);
    wall_ui_update(true, 36, 190); /* stays open, not opened twice */
    panel_flush();
    CHECK(panel_find(WALL_STRIP_PANEL));
    /* Esc: back to the Drag tool (the strip stays until the next frame's update closes it) */
    stub_tool_mode = -1;
    CHECK(panel_key(PANEL_KEY_ESCAPE));
    panel_flush();
    CHECK(stub_tool_mode == DRAG_MODE && panel_find(WALL_STRIP_PANEL));
    wall_ui_update(false, 0, 0);
    panel_flush();
    CHECK(!panel_find(WALL_STRIP_PANEL));
}

/* ---- waypoints without the console (E3) ---- */

extern int stub_centered;
extern Hex stub_center_tile;

static void test_waypoint_commands(void) {
    reset_table(); /* also clears the waypoints */
    stub_client = false;
    CHECK(cmd_waypoint_set("Camp", (Hex){ 3, 7 }) && !strcmp(stub_last_log, "Created waypoint Camp at [3|7]"));
    CHECK(cmd_find_waypoint("camp") && cmd_find_waypoint("camp")->tile.col == 7);
    CHECK(cmd_waypoint_set("camp", (Hex){ 1, 1 }) && !strcmp(stub_last_log, "Moved waypoint Camp to [1|1]"));
    CHECK(gh->waypoints.count == 1);
    CHECK(!cmd_waypoint_set("wp", (Hex){ 0, 0 }) && !strcmp(stub_last_log, "\"wp\" can't be used as a waypoint name"));
    CHECK(!cmd_waypoint_set("", (Hex){ 0, 0 }));
    CHECK(cmd_waypoint_name_problem("Camp") == NULL && cmd_waypoint_name_problem("") != NULL);
    CHECK(cmd_waypoint_delete("CAMP") && gh->waypoints.count == 0 && !strcmp(stub_last_log, "Deleted waypoint Camp"));
    CHECK(!cmd_waypoint_delete("Camp") && !strcmp(stub_last_log, "No waypoint named \"Camp\""));
    /* players: refused */
    stub_client = true;
    CHECK(!cmd_waypoint_set("Camp", (Hex){ 0, 0 }) && gh->waypoints.count == 0);
    stub_client = false;
    reset_table();
}

static void add_waypoint(const char *name, int row, int col) {
    Waypoint w = { .tile = { row, col } };
    snprintf(w.name, sizeof(w.name), "%s", name);
    da_push(&gh->waypoints, w);
}

static void test_waypoints_panel(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    for (int i = 0; i < 9; i++) {
        char n[8];
        snprintf(n, sizeof(n), "W%d", i);
        add_waypoint(n, i, 2 * i);
    }
    waypoints_ui_open();
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(WAYPOINTS_PANEL, "wp.7.go", &r) && panel_part_rect(WAYPOINTS_PANEL, "wp.7.del", &r));
    stub_centered = 0;
    CHECK(t_click(WAYPOINTS_PANEL, "wp.3.go") && stub_centered == 1 && stub_center_tile.col == 6);
    CHECK(panel_find(WAYPOINTS_PANEL)); /* stays open */
    /* page 2: one waypoint, the rows shrink */
    CHECK(t_click(WAYPOINTS_PANEL, "wp.next"));
    panel_update(false);
    CHECK(panel_part_rect(WAYPOINTS_PANEL, "wp.0.go", &r) && !panel_part_rect(WAYPOINTS_PANEL, "wp.1.go", &r));
    /* delete asks first */
    CHECK(t_click(WAYPOINTS_PANEL, "wp.0.del"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && gh->waypoints.count == 8);
    panel_flush();
    panel_update(false);
    CHECK(waypoints_ui_page() == 0); /* the last page went away */
    /* go to */
    HudEvent ev = { .type = HUD_EV_TEXT, .key = "wp.row", .text = "4" };
    waypoints_ui_event(&ev);
    ev = (HudEvent){ .type = HUD_EV_TEXT, .key = "wp.col", .text = "x" };
    waypoints_ui_event(&ev);
    stub_centered = 0;
    panel_update(false);
    t_click(WAYPOINTS_PANEL, "wp.go");
    CHECK(stub_centered == 0);
    ev.text = " 9 ";
    waypoints_ui_event(&ev);
    panel_update(false);
    CHECK(t_click(WAYPOINTS_PANEL, "wp.go") && stub_centered == 1 && stub_center_tile.row == 4 && stub_center_tile.col == 9);
    /* players: no Delete */
    panel_close_all();
    panel_flush();
    stub_client = true;
    waypoints_ui_open();
    panel_update(false);
    CHECK(panel_part_rect(WAYPOINTS_PANEL, "wp.0.go", &r) && !panel_part_rect(WAYPOINTS_PANEL, "wp.0.del", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    /* the name dialog: Create, then Move */
    da_clear(&gh->waypoints);
    waypoints_ui_name_open((Hex){ 2, 5 });
    panel_update(false);
    CHECK(panel_find(WAYPOINT_NAME_PANEL) && panel_any_modal());
    ev = (HudEvent){ .type = HUD_EV_TEXT, .key = "wn.name", .text = "Camp" };
    waypoints_ui_name_event(&ev);
    panel_update(false);
    CHECK(t_click(WAYPOINT_NAME_PANEL, "wn.ok") && gh->waypoints.count == 1 && !panel_find(WAYPOINT_NAME_PANEL));
    panel_flush();
    waypoints_ui_name_open((Hex){ 6, 6 });
    waypoints_ui_name_event(&ev);
    panel_update(false);
    CHECK(waypoints_ui_name_moves());
    t_click(WAYPOINT_NAME_PANEL, "wn.ok");
    CHECK(gh->waypoints.count == 1 && gh->waypoints.items[0].tile.row == 6);
    panel_flush();
    reset_table();
}

static void test_waypoint_entry(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    gh->winW = 1000;
    gh->winH = 800;
    radial_game_init();
    radial_use_config(NULL, 0);
    const RadialEntry *e = menu_entry("tile", "waypoint.create");
    CHECK(e && !strcmp(e->visible_if, "gm"));
    CHECK(radial_game_open(hex_center((Hex){ 5, 5 })) && !strcmp(radial_menu_id(), "tile"));
    rad_settle();
    radial_emit_action(e);
    panel_flush();
    CHECK(panel_find(WAYPOINT_NAME_PANEL));
    panel_close_all();
    panel_flush();
    rad_settle();
    radial_game_shutdown();
    reset_table();
}

/* ---- the labels at the top of the map (E4) ---- */

static void test_top_labels(void) {
    reset_table();
    TopLabel l[TOP_LABELS_MAX];
    gh->gameMaster = false;
    gh->testMode = false;
    CHECK(top_labels(l) == 0);
    gh->gameMaster = true;
    gh->testMode = true;
    int n = top_labels(l);
    CHECK(n == 2 && !strcmp(l[0].text, "GM MODE") && l[0].accent == HUD_ACCENT_GREY);
    CHECK(!strcmp(l[1].text, "TEST MODE") && l[1].accent == HUD_ACCENT_GOLD);
    gh->gameMaster = false;
    CHECK(top_labels(l) == 1 && !strcmp(l[0].text, "TEST MODE"));
    gh->testMode = false;
    reset_table();
}

/* ---- initiative without the console (F1) ---- */

static void test_init_commands(void) {
    reset_table();
    stub_client = false;
    Entity *a = add_character((Hex){ 0, 0 }, 3, "");
    Entity *b = add_character((Hex){ 0, 1 }, 3, "");
    Entity *wall = add_wall((Hex){ 3, 3 });
    da_push(&gh->selectedEntities, a->id);
    cmd_init_add_selected();
    CHECK(gh->init.count == 1 && game_is_in_initiative(a));
    cmd_init_add_selected(); /* already in: nothing */
    CHECK(gh->init.count == 1);
    cmd_init_add_all(); /* every character, as :i; no walls */
    CHECK(gh->init.count == 2 && game_is_in_initiative(b) && !game_is_in_initiative(wall));
    da_push(&gh->selectedEntities, wall->id);
    cmd_init_add_selected(); /* a wall only when it is selected, e.g. for a trap */
    CHECK(gh->init.count == 3 && game_is_in_initiative(wall));
    char name[CHAR_NAME_MAX + 16], want[32];
    entity_display_name(wall, name, sizeof(name));
    snprintf(want, sizeof(want), "Wall #%u", wall->id);
    CHECK(!strcmp(name, want));
    da_remove_at(&gh->selectedEntities, 1);
    CHECK(!gh->currentTurn);
    cmd_init_next(); /* starts the round */
    CHECK(gh->currentTurn == gh->init.items[0].entity);
    cmd_init_remove_selected();
    CHECK(gh->init.count == 2 && !game_is_in_initiative(a));
    cmd_init_clear();
    CHECK(gh->init.count == 0 && !gh->currentTurn);
    da_clear(&gh->selectedEntities);
    reset_table();
}

static void test_init_view(void) {
    reset_table();
    stub_client = false;
    Entity *e[10];
    for (int i = 0; i < 10; i++) e[i] = add_character((Hex){ 0, i }, 3, i == 2 ? "alice" : "");
    InitView v;
    init_view(&v, 0);
    CHECK(v.total == 0 && v.count == 0);
    cmd_init_add_all();
    init_view(&v, 0);
    CHECK(v.total == 10 && v.count == INIT_VIEW_PAGE && v.pages == 2);
    CHECK(v.entries[0].state == INIT_NEXT && v.entries[1].state == INIT_LATER); /* no turn yet: the first is next */
    CHECK(!strcmp(v.step, "Start round") && v.may_step);
    cmd_init_next();
    init_view(&v, 0);
    CHECK(v.entries[0].state == INIT_CURRENT && v.entries[1].state == INIT_NEXT && !strcmp(v.step, "Next"));
    CHECK(v.entries[0].place == 1 && v.entries[0].id == gh->init.items[0].entity->id);
    /* the page follows the turn */
    while (gh->currentTurnIndex < 8) cmd_init_next();
    init_view(&v, -1);
    CHECK(v.page == 1 && v.count == 2 && v.entries[0].state == INIT_CURRENT);
    /* a player: End my turn only on their own declaring turn */
    stub_client = true;
    init_view(&v, 0);
    bool mine = gh->currentTurn == e[2];
    CHECK(v.may_end_turn == mine);
    CHECK(mine || !strcmp(v.end_turn_why, "Not your turn"));
    stub_client = false;
    reset_table();
}

static void test_init_strip(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    add_character((Hex){ 2, 2 }, 3, "");
    add_character((Hex){ 2, 3 }, 3, "");
    /* no order: no strip; ☰ → Table starts one */
    init_ui_update();
    panel_flush();
    CHECK(!panel_find(INIT_PANEL));
    open_group("menu.table");
    CHECK(t_click(MENU_SUB_PANEL, "menu.table.initall") && gh->init.count == 2);
    panel_close_all();
    panel_flush();
    init_ui_update();
    panel_update(false);
    HudRect r;
    CHECK(panel_part_rect(INIT_PANEL, "it.0", &r) && panel_part_rect(INIT_PANEL, "it.1", &r) &&
          !panel_part_rect(INIT_PANEL, "it.2", &r));
    CHECK(t_click(INIT_PANEL, "it.step") && gh->currentTurn);
    /* Esc goes past the strip (the radial menu, a move, …), and the strip stays */
    CHECK(!panel_key(PANEL_KEY_ESCAPE));
    panel_flush();
    CHECK(panel_find(INIT_PANEL));
    /* a name: select and centre */
    stub_centered = 0;
    uint32_t first = gh->init.items[0].entity->id;
    CHECK(t_click(INIT_PANEL, "it.0") && stub_centered == 1 && gh->selectedEntities.count == 1 &&
          gh->selectedEntities.items[0] == first);
    /* End initiative asks */
    CHECK(t_click(INIT_PANEL, "it.clear"));
    panel_flush();
    panel_update(false);
    CHECK(t_click("dialog", "dialog.ok") && gh->init.count == 0);
    panel_flush();
    init_ui_update(); /* the order is gone: so is the strip */
    panel_flush();
    CHECK(!panel_find(INIT_PANEL));
    panel_close_all();
    panel_flush();
    reset_table();
}

/* ---- dice without the console (F2) ---- */

static void test_dice_format(void) {
    char b[256];
    int r[] = { 3, 4 };
    dice_format(b, sizeof(b), "anna", "2d6", r, 2, 0, 7);
    CHECK(!strcmp(b, "anna rolled 2d6: 3 + 4 = 7"));
    dice_format(b, sizeof(b), "You", "2d6-1", r, 2, -1, 6);
    CHECK(!strcmp(b, "You rolled 2d6-1: 3 + 4 - 1 = 6"));
    int many[DICE_LIST_MAX + 1];
    for (int i = 0; i <= DICE_LIST_MAX; i++) many[i] = 1;
    dice_format(b, sizeof(b), "bo", "21d4", many, DICE_LIST_MAX + 1, 0, 21);
    CHECK(!strcmp(b, "bo rolled 21d4: 21"));
    /* the history keeps the newest DICE_HISTORY_MAX, newest first */
    dice_history_clear();
    CHECK(dice_history_count() == 0 && !dice_history_get(0));
    for (int i = 0; i < DICE_HISTORY_MAX + 2; i++) {
        snprintf(b, sizeof(b), "roll %d", i);
        dice_history_add(b);
    }
    CHECK(dice_history_count() == DICE_HISTORY_MAX);
    CHECK(!strcmp(dice_history_get(0), "roll 6") && !strcmp(dice_history_get(DICE_HISTORY_MAX - 1), "roll 2"));
    CHECK(!dice_history_get(DICE_HISTORY_MAX));
    dice_history_clear();
}

extern bool stub_in_session;
extern char stub_session_roll[64];
extern int stub_dice_shown;

static void test_cmd_roll(void) {
    dice_history_clear();
    stub_in_session = false;
    stub_dice_shown = -1;
    CHECK(!cmd_roll("2x6") && strstr(stub_last_log, "Wrong dice syntax") && stub_dice_shown == -1);
    CHECK(cmd_roll("2d6+1") && stub_dice_shown == 2);
    CHECK(!strncmp(stub_last_log, "You rolled 2d6+1: ", 18) && dice_history_count() == 1);
    /* in a session the host rolls: nothing here until its answer */
    stub_in_session = true;
    stub_dice_shown = -1;
    CHECK(cmd_roll("1d20") && !strcmp(stub_session_roll, "1d20") && stub_dice_shown == -1);
    CHECK(dice_history_count() == 1);
    stub_in_session = false;
    dice_history_clear();
}

static bool t_focus_dice(const void *arg) { return hud_focus((const char *)arg); }

static void test_dice_tray(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    dice_history_clear();
    stub_in_session = false;
    /* View → Dice tray opens it; again closes it */
    open_group("menu.view");
    CHECK(t_click(MENU_SUB_PANEL, "menu.view.dice") && panel_find(DICE_PANEL));
    panel_flush();
    panel_update(false);
    /* count 2, modifier +1, d6: 2d6+1 */
    HudEvent up = { .type = HUD_EV_STEP, .value = +1 };
    up.key = "dt.count";
    dice_ui_event(&up);
    up.key = "dt.mod";
    dice_ui_event(&up);
    stub_dice_shown = -1;
    CHECK(t_click(DICE_PANEL, "dt.d6") && stub_dice_shown == 2 && strstr(stub_last_log, "rolled 2d6+1: "));
    /* the free field */
    panel_update(false);
    CHECK(panel_run_on_top(t_focus_dice, "dt.text"));
    CHECK(panel_run_on_top(t_type, "1d20-1"));
    CHECK(panel_run_on_top(t_enter, NULL) && stub_dice_shown == 1 && strstr(stub_last_log, "rolled 1d20-1: "));
    CHECK(dice_history_count() == 2 && strstr(dice_history_get(0), "1d20-1"));
    /* a wrong spec: the status line, nothing rolled */
    CHECK(panel_run_on_top(t_focus_dice, "dt.text"));
    CHECK(panel_run_on_top(t_type, "x"));
    stub_dice_shown = -1;
    CHECK(panel_run_on_top(t_enter, NULL) && stub_dice_shown == -1 && dice_history_count() == 2);
    CHECK(!strcmp(dice_ui_status(), CMD_ROLL_SYNTAX));
    dice_ui_toggle();
    panel_flush();
    CHECK(!panel_find(DICE_PANEL));
    dice_history_clear();
}

/* ---- the hotbar (F3) ---- */

static void test_start_action(void) {
    reset_table();
    stub_client = false;
    Entity *hero = add_character((Hex){ 10, 10 }, 6, "");
    Entity *orc = add_character((Hex){ 30, 30 }, 5, "");
    hero->speed = 4;
    hero->maxStamina = 8;
    hero->stamina = 4;
    CHECK(!strcmp(radial_game_action_why(hero->id, "move.walk"), move_result_text(OPR_NOT_IN_COMBAT)));
    CHECK(!strcmp(radial_game_action_why(0, "move.walk"), "No character"));
    CHECK(!strcmp(radial_game_action_why(hero->id, "nope"), "Unknown action"));
    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    game_next_turn();
    CHECK(radial_game_action_why(hero->id, "move.walk") == NULL);
    CHECK(radial_game_action_why(orc->id, "move.walk") != NULL); /* not its turn */
    radial_game_start_action(hero->id, "move.walk");
    CHECK(move_ui_active());
    CHECK(!strcmp(radial_game_action_why(hero->id, "stamina.recover"),
                  "Finish or cancel the current action first (Esc)"));
    move_ui_cancel();
    radial_game_start_action(hero->id, "stamina.recover");
    CHECK(hero->turnUsed == TURN_MINOR && strstr(stub_last_log, "declares Recover"));
    /* a player can't start another's */
    stub_client = true;
    CHECK(!strcmp(radial_game_action_why(hero->id, "move.walk"), "Not your character"));
    stub_client = false;
    reset_table();
}

static void test_hotbar_slots(void) {
    settings_init(NULL); /* no file: the values stay in memory */
    settings_set("hotbar", "");    /* an empty line: the defaults */
    hotbar_load();
    CHECK(!strcmp(hotbar_get(0), "move.walk") && !strcmp(hotbar_get(6), "dodge") && !hotbar_get(7));
    CHECK(!hotbar_get(-1) && !hotbar_get(HOTBAR_SLOTS));
    hotbar_set(7, "block.test");
    CHECK(!strcmp(hotbar_get(7), "block.test"));
    CHECK(!strcmp(settings_get("hotbar"), "move.walk,move.run,move.step,stamina.recover,stamina.full_recover,"
                                          "attack.test,dodge,block.test,,"));
    hotbar_set(0, NULL); /* empty */
    hotbar_set(1, "nope"); /* unknown: ignored */
    CHECK(!hotbar_get(0) && !strcmp(hotbar_get(1), "move.run"));
    /* a saved line with unknown ids and too few entries */
    settings_set("hotbar", "dodge,bogus,move.crawl");
    hotbar_load();
    CHECK(!strcmp(hotbar_get(0), "dodge") && !hotbar_get(1) && !strcmp(hotbar_get(2), "move.crawl") && !hotbar_get(3));
    /* the action list */
    int n;
    const HotbarAction *all = hotbar_actions(&n);
    CHECK(n == MOVE_COUNT + RECOVER_COUNT + ATTACK_COUNT + BLOCK_COUNT + DODGE_COUNT);
    const HotbarAction *walk = hotbar_action("move.walk");
    CHECK(walk && !strcmp(walk->label, "Walk") && walk->accent == HUD_ACCENT_MAJOR);
    CHECK(hotbar_action("move.step")->accent == HUD_ACCENT_MINOR && !hotbar_action("nope"));
    /* every action has an entry */
    for (int i = 0; i < n; i++)
        CHECK(move_action_by_id(all[i].id) >= 0 || recover_action_by_id(all[i].id) >= 0 ||
              attack_action_by_id(all[i].id) >= 0 || block_action_by_id(all[i].id) >= 0 ||
              dodge_action_by_id(all[i].id) >= 0);
    settings_free();
    hotbar_load(); /* the defaults again */
}

static void test_hotbar_use(void) {
    reset_table();
    stub_client = false;
    settings_init(NULL);
    hotbar_load();
    hud_game_init("resources");
    Entity *hero = add_character((Hex){ 10, 10 }, 6, "");
    Entity *orc = add_character((Hex){ 30, 30 }, 5, "");
    hero->speed = 4;
    hero->maxStamina = 8;
    hero->stamina = 4;
    Entity *order[2] = { hero, orc };
    double values[2] = { 0.9, 0.1 };
    game_initiative_list(order, values, 2);
    game_next_turn();
    da_push(&gh->selectedEntities, hero->id);
    hud_game_update(0);
    HudSlot s;
    CHECK(hud_get_slot("hotbar", 0, &s) && s.state == HUD_SLOT_AVAILABLE && !strcmp(s.label, "Walk"));
    CHECK(!strcmp(s.tip, "Walk: half your speed"));
    CHECK(hud_get_slot("hotbar", 7, &s) && s.state == HUD_SLOT_EMPTY);
    /* key 1: Walk's tile choice */
    CHECK(hud_game_key(SDLK_1) && move_ui_active());
    hud_game_update(0);
    CHECK(hud_get_slot("hotbar", 3, &s) && s.state == HUD_SLOT_UNAVAILABLE &&
          !strcmp(s.tip, "Rec: Finish or cancel the current action first (Esc)"));
    move_ui_cancel();
    /* key 4: Recover, declared at once (starting Walk cleared the selection, as on the map) */
    da_push(&gh->selectedEntities, hero->id);
    hud_game_update(0);
    CHECK(hud_game_key(SDLK_4) && hero->turnUsed == TURN_MINOR);
    /* the orc: not its turn */
    da_clear(&gh->selectedEntities);
    da_push(&gh->selectedEntities, orc->id);
    hud_game_update(0);
    CHECK(hud_get_slot("hotbar", 0, &s) && s.state == HUD_SLOT_UNAVAILABLE && strstr(s.tip, "Walk: "));
    CHECK(!hud_game_key(SDLK_1) && !move_ui_active());
    da_clear(&gh->selectedEntities);
    hud_game_shutdown();
    settings_free();
    reset_table();
}

static bool t_picker_labels(const void *arg) {
    (void)arg;
    const HudValue *dv = hud_value("hb.10"), *wv = hud_value("hb.3");
    return dv && !strcmp(dv->button.label, "Dodge: step to an adjacent tile; attacks on...") &&
           !strcmp(dv->button.tip, hotbar_action("dodge")->name) && wv &&
           !strcmp(wv->button.label, "Walk: half your speed") && !wv->button.tip[0];
}

static void test_hotbar_picker(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    settings_init(NULL);
    hotbar_load();
    hotbar_ui_open(7, 500, 600);
    panel_update(false);
    CHECK(panel_find(HOTBAR_PANEL));
    HudRect r;
    CHECK(panel_part_rect(HOTBAR_PANEL, "hb.0", &r) && panel_part_rect(HOTBAR_PANEL, "hb.empty", &r));
    /* a name too long for a button is cut at a word; the hover text has all of it */
    CHECK(panel_run_on_top(t_picker_labels, NULL));
    /* hb.N is hotbar_actions()[N]: block.test is the 9th */
    CHECK(t_click(HOTBAR_PANEL, "hb.8") && !strcmp(hotbar_get(7), "block.test"));
    panel_flush();
    CHECK(!panel_find(HOTBAR_PANEL));
    hotbar_ui_open(0, 500, 600);
    panel_update(false);
    CHECK(t_click(HOTBAR_PANEL, "hb.empty") && !hotbar_get(0));
    panel_flush();
    settings_free();
    hotbar_load();
}

/* ---- keyboard reachability (G2) ---- */

static const HudElement T_NAV_FIELD[] = { { .type = HUD_TEXTFIELD, .key = "n.a", .width = 100 } };
static const HudElement T_NAV_BTNS[] = {
    { .type = HUD_BUTTON, .key = "n.b", .label = "B", .width = 60 },
    { .type = HUD_BUTTON, .key = "n.c", .label = "C", .width = 60 },
    { .type = HUD_STEPPER, .key = "n.d", .width = 112 },
};
static const HudRow T_NAV_ROWS[] = { { T_NAV_FIELD, 1 }, { T_NAV_BTNS, 3 } };
static HudEvent t_nav_ev[8];
static int t_nav_n;
static void t_nav_events(const HudEvent *ev) {
    if (t_nav_n < 8) t_nav_ev[t_nav_n++] = *ev;
}

static void test_hud_nav(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    HudSurface *s = hud_surface_new(T_NAV_ROWS, 2);
    HudSurface *prev = hud_select(s);
    hud_set_screen(&scr);
    hud_set_event_handler(t_nav_events);
    hud_begin_frame();
    hud_set_textfield("n.a", "");
    hud_set_button("n.b", "B", true, NULL);
    hud_set_button("n.c", "C", false, "Not now");
    hud_set_stepper("n.d", "D", 1, 0, 5);
    t_nav_n = 0;
    CHECK(!hud_nav_key() && !hud_nav(HUD_NAV_PRESS)); /* nothing focused */
    CHECK(hud_nav(HUD_NAV_NEXT) && hud_focused() && !strcmp(hud_nav_key(), "n.a")); /* the field: text focus */
    CHECK(hud_nav(HUD_NAV_NEXT) && !hud_focused() && !strcmp(hud_nav_key(), "n.b"));
    CHECK(hud_nav(HUD_NAV_PRESS) && t_nav_n == 1 && t_nav_ev[0].type == HUD_EV_BUTTON && !strcmp(t_nav_ev[0].key, "n.b"));
    CHECK(hud_nav(HUD_NAV_RIGHT) && !strcmp(hud_nav_key(), "n.c")); /* a button: Right moves on */
    CHECK(!strcmp(hud_tooltip(), "Not now"));                        /* its tooltip shows */
    CHECK(!hud_nav(HUD_NAV_PRESS) && t_nav_n == 1);                  /* greyed out: nothing */
    CHECK(hud_nav(HUD_NAV_NEXT) && !strcmp(hud_nav_key(), "n.d"));
    CHECK(hud_nav(HUD_NAV_LEFT) && t_nav_n == 2 && t_nav_ev[1].type == HUD_EV_STEP && t_nav_ev[1].value == -1);
    CHECK(!strcmp(hud_nav_key(), "n.d")); /* a stepper: Left steps, the focus stays */
    CHECK(hud_nav(HUD_NAV_NEXT) && !strcmp(hud_nav_key(), "n.a")); /* wraps */
    CHECK(hud_nav(HUD_NAV_PREV) && !strcmp(hud_nav_key(), "n.d") && !hud_focused());
    hud_nav_clear();
    CHECK(!hud_nav_key());
    CHECK(hud_nav(HUD_NAV_PREV) && !strcmp(hud_nav_key(), "n.d")); /* from nothing: the last */
    /* a mouse press clears it */
    HudRect r;
    CHECK(hud_part_rect("n.b", &r));
    hud_mouse_down(r.x + 2, r.y + 2);
    hud_mouse_up(r.x + 2, r.y + 2);
    CHECK(!hud_nav_key());
    /* Tab from a field the mouse focused goes on from it; Esc in a field drops both focuses at once */
    CHECK(hud_focus("n.a") && !hud_nav_key() && hud_nav(HUD_NAV_NEXT) && !strcmp(hud_nav_key(), "n.b"));
    CHECK(hud_nav(HUD_NAV_PREV) && hud_focused() && hud_text_key(HUD_EDIT_ESCAPE) && !hud_focused() && !hud_nav_key());
    hud_set_event_handler(NULL);
    hud_select(prev);
    hud_surface_free(s);
}

static void test_panel_nav(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    panel_open(&T_FORM);
    panel_update(false);
    CHECK(!panel_nav_active());
    CHECK(!panel_key(PANEL_KEY_DOWN)); /* nothing focused: the arrows go on to the map */
    CHECK(panel_key(PANEL_KEY_TAB) && panel_text_focused());     /* the first field */
    CHECK(panel_key(PANEL_KEY_BACKTAB) && panel_nav_active() && !panel_text_focused()); /* back: wraps to OK */
    t_last[0] = '\0';
    CHECK(panel_key(PANEL_KEY_ENTER) && !strcmp(t_last, "t.ok")); /* Enter presses the focused button */
    panel_close_all();
    panel_flush();
    /* Esc drops the focus before it closes */
    panel_open(&T_FORM);
    panel_update(false);
    CHECK(panel_key(PANEL_KEY_BACKTAB) && panel_nav_active());
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_nav_active() && panel_find("t.form"));
    CHECK(panel_key(PANEL_KEY_ESCAPE) && !panel_find("t.form"));
    panel_flush();
}

static void test_radial_keys(void) {
    reset_table();
    stub_client = false;
    radial_game_init();
    radial_use_config(T_RADIAL, 1);
    radial_set_event_handler(rad_record);
    RadialScreen scr = { 1000, 800, 1 };
    radial_set_screen(&scr);
    RadialTarget tg = { 3, 4 };
    CHECK(!radial_key(RADIAL_KEY_NEXT)); /* closed */
    /* Next twice, Enter: Action 2 */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(radial_key(RADIAL_KEY_NEXT) && radial_key(RADIAL_KEY_NEXT) && radial_key(RADIAL_KEY_ENTER));
    CHECK(rad_nevents == 2 && !strcmp(rad_events[0].id, "action.2"));
    rad_settle();
    /* Prev from nothing: the last entry (GM action); a disabled one does nothing */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(radial_key(RADIAL_KEY_PREV) && radial_key(RADIAL_KEY_ENTER) && !strcmp(rad_events[0].id, "action.gm"));
    rad_settle();
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    for (int i = 0; i < 4; i++) radial_key(RADIAL_KEY_NEXT); /* Action 3: nothing on the tile */
    CHECK(radial_key(RADIAL_KEY_ENTER) && rad_nevents == 0 && radial_is_open());
    /* a submenu: Menu A, then Prev = its last entry (Option A6) */
    radial_key(RADIAL_KEY_PREV); /* Menu A */
    CHECK(radial_key(RADIAL_KEY_ENTER) && radial_depth() == 1 && !strcmp(radial_submenu_id(), "menu.a"));
    CHECK(radial_key(RADIAL_KEY_PREV) && radial_key(RADIAL_KEY_ENTER) && !strcmp(rad_events[0].id, "a.6"));
    rad_settle();
    /* Enter with nothing highlighted: the centre (here the menu's own action; Back in a submenu) */
    radial_open("tile", &tg, 500, 400);
    rad_nevents = 0;
    CHECK(radial_key(RADIAL_KEY_ENTER) && !strcmp(rad_events[0].id, "center"));
    rad_settle();
    radial_open("tile", &tg, 500, 400);
    radial_key(RADIAL_KEY_NEXT);
    radial_key(RADIAL_KEY_NEXT);
    radial_key(RADIAL_KEY_NEXT); /* Menu A */
    radial_key(RADIAL_KEY_ENTER);
    CHECK(radial_depth() == 1 && radial_key(RADIAL_KEY_ENTER) && radial_depth() == 0 && radial_is_open()); /* Back */
    radial_close();
    rad_settle();
    radial_set_event_handler(NULL);
    radial_game_shutdown();
    radial_use_config(NULL, 0);
    reset_table();
}

/* ---- levels ---- */

static void test_level_store(void) {
    reset_table();
    CHECK(level_at((Hex){ 3, 4 }) == 0 && levels_count() == 0);
    level_set((Hex){ 3, 4 }, 2);
    level_set((Hex){ -1, 7 }, -3);
    level_set((Hex){ 3, 2 }, 1);
    CHECK(levels_count() == 3 && level_at((Hex){ 3, 4 }) == 2 && level_at((Hex){ -1, 7 }) == -3);
    /* sorted by row, then column */
    CHECK(hex_eq(app.levels.items[0].tile, (Hex){ -1, 7 }) && hex_eq(app.levels.items[1].tile, (Hex){ 3, 2 }) &&
          hex_eq(app.levels.items[2].tile, (Hex){ 3, 4 }));
    level_set((Hex){ 3, 4 }, 5); /* changes it in place */
    CHECK(levels_count() == 3 && level_at((Hex){ 3, 4 }) == 5);
    level_set((Hex){ 3, 4 }, 0); /* level 0 is not stored */
    CHECK(levels_count() == 2 && level_at((Hex){ 3, 4 }) == 0);
    level_set((Hex){ 9, 9 }, 0); /* nothing to remove */
    CHECK(levels_count() == 2);
    level_set((Hex){ 0, 0 }, 1000); /* clamped */
    level_set((Hex){ 0, 1 }, -1000);
    CHECK(level_at((Hex){ 0, 0 }) == LEVEL_MAX && level_at((Hex){ 0, 1 }) == LEVEL_MIN);
    levels_clear();
    CHECK(levels_count() == 0 && level_at((Hex){ -1, 7 }) == 0);
}

/* The revision tells the cached drawing when it is outdated */
static void test_level_revision(void) {
    reset_table();
    unsigned r = levels_revision();
    level_set((Hex){ 1, 1 }, 2);
    CHECK(levels_revision() != r);
    r = levels_revision();
    level_set((Hex){ 1, 1 }, 2); /* the same level again */
    level_set((Hex){ 5, 5 }, 0); /* nothing there */
    CHECK(level_at((Hex){ 1, 1 }) == 2 && levels_revision() == r);
    level_set((Hex){ 1, 1 }, 3);
    CHECK(levels_revision() != r);
    r = levels_revision();
    level_set((Hex){ 1, 1 }, 0);
    CHECK(levels_revision() != r);
    r = levels_revision();
    levels_clear();
    CHECK(levels_revision() != r);
}

static void test_level_neighbor(void) {
    reset_table();
    Hex tiles[] = { { 0, 0 }, { 3, 4 }, { 3, 5 }, { -2, -3 }, { -1, 6 } };
    for (int flat = 0; flat <= 1; flat++) {
        app.isFlat = flat;
        for (int t = 0; t < 5; t++)
            for (int e = 0; e < 6; e++) {
                Hex n = level_neighbor(tiles[t], e);
                Vec2 k[6], c0 = hex_center(tiles[t]), c1 = hex_center(n);
                hex_corners(tiles[t], k);
                Vec2 em = { (k[e].x + k[(e + 1) % 6].x) / 2, (k[e].y + k[(e + 1) % 6].y) / 2 };
                CHECK(vec_dist(em, (Vec2){ (c0.x + c1.x) / 2, (c0.y + c1.y) / 2 }) < 0.01); /* across exactly edge e */
                /* a neighbour: the middles are sqrt(3) hex sizes apart */
                CHECK(fabs(vec_dist(hex_center(tiles[t]), hex_center(n)) - SQRT3 * app.hexSize) < 0.01);
                CHECK(hex_eq(level_neighbor(n, (e + 3) % 6), tiles[t])); /* the opposite edge leads back */
                for (int f = 0; f < e; f++) CHECK(!hex_eq(level_neighbor(tiles[t], f), n)); /* six different ones */
            }
    }
    app.isFlat = true;
}

static void test_level_lines(void) {
    reset_table();
    Hex low = { 4, 4 }, up = level_neighbor(low, 1);
    LevelLine out[6 * LEVEL_LINES_MAX];
    CHECK(level_lines(low, level_at, out, 6 * LEVEL_LINES_MAX) == 0); /* flat ground: none */
    level_set(up, 3);
    int n = level_lines(low, level_at, out, 6 * LEVEL_LINES_MAX);
    CHECK(n == 3); /* one line per level */
    Vec2 c = hex_center(low), u = hex_center(up);
    double prev = vec_dist(c, u);
    for (int i = 0; i < n; i++) { /* inside the lower tile, each one closer to its middle */
        Vec2 m = { (out[i].a.x + out[i].b.x) / 2, (out[i].a.y + out[i].b.y) / 2 };
        CHECK(vec_dist(c, m) < prev && vec_dist(c, m) < vec_dist(u, m));
        prev = vec_dist(c, m);
    }
    CHECK(level_lines(up, level_at, out, 6 * LEVEL_LINES_MAX) == 0); /* the higher tile has none */
    level_set(up, 50);
    CHECK(level_lines(low, level_at, out, 6 * LEVEL_LINES_MAX) == LEVEL_LINES_MAX); /* steep: at most this many */
    CHECK(level_lines(low, level_at, out, 2) == 2);                                 /* cap */
    level_set(level_neighbor(low, 4), 1);
    CHECK(level_lines(low, level_at, out, 6 * LEVEL_LINES_MAX) == LEVEL_LINES_MAX + 1);
    levels_clear();
}

static void test_level_tint(void) {
    CHECK(level_tint(0).a == 0);
    Color hi = level_tint(2), lo = level_tint(-1), top = level_tint(LEVEL_MAX), bottom = level_tint(LEVEL_MIN);
    CHECK(hi.r == 255 && hi.g == 255 && hi.a == 2 * LEVEL_TINT_STEP);
    CHECK(lo.r == 0 && lo.a == LEVEL_TINT_STEP);
    CHECK(top.a == LEVEL_TINT_MAX && bottom.a == LEVEL_TINT_MAX && bottom.r == 0);
}

static void test_level_regions(void) {
    reset_table();
    int w = app.winW, h = app.winH, ox = app.gridOffsetX, oy = app.gridOffsetY;
    app.winW = app.winH = 2000; /* every tile below is inside the window */
    app.gridOffsetX = app.gridOffsetY = 0;
    LevelRegionList regs = { 0 };
    levels_regions(0, 5, 0, 5, level_at, &regs);
    CHECK(regs.count == 1 && regs.items[0].level == 0); /* all ground: one area */
    Hex a = { 2, 2 }, b = level_neighbor(a, 0), far = { 5, 5 }, other = { 0, 5 };
    level_set(a, 1);
    level_set(b, 1);
    level_set(far, 2);
    level_set(other, 2); /* not touching far: a second area on level 2 */
    levels_regions(0, 5, 0, 5, level_at, &regs);
    int zeros = 0, ones = 0, twos = 0;
    for (int i = 0; i < regs.count; i++) {
        const LevelRegion *r = &regs.items[i];
        if (r->level == 0) zeros++;
        if (r->level == 1) {
            ones++;
            CHECK(hex_eq(r->at, a) || hex_eq(r->at, b)); /* labelled on one of its own tiles */
        }
        if (r->level == 2) {
            twos++;
            CHECK(hex_eq(r->at, far) || hex_eq(r->at, other));
        }
    }
    CHECK(zeros == 1 && ones == 1 && twos == 2 && regs.count == 4);
    app.winW = app.winH = 1; /* only the middle of [0|0] is inside the window */
    levels_regions(0, 5, 0, 5, level_at, &regs);
    CHECK(regs.count == 1 && hex_eq(regs.items[0].at, (Hex){ 0, 0 }) && regs.items[0].level == 0);
    da_free(&regs);
    app.winW = w;
    app.winH = h;
    app.gridOffsetX = ox;
    app.gridOffsetY = oy;
    levels_clear();
}

static void test_level_ops(void) {
    reset_table();
    OpAuthor alice = player("Alice");
    Op op = { .type = OP_SET_LEVELS };
    da_push(&op.tiles, ((Hex){ 1, 1 }));
    da_push(&op.values, 2.0);
    da_push(&op.tiles, ((Hex){ 1, 2 }));
    da_push(&op.values, -1.0);
    CHECK_R(ops_check(&op, &alice), OPR_GM_ONLY); /* only the GM sets levels */
    CHECK_R(ops_submit(&op), OPR_OK);
    CHECK(level_at((Hex){ 1, 1 }) == 2 && level_at((Hex){ 1, 2 }) == -1 && levels_count() == 2);
    op.values.items[0] = 0; /* back to the ground */
    CHECK_R(ops_submit(&op), OPR_OK);
    CHECK(level_at((Hex){ 1, 1 }) == 0 && levels_count() == 1);
    /* refused: a fraction, out of range, not a number, a tile out of range, counts that don't match, no tiles */
    op.values.items[0] = 2.5;
    CHECK_R(ops_check(&op, &GM), OPR_INVALID);
    op.values.items[0] = LEVEL_MAX + 1;
    CHECK_R(ops_check(&op, &GM), OPR_INVALID);
    op.values.items[0] = LEVEL_MIN - 1;
    CHECK_R(ops_check(&op, &GM), OPR_INVALID);
    op.values.items[0] = NAN;
    CHECK_R(ops_check(&op, &GM), OPR_INVALID);
    op.values.items[0] = 1;
    op.tiles.items[0].row = SAVEFMT_MAX_COORD + 1;
    CHECK_R(ops_check(&op, &GM), OPR_INVALID);
    op.tiles.items[0].row = 1;
    da_push(&op.values, 3.0);
    CHECK_R(ops_check(&op, &GM), OPR_INVALID);
    op_free(&op);
    Op empty = { .type = OP_SET_LEVELS };
    CHECK_R(ops_check(&empty, &GM), OPR_INVALID);
    levels_clear();
}

static void test_level_tool(void) {
    reset_table();
    stub_client = false;
    level_tool_set_mode(LEVEL_TOOL_SET);
    CHECK(level_tool_brush() == 1); /* the start */
    level_tool_set_brush(LEVEL_MAX + 5);
    CHECK(level_tool_brush() == LEVEL_MAX);
    level_tool_set_brush(2);
    /* Set: the stroke's tiles get the brush level; the preview shows it before the op */
    level_tool_begin(false);
    CHECK(level_tool_active());
    level_tool_add((Hex){ 0, 0 });
    level_tool_add((Hex){ 0, 1 });
    level_tool_add((Hex){ 0, 0 });
    CHECK(level_tool_stroke()->count == 2 && level_shown((Hex){ 0, 0 }) == 2 && level_at((Hex){ 0, 0 }) == 0);
    level_tool_end();
    CHECK(!level_tool_active() && level_at((Hex){ 0, 0 }) == 2 && level_at((Hex){ 0, 1 }) == 2);
    CHECK(level_shown((Hex){ 0, 0 }) == 2);
    /* tiles out of order: the stroke stays sorted (row, then column) and the preview finds each one */
    level_tool_begin(false);
    level_tool_add((Hex){ 2, 5 });
    level_tool_add((Hex){ 0, 1 });
    level_tool_add((Hex){ 2, -3 });
    level_tool_add((Hex){ 0, 1 });
    const HexList *st = level_tool_stroke();
    CHECK(st->count == 3 && level_shown((Hex){ 2, 5 }) == 2 && level_shown((Hex){ 0, 1 }) == 2 &&
          level_shown((Hex){ 2, -3 }) == 2 && level_shown((Hex){ 1, 1 }) == 0);
    CHECK(hex_eq(st->items[0], (Hex){ 0, 1 }) && hex_eq(st->items[1], (Hex){ 2, -3 }) &&
          hex_eq(st->items[2], (Hex){ 2, 5 }));
    level_tool_cancel();
    /* Shift: back to 0 */
    level_tool_begin(true);
    level_tool_add((Hex){ 0, 1 });
    level_tool_end();
    CHECK(level_at((Hex){ 0, 1 }) == 0 && level_at((Hex){ 0, 0 }) == 2);
    /* Raise / lower: each tile once, 1 up (Shift: 1 down) */
    level_tool_set_mode(LEVEL_TOOL_RAISE);
    level_tool_begin(false);
    level_tool_add((Hex){ 0, 0 });
    level_tool_add((Hex){ 0, 0 });
    level_tool_add((Hex){ 0, 2 });
    level_tool_end();
    CHECK(level_at((Hex){ 0, 0 }) == 3 && level_at((Hex){ 0, 2 }) == 1);
    level_tool_begin(true);
    level_tool_add((Hex){ 0, 2 });
    level_tool_add((Hex){ 0, 3 });
    level_tool_end();
    CHECK(level_at((Hex){ 0, 2 }) == 0 && level_at((Hex){ 0, 3 }) == -1);
    /* cancel: nothing changes */
    level_tool_begin(false);
    level_tool_add((Hex){ 5, 5 });
    level_tool_cancel();
    CHECK(!level_tool_active() && level_at((Hex){ 5, 5 }) == 0 && level_shown((Hex){ 5, 5 }) == 0);
    /* pick: the brush takes the tile's level, the mode becomes Set */
    level_tool_pick((Hex){ 0, 0 });
    CHECK(level_tool_brush() == 3 && level_tool_mode() == LEVEL_TOOL_SET && !strcmp(stub_last_log, "Level brush: 3"));
    /* a player's stroke is refused (players don't have the tool) */
    stub_client = true;
    int sent = stub_sent_ops;
    level_tool_begin(false);
    level_tool_add((Hex){ 6, 6 });
    level_tool_end();
    CHECK(level_at((Hex){ 6, 6 }) == 0 && stub_sent_ops == sent && !strcmp(stub_last_log, "Only the GM can do that"));
    stub_client = false;
    level_tool_set_brush(1);
    levels_clear();
}

static void test_level_strip(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    level_ui_update(true, 36, 222);
    panel_update(false);
    CHECK(panel_find(LEVEL_STRIP_PANEL) && !panel_any_modal());
    HudRect r;
    CHECK(panel_part_rect(LEVEL_STRIP_PANEL, "panel", &r) && r.x >= 36 && r.x < 60);
    CHECK(panel_part_rect(LEVEL_STRIP_PANEL, "lt.level", &r) && panel_part_rect(LEVEL_STRIP_PANEL, "lt.mode", &r));
    /* the mode and the brush */
    level_tool_set_mode(LEVEL_TOOL_SET);
    level_tool_set_brush(1);
    HudEvent ev = { .type = HUD_EV_CHOICE, .key = "lt.mode", .value = 1 };
    level_ui_event(&ev);
    CHECK(level_tool_mode() == LEVEL_TOOL_RAISE);
    ev = (HudEvent){ .type = HUD_EV_CHOICE, .key = "lt.mode", .value = 0 };
    level_ui_event(&ev);
    CHECK(level_tool_mode() == LEVEL_TOOL_SET);
    ev = (HudEvent){ .type = HUD_EV_STEP, .key = "lt.level", .value = 1 };
    level_ui_event(&ev);
    level_ui_event(&ev);
    CHECK(level_tool_brush() == 3);
    ev.value = -1;
    level_ui_event(&ev);
    CHECK(level_tool_brush() == 2);
    level_ui_update(true, 36, 222); /* stays open, not opened twice */
    panel_flush();
    CHECK(panel_find(LEVEL_STRIP_PANEL));
    /* Esc: a stroke is cancelled first, then the tool goes back to Drag */
    level_tool_begin(false);
    stub_tool_mode = -1;
    CHECK(level_tool_active() && panel_key(PANEL_KEY_ESCAPE));
    panel_flush();
    CHECK(!level_tool_active() && stub_tool_mode == -1); /* the stroke only, not the tool */
    CHECK(panel_key(PANEL_KEY_ESCAPE));
    panel_flush();
    CHECK(stub_tool_mode == DRAG_MODE);
    level_ui_update(false, 0, 0);
    panel_flush();
    CHECK(!panel_find(LEVEL_STRIP_PANEL));
    level_tool_set_brush(1);
}

static void test_level_commands(void) {
    reset_table();
    stub_client = false;
    da_clear(&app.selectedTiles);
    CHECK(!cmd_level_set(2) && !strcmp(stub_last_log, "Select tiles first"));
    cmd_level_report();
    CHECK(!strcmp(stub_last_log, "Select tiles first"));
    da_push(&app.selectedTiles, ((Hex){ 1, 1 }));
    da_push(&app.selectedTiles, ((Hex){ 1, 2 }));
    CHECK(cmd_level_set(2) && level_at((Hex){ 1, 1 }) == 2 && level_at((Hex){ 1, 2 }) == 2);
    CHECK(!strcmp(stub_last_log, "2 tiles are now on level 2"));
    CHECK(!cmd_level_set(LEVEL_MAX + 1) && !strcmp(stub_last_log, "Levels go from -99 to 99"));
    cmd_level_report();
    CHECK(!strcmp(stub_last_log, "The 2 selected tiles are on level 2"));
    level_set((Hex){ 1, 2 }, -1);
    cmd_level_report();
    CHECK(!strcmp(stub_last_log, "The 2 selected tiles are on levels -1 to 2"));
    da_clear(&app.selectedTiles);
    da_push(&app.selectedTiles, ((Hex){ 1, 2 }));
    cmd_level_report();
    CHECK(!strcmp(stub_last_log, "Level of [1|2]: -1"));
    CHECK(cmd_level_set(0) && !strcmp(stub_last_log, "1 tile is now on level 0") && levels_count() == 1);
    /* players see levels but can't set them */
    stub_client = true;
    CHECK(!cmd_level_set(3) && !strcmp(stub_last_log, "Only the GM can do that") && level_at((Hex){ 1, 2 }) == 0);
    cmd_level_report();
    CHECK(!strcmp(stub_last_log, "Level of [1|2]: 0"));
    stub_client = false;
    /* the view and the tint: switch, on, off */
    cmd_level_view(-1);
    CHECK(app.levelView);
    cmd_level_view(-1);
    CHECK(!app.levelView);
    cmd_level_view(1);
    CHECK(app.levelView);
    cmd_level_view(0);
    CHECK(!app.levelView);
    cmd_level_tint(-1);
    CHECK(app.levelTint);
    cmd_level_tint(0);
    CHECK(!app.levelTint);
    da_clear(&app.selectedTiles);
    levels_clear();
}

static void test_level_menu(void) {
    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    app.levelView = app.levelTint = false;
    open_group("menu.view");
    CHECK(t_click(MENU_SUB_PANEL, "menu.view.levels") && app.levelView);
    open_group("menu.view");
    CHECK(t_click(MENU_SUB_PANEL, "menu.view.tint") && app.levelTint);
    open_group("menu.view");
    CHECK(t_click(MENU_SUB_PANEL, "menu.view.levels") && !app.levelView);
    app.levelTint = false;
}

/* ---- conditions: a test table with the rulebook's examples (the game's table is empty) ---- */

enum { TC_STABLE, TC_OFF_BALANCE, TC_PRONE, TC_CONFUSED, TC_FOCUSED, TC_FRIGHTENED, TC_MAD, TC_HUNGRY, TC_FED, TC_N };
static const ConditionDef TEST_CONDS[TC_N] = {
    [TC_STABLE] = { "t.stable", "stable", "Stable Footed", COND_VALUE, false, COND_BENEFICIAL, { "t.off_balance" } },
    [TC_OFF_BALANCE] = { "t.off_balance", "off-balance", "Off Balance", COND_VALUE, false, COND_HARMFUL,
                         { "t.stable" } },
    [TC_PRONE] = { "t.prone", "prone", "Prone", COND_BOOLEAN, false, COND_NEUTRAL, { "t.stable" } },
    [TC_CONFUSED] = { "t.confused", "confused", "Confused", COND_VALUE, false, COND_HARMFUL, { "t.focused" } },
    [TC_FOCUSED] = { "t.focused", "focused", "Focused", COND_VALUE, false, COND_BENEFICIAL,
                     { "t.confused", "t.frightened" } },
    [TC_FRIGHTENED] = { "t.frightened", "frightened", "Frightened", COND_VALUE, true, COND_HARMFUL, { "t.mad" } },
    [TC_MAD] = { "t.mad", "mad", "Mad", COND_BOOLEAN, true, COND_HARMFUL, { "t.frightened" } },
    [TC_HUNGRY] = { "t.hungry", "hungry", "Hungry", COND_VALUE, false, COND_HARMFUL, { "t.fed" } },
    [TC_FED] = { "t.fed", "fed", "Fed", COND_BOOLEAN, false, COND_BENEFICIAL, { "t.hungry" } },
};

/* the condition (def, target) in l, or def -1 */
static Condition cond_of(const ConditionList *l, int def, uint32_t target) {
    int i = cond_index(l, def, target);
    return i >= 0 ? l->items[i] : (Condition){ -1, 0, 0 };
}

static void test_condition_defs(void) {
    char err[128];
    cond_use_defs(NULL, 0); /* the game's table: the rulebook's 27 conditions that aren't WIP */
    CHECK(cond_def_count() == 27 && cond_check_defs(err, sizeof(err)));
    int fed = cond_find_key("fed"), mad = cond_find_key("mad"), drunk = cond_find_key("drunk");
    CHECK(fed >= 0 && cond_def(fed)->kind == COND_BOOLEAN && cond_def(fed)->effect == COND_BENEFICIAL);
    CHECK(mad >= 0 && cond_def(mad)->pointed && cond_def(mad)->kind == COND_BOOLEAN);
    CHECK(drunk >= 0 && cond_def(drunk)->kind == COND_VALUE && !strcmp(cond_def(drunk)->name, "Drunk"));
    CHECK(cond_find_key("spi-decreased") < 0); /* WIP */
    CHECK(cond_opposes(fed, cond_find_key("emaciated")) && cond_opposes(cond_find_key("hungry"), fed));
    CHECK(cond_opposes(cond_find_key("prone"), cond_find_key("stable-footed")));
    CHECK(cond_opposes(cond_find_key("weakened"), cond_find_key("fortified")));
    CHECK(cond_opposes(cond_find_key("focused"), cond_find_key("frightened")) && !cond_opposes(fed, mad));
    CHECK(cond_find_id("cond.stable_footed") == cond_find_key("stable-footed"));
    cond_use_defs(TEST_CONDS, TC_N);
    CHECK(cond_def_count() == TC_N && cond_check_defs(err, sizeof(err)));
    CHECK(cond_find_id("t.mad") == TC_MAD && cond_find_key("MAD") == TC_MAD && cond_find_key("nope") == -1);
    CHECK(cond_def(TC_N) == NULL && cond_def(-1) == NULL);
    CHECK(cond_opposes(TC_PRONE, TC_STABLE) && cond_opposes(TC_STABLE, TC_PRONE)); /* listed on one side is enough */
    CHECK(!cond_opposes(TC_PRONE, TC_HUNGRY) && !cond_opposes(TC_MAD, TC_MAD));
    ConditionDef bad[2] = { { "t.a", "a", "A", COND_VALUE, false, COND_NEUTRAL, { NULL } },
                            { "t.a", "a", "A", COND_VALUE, false, COND_NEUTRAL, { NULL } } };
    cond_use_defs(bad, 2);
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "id twice"));
    bad[1].id = "t.b";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "key twice"));
    bad[1].key = "B b";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "key must"));
    bad[1].key = "b";
    bad[1].opposes[0] = "t.zzz";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "unknown"));
    bad[1].opposes[0] = "t.b";
    CHECK(!cond_check_defs(err, sizeof(err)) && strstr(err, "itself"));
    bad[1].opposes[0] = "t.a";
    CHECK(cond_check_defs(err, sizeof(err)));
    cond_use_defs(NULL, 0);
}

static void test_condition_rules(void) {
    cond_use_defs(TEST_CONDS, TC_N);
    ConditionList l = { 0 };
    /* Stable Footed 2 + Off Balance 1 -> Stable Footed 1 */
    CHECK(cond_gain(&l, TC_STABLE, 2, 0, NULL, 0) && cond_gain(&l, TC_OFF_BALANCE, 1, 0, NULL, 0));
    CHECK(l.count == 1 && l.items[0].def == TC_STABLE && l.items[0].value == 1);
    /* Confused 1 + Focused 3 -> Focused 2; equal values both go */
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_CONFUSED, 1, 0, NULL, 0);
    cond_gain(&l, TC_FOCUSED, 3, 0, NULL, 0);
    CHECK(l.count == 1 && l.items[0].def == TC_FOCUSED && l.items[0].value == 2);
    cond_gain(&l, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(l.count == 0);
    /* Hungry 2 + Fed -> nothing: the gained boolean is spent */
    cond_gain(&l, TC_HUNGRY, 2, 0, NULL, 0);
    cond_gain(&l, TC_FED, 1, 0, NULL, 0);
    CHECK(l.count == 0);
    /* Prone + Stable Footed 2 -> Prone: the boolean stays, the gained one is spent */
    cond_gain(&l, TC_PRONE, 1, 0, NULL, 0);
    cond_gain(&l, TC_STABLE, 2, 0, NULL, 0);
    CHECK(l.count == 1 && l.items[0].def == TC_PRONE);
    /* a boolean stays once; values stack up to COND_VALUE_MAX */
    cond_gain(&l, TC_PRONE, 1, 0, NULL, 0);
    CHECK(l.count == 1);
    cond_gain(&l, TC_HUNGRY, 2, 0, NULL, 0);
    cond_gain(&l, TC_HUNGRY, 3, 0, NULL, 0);
    CHECK(l.count == 2 && cond_of(&l, TC_HUNGRY, 0).value == 5 && l.items[1].def == TC_HUNGRY);
    cond_gain(&l, TC_HUNGRY, COND_VALUE_MAX, 0, NULL, 0);
    CHECK(cond_of(&l, TC_HUNGRY, 0).value == COND_VALUE_MAX);
    /* Frightened 1 -> 7 and Confused 2, gain Focused 1: oldest first, or in the given order */
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_FRIGHTENED, 1, 7, NULL, 0);
    cond_gain(&l, TC_CONFUSED, 2, 0, NULL, 0);
    ConditionList l2 = l;
    cond_gain(&l, TC_FOCUSED, 1, 0, NULL, 0);
    CHECK(l.count == 1 && l.items[0].def == TC_CONFUSED && l.items[0].value == 2);
    ConditionKey confused_first = { TC_CONFUSED, 0 };
    cond_gain(&l2, TC_FOCUSED, 1, 0, &confused_first, 1);
    CHECK(l2.count == 2 && cond_of(&l2, TC_FRIGHTENED, 7).value == 1 && cond_of(&l2, TC_CONFUSED, 0).value == 1);
    /* only_order: just the named ones; what is left comes back */
    l2 = l;
    cond_gain(&l2, TC_FRIGHTENED, 1, 7, NULL, 0);
    CHECK(cond_cancel(&l2, TC_FOCUSED, 5, 0, &confused_first, 1, true) == 3 && l2.count == 1);
    /* the candidates: the opposing ones, oldest first */
    ConditionKey cand[CONDITIONS_MAX];
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_FRIGHTENED, 1, 7, NULL, 0);
    cond_gain(&l, TC_HUNGRY, 1, 0, NULL, 0);
    cond_gain(&l, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_candidates(&l, TC_FOCUSED, 0, cand) == 2 && cand[0].def == TC_FRIGHTENED && cand[0].target == 7 &&
          cand[1].def == TC_CONFUSED);
    /* pointed at different characters: no cancelling (Mad -> 7, Frightened -> 8) */
    l = (ConditionList){ 0 };
    cond_gain(&l, TC_MAD, 1, 7, NULL, 0);
    cond_gain(&l, TC_FRIGHTENED, 2, 8, NULL, 0);
    CHECK(l.count == 2);
    /* at the same character: the gained one meets the boolean and is spent */
    cond_gain(&l, TC_FRIGHTENED, 1, 7, NULL, 0);
    CHECK(l.count == 2 && cond_index(&l, TC_MAD, 7) >= 0 && cond_index(&l, TC_FRIGHTENED, 7) < 0);
    /* the same condition at two characters is two conditions */
    cond_gain(&l, TC_FRIGHTENED, 1, 9, NULL, 0);
    CHECK(l.count == 3 && cond_of(&l, TC_FRIGHTENED, 8).value == 2 && cond_of(&l, TC_FRIGHTENED, 9).value == 1);
    /* set: no cancelling; 0 removes; a boolean is 1 */
    CHECK(cond_set(&l, TC_MAD, 0, 7) && l.count == 2);
    CHECK(cond_set(&l, TC_FRIGHTENED, 5, 8) && cond_of(&l, TC_FRIGHTENED, 8).value == 5);
    CHECK(cond_set(&l, TC_FED, 4, 0) && cond_of(&l, TC_FED, 0).value == 1);
    /* full: CONDITIONS_MAX different ones */
    l = (ConditionList){ 0 };
    for (int i = 0; i < CONDITIONS_MAX; i++) CHECK(cond_set(&l, TC_FRIGHTENED, 1, 100 + (uint32_t)i));
    CHECK(!cond_set(&l, TC_HUNGRY, 1, 0) && !cond_gain(&l, TC_HUNGRY, 1, 0, NULL, 0) && l.count == CONDITIONS_MAX);
    CHECK(cond_set(&l, TC_FRIGHTENED, 3, 100) && cond_gain(&l, TC_FRIGHTENED, 1, 101, NULL, 0)); /* ones it has */
    /* loading: by id; unknown ids are refused; a boolean gets 1; values are capped */
    l = (ConditionList){ 0 };
    CHECK(cond_add_loaded(&l, "t.fed", 7, 0) && cond_of(&l, TC_FED, 0).value == 1);
    CHECK(cond_add_loaded(&l, "t.hungry", 500, 0) && cond_of(&l, TC_HUNGRY, 0).value == COND_VALUE_MAX);
    CHECK(!cond_add_loaded(&l, "t.unknown", 1, 0) && l.count == 2);
    cond_use_defs(NULL, 0);
}

static void test_condition_text(void) {
    reset_table();
    cond_use_defs(TEST_CONDS, TC_N);
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    char t[256];
    cond_list_text(mao, t, sizeof(t));
    CHECK(!strcmp(t, "Mao: no conditions"));
    cond_gain(&mao->conds, TC_STABLE, 2, 0, NULL, 0);
    cond_gain(&mao->conds, TC_MAD, 1, bob->id, NULL, 0);
    cond_list_text(mao, t, sizeof(t));
    CHECK(!strcmp(t, "Mao: Stable Footed 2, Mad → Bob"));
    cond_short_text(&mao->conds.items[0], t, sizeof(t));
    CHECK(!strcmp(t, "Stable Foote… 2"));
    cond_short_text(&mao->conds.items[1], t, sizeof(t));
    CHECK(!strcmp(t, "Mad →"));
    /* a character that is gone: the conditions pointing at it go too */
    cond_gain(&bob->conds, TC_HUNGRY, 1, 0, NULL, 0);
    conditions_clear_of(bob->id);
    CHECK(mao->conds.count == 1 && mao->conds.items[0].def == TC_STABLE && bob->conds.count == 1);
    /* new ids: the targets follow */
    cond_gain(&mao->conds, TC_MAD, 1, bob->id, NULL, 0);
    uint32_t old[2] = { mao->id, bob->id }, now[2] = { 70, 80 };
    cond_remap_targets(old, now, 2);
    CHECK(mao->conds.items[1].target == 80);
    cond_use_defs(NULL, 0);
    reset_table();
}


static void test_condition_ops(void) {
    reset_table();
    stub_client = false;
    cond_use_defs(TEST_CONDS, TC_N);
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "Alice");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    OpAuthor alice = player("Alice"), carl = player("Carl");
    Op op = { .type = OP_CONDITION, .id = mao->id, .action = TC_HUNGRY, .value = 2, .healthMode = COND_GAIN };
    CHECK_R(ops_check(&op, &alice), OPR_OK); /* the owner */
    CHECK_R(ops_check(&op, &carl), OPR_NOT_YOURS);
    CHECK_R(ops_submit(&op), OPR_OK);
    CHECK(cond_of(&mao->conds, TC_HUNGRY, 0).value == 2);
    /* refused: unknown condition or mode, values out of range, a boolean with a value, wrong targets */
    Op bad = op;
    bad.action = TC_N;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.healthMode = 2;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.value = 0; /* gaining needs 1 or more */
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad.value = COND_VALUE_MAX + 1;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.action = TC_FED;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* value 2 */
    bad = op;
    bad.target = bob->id; /* Hungry points at nobody */
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad = op;
    bad.action = TC_MAD;
    bad.value = 1;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* no target */
    bad.target = mao->id;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* itself */
    bad.target = 9999;
    CHECK_R(ops_check(&bad, &GM), OPR_NO_ENTITY);
    bad = op;
    bad.id = 9999;
    CHECK_R(ops_check(&bad, &GM), OPR_NO_ENTITY);
    /* the cancel order: (condition, character) pairs, only when gaining */
    bad = op;
    da_push(&bad.values, (double)TC_FED);
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID); /* half a pair */
    da_push(&bad.values, 0.0);
    CHECK_R(ops_check(&bad, &GM), OPR_OK);
    bad.values.items[0] = TC_N;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    bad.values.items[0] = TC_FED;
    bad.healthMode = COND_SET;
    CHECK_R(ops_check(&bad, &GM), OPR_INVALID);
    op_free(&bad);
    /* set: 0 removes, no cancelling */
    Op set = { .type = OP_CONDITION, .id = mao->id, .action = TC_HUNGRY, .value = 0, .healthMode = COND_SET };
    CHECK_R(ops_submit(&set), OPR_OK);
    CHECK(mao->conds.count == 0);
    /* full */
    for (int i = 0; i < CONDITIONS_MAX; i++) cond_set(&mao->conds, TC_FRIGHTENED, 1, 1000 + (uint32_t)i);
    CHECK_R(ops_check(&op, &GM), OPR_TOO_MANY_CONDITIONS);
    CHECK(strstr(ops_result_text(OPR_TOO_MANY_CONDITIONS), "at most 10"));
    mao->conds.count = 0;
    /* the host's ids replace the client's: targets follow; deleting the target removes the condition */
    Op mad = { .type = OP_CONDITION, .id = mao->id, .action = TC_MAD, .value = 1, .target = bob->id,
               .healthMode = COND_GAIN };
    CHECK_R(ops_submit(&mad), OPR_OK);
    uint32_t ids[2] = { 50, 60 };
    CHECK(entities_set_ids(ids, 2) && mao->conds.items[0].target == 60);
    entity_delete(bob);
    CHECK(mao->conds.count == 0);
    cond_use_defs(NULL, 0);
    reset_table();
}


static void test_condition_questions(void) {
    reset_table();
    stub_client = false;
    cond_use_defs(TEST_CONDS, TC_N);
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    Entity *cid = add_character((Hex){ 0, 4 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    snprintf(cid->name, sizeof(cid->name), "Cid");
    /* Focused 1 opposes Frightened 1 -> Bob and Confused 2: it asks about the oldest */
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0));
    CHECK(stub_confirm_fn && !strcmp(stub_confirm_q, "Mao gains Focused 1: cancel Frightened 1 → Bob first? (y/n)"));
    CHECK(mao->conds.count == 2); /* nothing sent yet */
    stub_confirm_reply(false);    /* no: the other one, without asking */
    CHECK(!stub_confirm_fn && cond_of(&mao->conds, TC_CONFUSED, 0).value == 1 &&
          cond_of(&mao->conds, TC_FRIGHTENED, bob->id).value == 1);
    /* yes: Frightened goes */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0));
    stub_confirm_reply(true);
    CHECK(!stub_confirm_fn && mao->conds.count == 1 && cond_of(&mao->conds, TC_CONFUSED, 0).value == 2);
    /* Focused 4: after the first one only one is left, so one question is enough */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 4, 0));
    stub_confirm_reply(true);
    CHECK(!stub_confirm_fn && mao->conds.count == 1 && cond_of(&mao->conds, TC_FOCUSED, 0).value == 1);
    /* three: no, then yes on the second */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 1, 0, NULL, 0);
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, cid->id, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0));
    stub_confirm_reply(false);
    CHECK(stub_confirm_fn && strstr(stub_confirm_q, "cancel Confused 1 first?"));
    stub_confirm_reply(true);
    CHECK(!stub_confirm_fn && mao->conds.count == 2 && cond_index(&mao->conds, TC_CONFUSED, 0) < 0);
    /* one opposing condition, or none: no question */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0) && !stub_confirm_fn &&
          cond_of(&mao->conds, TC_CONFUSED, 0).value == 1);
    CHECK(cond_gain_request(mao->id, TC_HUNGRY, 2, 0) && !stub_confirm_fn &&
          cond_of(&mao->conds, TC_HUNGRY, 0).value == 2);
    /* a boolean the character has: nothing to ask */
    cond_gain(&mao->conds, TC_PRONE, 1, 0, NULL, 0);
    CHECK(cond_gain_request(mao->id, TC_PRONE, 1, 0) && !stub_confirm_fn);
    /* another question is open: nothing happens */
    mao->conds = (ConditionList){ 0 };
    cond_gain(&mao->conds, TC_FRIGHTENED, 1, bob->id, NULL, 0);
    cond_gain(&mao->conds, TC_CONFUSED, 2, 0, NULL, 0);
    stub_confirm_busy = true;
    CHECK(!cond_gain_request(mao->id, TC_FOCUSED, 1, 0) && !strcmp(stub_last_log, "Answer the open question first"));
    CHECK(mao->conds.count == 2);
    stub_confirm_busy = false;
    /* the character was deleted while the question was open */
    CHECK(cond_gain_request(mao->id, TC_FOCUSED, 1, 0) && stub_confirm_fn);
    entity_delete(mao);
    stub_confirm_reply(true);
    CHECK(!strcmp(stub_last_log, "That character no longer exists"));
    /* a player and someone else's character: refused before any question */
    stub_client = true;
    CHECK(!cond_gain_request(bob->id, TC_FOCUSED, 1, 0) && !strcmp(stub_last_log, "Not your character"));
    CHECK(!cond_set_request(bob->id, TC_HUNGRY, 1, 0) && !strcmp(stub_last_log, "Not your character"));
    stub_client = false;
    /* set: straight away */
    CHECK(cond_set_request(bob->id, TC_HUNGRY, 3, 0) && cond_of(&bob->conds, TC_HUNGRY, 0).value == 3);
    cond_use_defs(NULL, 0);
    reset_table();
}


static void test_condition_commands(void) {
    reset_table();
    stub_client = false;
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, mao->id);
    /* an empty table */
    cond_use_defs(TEST_CONDS, 0);
    cmd_condition_list();
    CHECK(!strcmp(stub_last_log, "There are no conditions"));
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, NULL) && !strcmp(stub_last_log, "There are no conditions"));
    cmd_condition_report();
    CHECK(!strcmp(stub_last_log, "Mao: no conditions"));
    /* the test table */
    cond_use_defs(TEST_CONDS, TC_N);
    cmd_condition_list();
    CHECK(!strcmp(stub_last_log, "fed: Fed (just there)")); /* the last line */
    CHECK(cmd_condition(COND_GAIN, "hungry", 2, NULL) && cond_of(&mao->conds, TC_HUNGRY, 0).value == 2);
    CHECK(!strcmp(stub_last_log, "Mao: Hungry 2"));
    CHECK(!cmd_condition(COND_GAIN, "nope", 1, NULL) &&
          !strcmp(stub_last_log, "No condition \"nope\" (:cd list shows them)"));
    CHECK(!cmd_condition(COND_GAIN, "mad", 1, NULL) && !strcmp(stub_last_log, "Mad points at a character: add to <character>"));
    CHECK(!cmd_condition(COND_GAIN, "mad", 1, "Nobody") && !strcmp(stub_last_log, "No character named \"Nobody\""));
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, "Bob") && !strcmp(stub_last_log, "Hungry doesn't point at a character"));
    CHECK(!cmd_condition(COND_GAIN, "fed", 2, NULL) && !strcmp(stub_last_log, "Fed has no value: leave the number out"));
    CHECK(!cmd_condition(COND_SET, "fed", 2, NULL) && !strcmp(stub_last_log, "Fed is there (1) or not (0)"));
    CHECK(!cmd_condition(COND_GAIN, "hungry", 0, NULL) &&
          !strcmp(stub_last_log, "The value is a whole number from 1 to 99"));
    CHECK(!cmd_condition(COND_SET, "hungry", 100, NULL) &&
          !strcmp(stub_last_log, "The value is a whole number from 0 to 99"));
    CHECK(cmd_condition(COND_GAIN, "mad", 1, "bob") && cond_index(&mao->conds, TC_MAD, bob->id) >= 0);
    CHECK(cmd_condition(COND_SET, "hungry", 5, NULL) && cond_of(&mao->conds, TC_HUNGRY, 0).value == 5);
    CHECK(cmd_condition(COND_SET, "mad", 0, "Bob") && cond_index(&mao->conds, TC_MAD, bob->id) < 0);
    cmd_condition_report();
    CHECK(!strcmp(stub_last_log, "Mao: Hungry 5"));
    /* two characters with that name */
    snprintf(bob->name, sizeof(bob->name), "Mao");
    Entity *cid = add_character((Hex){ 0, 4 }, 3, "");
    snprintf(cid->name, sizeof(cid->name), "Cid");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, cid->id);
    CHECK(!cmd_condition(COND_GAIN, "mad", 1, "Mao") && !strcmp(stub_last_log, "More than one character is named \"Mao\""));
    /* one character only */
    da_push(&app.selectedEntities, bob->id);
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, NULL) && !strcmp(stub_last_log, "Select only one character"));
    da_clear(&app.selectedEntities);
    CHECK(!cmd_condition(COND_GAIN, "hungry", 1, NULL) && !strcmp(stub_last_log, "Select one character first"));
    cond_use_defs(NULL, 0);
    reset_table();
}


static void test_condition_ui(void) {
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    reset_table();
    stub_client = false;
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "alice");
    Entity *bob = add_character((Hex){ 0, 2 }, 3, "");
    snprintf(mao->name, sizeof(mao->name), "Mao");
    snprintf(bob->name, sizeof(bob->name), "Bob");
    /* an empty table: Add is greyed out */
    cond_use_defs(TEST_CONDS, 0);
    cond_ui_open(mao->id, 100, 100);
    panel_update(false);
    CHECK(panel_find(COND_PANEL));
    CHECK(t_click(COND_PANEL, "cd.add") && !panel_find(COND_ADD_PANEL));
    panel_close_all();
    panel_flush();
    /* Hungry 2: Add…, Hungry, + once, Add */
    cond_use_defs(TEST_CONDS, TC_N);
    cond_ui_open(mao->id, 100, 100);
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.add") && panel_find(COND_ADD_PANEL));
    panel_update(false);
    CHECK(t_click(COND_ADD_PANEL, "ca.7") && !panel_find(COND_ADD_PANEL) && panel_find(COND_GAIN_PANEL));
    panel_update(false);
    CHECK(t_click(COND_GAIN_PANEL, "cg.n.plus"));
    panel_update(false);
    CHECK(t_click(COND_GAIN_PANEL, "cg.ok") && !panel_find(COND_GAIN_PANEL));
    CHECK(mao->conds.count == 1 && mao->conds.items[0].def == TC_HUNGRY && mao->conds.items[0].value == 2);
    /* a pointed one: Mad, then Bob (the only other character) */
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.add"));
    panel_update(false);
    CHECK(t_click(COND_ADD_PANEL, "ca.6"));
    panel_update(false);
    HudRect r;
    CHECK(!panel_part_rect(COND_GAIN_PANEL, "cg.n", &r) && !panel_part_rect(COND_GAIN_PANEL, "cg.ok", &r));
    CHECK(t_click(COND_GAIN_PANEL, "cg.t.0") && !panel_find(COND_GAIN_PANEL));
    CHECK(mao->conds.count == 2 && mao->conds.items[1].def == TC_MAD && mao->conds.items[1].target == bob->id);
    /* the rows follow: + on Hungry, then Remove Mad */
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.s.0.plus") && mao->conds.items[0].value == 3);
    panel_update(false);
    CHECK(!panel_part_rect(COND_PANEL, "cd.s.1", &r)); /* Mad has no value */
    CHECK(t_click(COND_PANEL, "cd.x.1") && mao->conds.count == 1);
    panel_update(false);
    CHECK(t_click(COND_PANEL, "cd.close") && !panel_find(COND_PANEL));
    panel_flush();
    /* a player and someone else's character: the list only */
    stub_client = true;
    cond_ui_open(bob->id, 100, 100);
    panel_update(false);
    CHECK(panel_find(COND_PANEL) && !panel_part_rect(COND_PANEL, "cd.add", &r));
    panel_close_all();
    panel_flush();
    /* their own: Remove works (sent to the host: the stub doesn't apply it) */
    cond_ui_open(mao->id, 100, 100);
    panel_update(false);
    CHECK(panel_part_rect(COND_PANEL, "cd.x.0", &r) && panel_part_rect(COND_PANEL, "cd.add", &r));
    panel_close_all();
    panel_flush();
    stub_client = false;
    /* the sheet's button opens it */
    sheet_ui_open(mao->id);
    panel_update(false);
    CHECK(t_click(SHEET_PANEL, "sh.conds") && panel_find(COND_PANEL));
    panel_close_all();
    panel_flush();
    cond_use_defs(NULL, 0);
    reset_table();
}


static void test_condition_chips(void) {
    reset_table();
    app.winW = 1000;
    app.winH = 700;
    app.console.fontSize = 16;
    app.console.active = false;
    app.toolbox.size = 32;
    stub_client = false;
    hud_use_config(NULL, 0);
    hud_set_visible(true);
    hud_game_init("resources");
    HudScreen scr = { 1000, 700, 700, 32, 1 };
    panel_set_screen(&scr);
    cond_use_defs(TEST_CONDS, TC_N);
    char err[128];
    for (int n = 0; n <= CONDITIONS_MAX; n++) { /* every variant is a valid config */
        const HudRow *rows;
        int count;
        hud_config_conditions(n, &rows, &count);
        CHECK(hud_config_check(rows, count, err, sizeof(err)) == 0);
        CHECK(n > 0 || rows == HUD_ROWS);
    }
    Entity *mao = add_character((Hex){ 0, 0 }, 3, "");
    da_clear(&app.selectedEntities);
    da_push(&app.selectedEntities, mao->id);
    hud_game_update(0);
    CHECK(hud_value("cond.0") == NULL); /* no conditions: no chips */
    cond_gain(&mao->conds, TC_HUNGRY, 2, 0, NULL, 0);
    hud_game_update(0);
    const HudValue *v = hud_value("cond.0");
    CHECK(v && !strcmp(v->button.label, "Hungry 2") && !strcmp(v->button.tip, "Hungry 2 · Click: conditions"));
    CHECK(hud_value("cond.more") == NULL);
    cond_set(&mao->conds, TC_HUNGRY, 0, 0);
    for (int i = 0; i < 5; i++) cond_set(&mao->conds, TC_FRIGHTENED, 1, 100 + (uint32_t)i);
    cond_set(&mao->conds, TC_PRONE, 1, 0);
    hud_game_update(0); /* Frightened × 5, Prone: 4 chips and +2 */
    CHECK(hud_value("cond.3") && hud_value("cond.more") && !strcmp(hud_value("cond.more")->button.label, "+2"));
    /* a click on a chip opens the conditions card */
    HudRect r;
    CHECK(hud_part_rect("cond.0", &r));
    hud_game_mouse_down((Vec2){ r.x + r.w / 2, r.y + r.h / 2 });
    hud_game_mouse_up((Vec2){ r.x + r.w / 2, r.y + r.h / 2 });
    panel_flush();
    CHECK(panel_find(COND_PANEL));
    panel_close_all();
    panel_flush();
    da_clear(&app.selectedEntities);
    cond_use_defs(NULL, 0);
    reset_table();
}


int main(void) {
    test_split_args();
    test_entity_ids();
    test_initiative_values();
    test_player_moves();
    test_turns();
    test_gm_only();
    test_structure();
    test_apply_entities();
    test_apply_world();
    test_level_store();
    test_level_revision();
    test_level_neighbor();
    test_level_lines();
    test_level_tint();
    test_level_regions();
    test_level_ops();
    test_level_tool();
    test_level_strip();
    test_level_commands();
    test_level_menu();
    test_apply_initiative();
    test_host_ids();
    test_remote_view_state();
    test_client_submit();
    test_create_helpers();
    test_image_shrink();
    test_texture_encoding();
    test_deferred_ops();
    test_size_footprints();
    test_tile_sharing();
    test_confirm_answer();
    test_hp_rules();
    test_attr_rules();
    test_health_and_names();
    test_stamina();
    test_attribute_ops();
    test_char_create();
    test_party_ops();
    test_bar_anim();
    test_parties();
    test_party_list();
    test_text_wrap();
    test_hud_icons();
    test_hud_widgets();
    test_hud_values();
    test_hud_layout();
    test_hud_input();
    test_hud_review();
    test_hud_controls();
    test_hud_plus();
    test_hud_tab_click();
    test_bar_click();
    test_hud_game();
    test_hud_create();
    test_radial_config();
    test_radial_menu();
    test_radial_keys();
    test_create_character_menu();
    test_tile_menus();
    test_move_actions();
    test_test_mode();
    test_top_labels();
    test_recover_actions();
    test_start_action();
    test_hotbar_slots();
    test_hotbar_use();
    test_hotbar_picker();
    test_attack_directions();
    test_attack_contests();
    test_attack_actions();
    test_block_actions();
    test_dodge_actions();
    test_phases();
    test_evasion_stat();
    test_radial_toggle();
    test_action_menu();
    test_delete_entries();
    test_presence_move_action();
    test_waypoint_entry();
    test_claim_entry();
    test_settings();
    test_hud_surfaces();
    test_hud_placement();
    test_hud_focus_next();
    test_hud_nav();
    test_hud_label_lines();
    test_panels();
    test_panel_input();
    test_panel_nav();
    test_dialogs();
    test_commands();
    test_waypoint_commands();
    test_init_commands();
    test_init_view();
    test_init_strip();
    test_dice_format();
    test_cmd_roll();
    test_dice_tray();
    test_waypoints_panel();
    test_give_selected();
    test_delete_commands();
    test_toasts();
    test_toast_next_change();
    test_toast_switch();
    test_question_card();
    test_menu();
    test_menu_file();
    test_table_menu();
    test_table_background();
    test_table_toggles();
    test_host_dialog();
    test_join_dialog();
    test_session_chip();
    test_players_panel();
    test_sheet_draft();
    test_sheet_panel();
    test_sheet_owner();
    test_sheet_party();
    test_parties_panel();
    test_quick_change();
    test_start_screen();
    test_settings_dialog();
    test_help();
    test_wall_tool();
    test_wall_strip();
    test_condition_defs();
    test_condition_rules();
    test_condition_text();
    test_condition_ops();
    test_condition_questions();
    test_condition_commands();
    test_condition_ui();
    test_condition_chips();
    CHECK(stub_bad_releases == 0);
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
