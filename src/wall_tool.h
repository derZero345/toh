/* The wall tool's state (the input and drawing are in input.c / graphics.c): the brush, a hex-cut picture, and the
 * stroke, the tiles one right drag went over. A stroke ends as one op: OP_SPAWN of walls on its tiles without a
 * wall (painting), or OP_DELETE of the walls on its tiles (erasing). Local to this window: nothing is saved. */
#ifndef TOH_WALL_TOOL_H
#define TOH_WALL_TOOL_H

#include "app.h"

void wall_tool_set_brush(Texture *t); /* keeps its own reference; NULL = none */
Texture *wall_tool_brush(void);

/* Starts a stroke. Painting needs a brush: false without one (the caller asks for a picture). */
bool wall_tool_begin(bool erase);
bool wall_tool_active(void);
bool wall_tool_erasing(void);
void wall_tool_add(Hex h);              /* once per tile */
const HexList *wall_tool_stroke(void);
bool wall_tool_paints(Hex h);           /* painting, h is in the stroke and has no wall: the preview */
bool wall_tool_erases(const Entity *e); /* erasing, e is a wall on the stroke: the preview */
void wall_tool_end(void);               /* sends the stroke's op */
void wall_tool_cancel(void);

#endif
