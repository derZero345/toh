/* Tile levels (Tales of Honor's level indicators): storage and the geometry the drawings use. The list is
 * gh->levels; OP_SET_LEVELS (ops.h) changes it, the save format (version 12) stores it. Nothing here draws. */
#ifndef TOH_LEVELS_H
#define TOH_LEVELS_H

#include "app.h"

#define LEVELS_OP_MAX   100000 /* tiles in one OP_SET_LEVELS (= NETMSG_MAX_LEVEL_TILES) */
#define LEVEL_LINES_MAX 6      /* contour lines on one edge; steeper steps look the same */
#define LEVEL_LINE_STEP 0.1    /* line k sits (k + 1) * this of the way from the edge to the lower tile's middle */
#define LEVEL_TINT_STEP 24     /* height tint: alpha per level */
#define LEVEL_TINT_MAX  120    /* height tint: the most alpha */

int  level_at(Hex h);
void level_set(Hex h, int level); /* clamped to LEVEL_MIN..LEVEL_MAX; level 0 removes h from the list */
void levels_clear(void);
unsigned levels_revision(void);   /* changes whenever a level does: drawings made from the levels are then outdated */
int  levels_count(void);          /* tiles not on level 0 */

/* The tile across edge `edge` (0..5) of h, the edge from hex_corners' corner `edge` to corner `edge` + 1. Works in
 * both grid orientations; the tile across edge e of the result, e + 3, is h again. */
Hex  level_neighbor(Hex h, int edge);

/* The level a drawing shows for a tile: level_at, or the Level tool's preview (level_shown in level_tool.h). */
typedef int (*LevelFn)(Hex h);

typedef struct { Vec2 a, b; } LevelLine;
/* The contour lines inside tile h: for every neighbour higher than h, one line per level (at most LEVEL_LINES_MAX),
 * parallel to their shared edge, line k set (k + 1) * LEVEL_LINE_STEP of the way toward h's middle. So the lines are
 * on the lower side and bunch up at steep steps. Writes at most cap lines and returns how many. */
int  level_lines(Hex h, LevelFn level_of, LevelLine *out, int cap);

/* The height tint over a tile of this level: white over higher, black over lower tiles, LEVEL_TINT_STEP more alpha
 * per level up to LEVEL_TINT_MAX; alpha 0 on level 0. */
Color level_tint(int level);

typedef struct { Hex at; int level; } LevelRegion;
typedef DA(LevelRegion) LevelRegionList;
/* The areas of tiles sharing a level among rows r0..r1 and columns c0..c1 (connected through edges, inside that
 * range), one entry each, labelled at the area's tile nearest the average middle of its tiles inside the window
 * (0..winW, 0..winH). Areas with no tile middle inside the window are left out. Clears out first. */
void levels_regions(int r0, int r1, int c0, int c1, LevelFn level_of, LevelRegionList *out);

#endif
