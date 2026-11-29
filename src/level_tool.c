/* The Level tool's state (see level_tool.h). */
#include "level_tool.h"

#include "levels.h"
#include "ops.h"

static LevelToolMode mode = LEVEL_TOOL_SET;
static int brush = 1;
static HexList stroke;
static DA(int) target; /* the level each stroke tile gets */
static bool active, shifted;

static int clamp_level(int l) { return l < LEVEL_MIN ? LEVEL_MIN : l > LEVEL_MAX ? LEVEL_MAX : l; }

void level_tool_set_mode(LevelToolMode m) { mode = m == LEVEL_TOOL_RAISE ? LEVEL_TOOL_RAISE : LEVEL_TOOL_SET; }
LevelToolMode level_tool_mode(void) { return mode; }
void level_tool_set_brush(int level) { brush = clamp_level(level); }
int level_tool_brush(void) { return brush; }

void level_tool_pick(Hex h) {
    brush = level_at(h);
    mode = LEVEL_TOOL_SET;
    console_log("Level brush: %d", brush);
}

void level_tool_begin(bool shift) {
    da_clear(&stroke);
    da_clear(&target);
    active = true;
    shifted = shift;
}

bool level_tool_active(void) { return active; }
const HexList *level_tool_stroke(void) { return &stroke; }

void level_tool_add(Hex h) {
    if (!active || hl_contains(&stroke, h)) return;
    int to = mode == LEVEL_TOOL_SET ? (shifted ? 0 : brush) : clamp_level(level_at(h) + (shifted ? -1 : 1));
    da_push(&stroke, h);
    da_push(&target, to);
}

int level_shown(Hex h) {
    if (active) {
        int i = hl_index(&stroke, h);
        if (i >= 0) return target.items[i];
    }
    return level_at(h);
}

void level_tool_end(void) {
    if (!active) return;
    active = false;
    Op op = { .type = OP_SET_LEVELS };
    for (int i = 0; i < stroke.count && op.tiles.count < LEVELS_OP_MAX; i++)
        if (target.items[i] != level_at(stroke.items[i])) {
            da_push(&op.tiles, stroke.items[i]);
            da_push(&op.values, (double)target.items[i]);
        }
    if (op.tiles.count > 0) ops_submit(&op); /* players: refused (they don't have the tool) */
    op_free(&op);
    da_clear(&stroke);
    da_clear(&target);
}

void level_tool_cancel(void) {
    active = false;
    da_clear(&stroke);
    da_clear(&target);
}
