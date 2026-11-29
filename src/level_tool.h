/* The GM's Level tool (the input and drawing are in input.c / graphics.c): a mode, a brush level and the stroke, the
 * tiles one right drag went over. Set: the stroke's tiles get the brush level (Shift: level 0). Raise / lower: each
 * tile once, 1 up (Shift: 1 down). A stroke ends as one OP_SET_LEVELS with the tiles whose level changes. The mode
 * and the brush belong to this window and are not saved. */
#ifndef TOH_LEVEL_TOOL_H
#define TOH_LEVEL_TOOL_H

#include "app.h"

typedef enum { LEVEL_TOOL_SET, LEVEL_TOOL_RAISE } LevelToolMode;

void level_tool_set_mode(LevelToolMode m);
LevelToolMode level_tool_mode(void);
void level_tool_set_brush(int level); /* clamped to LEVEL_MIN..LEVEL_MAX; 1 at the start */
int  level_tool_brush(void);
void level_tool_pick(Hex h); /* Ctrl + right click: the brush takes h's level and the mode becomes Set; logs it */

void level_tool_begin(bool shift); /* starts a stroke (drops an unfinished one) */
bool level_tool_active(void);
void level_tool_add(Hex h);        /* once per tile */
const HexList *level_tool_stroke(void);
/* The level h shows: during a stroke, the level a stroke tile will get; else level_at(h). A LevelFn (levels.h). */
int  level_shown(Hex h);
void level_tool_end(void);         /* sends the stroke's op */
void level_tool_cancel(void);

#endif
