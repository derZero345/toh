/* The Level tool's state (see level_tool.h). */
#include "level_tool.h"

#include "levels.h"
#include "ops.h"

#include <string.h>

static LevelToolMode mode = LEVEL_TOOL_SET;
static int brush = 1;
static HexList stroke; /* sorted by row, then column, so level_shown can search it */
static DA(int) target;  /* the level each stroke tile gets, in step with stroke */
static bool active, shifted;

static int clamp_level(int l) { return l < LEVEL_MIN ? LEVEL_MIN : l > LEVEL_MAX ? LEVEL_MAX : l; }

/* h's index in stroke, or -(where it would go) - 1 */
static int find(Hex h) {
    int lo = 0, hi = stroke.count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        Hex m = stroke.items[mid];
        int c = m.row != h.row ? (m.row < h.row ? -1 : 1) : m.col != h.col ? (m.col < h.col ? -1 : 1) : 0;
        if (c == 0) return mid;
        if (c < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -lo - 1;
}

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
    if (!active) return;
    int i = find(h);
    if (i >= 0) return;
    int at = -i - 1;
    int to = mode == LEVEL_TOOL_SET ? (shifted ? 0 : brush) : clamp_level(level_at(h) + (shifted ? -1 : 1));
    da_push(&stroke, h); /* makes room; then shift it into its place */
    memmove(&stroke.items[at + 1], &stroke.items[at], sizeof(Hex) * (size_t)(stroke.count - 1 - at));
    stroke.items[at] = h;
    da_push(&target, to);
    memmove(&target.items[at + 1], &target.items[at], sizeof(int) * (size_t)(target.count - 1 - at));
    target.items[at] = to;
}

int level_shown(Hex h) {
    if (active) {
        int i = find(h);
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
