/* The wall tool's state (see wall_tool.h). */
#include "wall_tool.h"

#include "ops.h"
#include "vk_renderer.h"

static Texture *brush;
static HexList stroke;
static bool active, erasing;

void wall_tool_set_brush(Texture *t) {
    if (t) vkr_texture_retain(t);
    if (brush) vkr_texture_release(brush);
    brush = t;
}

Texture *wall_tool_brush(void) { return brush; }

static bool has_wall(Hex h) {
    for (int i = 0; i < gh->entities.count; i++) {
        const Entity *e = gh->entities.items[i];
        if (e->type != ENTITY_CHARACTER && entity_occupies(e, h)) return true;
    }
    return false;
}

bool wall_tool_begin(bool erase) {
    if (!erase && !brush) return false;
    da_clear(&stroke);
    active = true;
    erasing = erase;
    return true;
}

bool wall_tool_active(void) { return active; }
bool wall_tool_erasing(void) { return active && erasing; }
const HexList *wall_tool_stroke(void) { return &stroke; }

void wall_tool_add(Hex h) {
    if (active && !hl_contains(&stroke, h)) da_push(&stroke, h);
}

bool wall_tool_paints(Hex h) { return active && !erasing && hl_contains(&stroke, h) && !has_wall(h); }

bool wall_tool_erases(const Entity *e) {
    if (!active || !erasing || !e || e->type == ENTITY_CHARACTER) return false;
    for (int i = 0; i < stroke.count; i++)
        if (entity_occupies(e, stroke.items[i])) return true;
    return false;
}

void wall_tool_end(void) {
    if (!active) return;
    active = false;
    Op op = { .type = erasing ? OP_DELETE : OP_SPAWN };
    if (erasing) {
        for (int i = 0; i < gh->entities.count; i++) {
            Entity *e = gh->entities.items[i];
            bool on = false;
            for (int k = 0; k < stroke.count && !on; k++) on = entity_occupies(e, stroke.items[k]);
            if (on && e->type != ENTITY_CHARACTER) da_push(&op.ids, e->id);
        }
    } else {
        for (int i = 0; i < stroke.count; i++)
            if (!has_wall(stroke.items[i]))
                da_push(&op.specs, ((EntitySpec){ .type = ENTITY_WALL, .image = brush, .tile = stroke.items[i] }));
    }
    if (op.ids.count > 0 || op.specs.count > 0) ops_submit(&op); /* players: refused (they don't have the tool) */
    op_free(&op);
    da_clear(&stroke);
}

void wall_tool_cancel(void) {
    active = false;
    da_clear(&stroke);
}
