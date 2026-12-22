/* Tile levels (see levels.h). */
#include "levels.h"

#include <stdlib.h>
#include <string.h>

static int cmp_tile(Hex a, Hex b) {
    if (a.row != b.row) return a.row < b.row ? -1 : 1;
    if (a.col != b.col) return a.col < b.col ? -1 : 1;
    return 0;
}

/* h's index in gh->levels, or -(where it would go) - 1 */
static int find(Hex h) {
    int lo = 0, hi = gh->levels.count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2, c = cmp_tile(gh->levels.items[mid].tile, h);
        if (c == 0) return mid;
        if (c < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -lo - 1;
}

static unsigned revision;

unsigned levels_revision(void) { return revision; }

int level_at(Hex h) {
    int i = find(h);
    return i >= 0 ? gh->levels.items[i].level : 0;
}

void level_set(Hex h, int level) {
    if (level < LEVEL_MIN) level = LEVEL_MIN;
    if (level > LEVEL_MAX) level = LEVEL_MAX;
    int i = find(h);
    if (i >= 0) {
        if (gh->levels.items[i].level == level) return;
        revision++;
        if (level != 0) gh->levels.items[i].level = level;
        else da_remove_at(&gh->levels, i);
        return;
    }
    if (level == 0) return;
    revision++;
    int at = -i - 1;
    da_push(&gh->levels, ((TileLevel){ h, level })); /* makes room; then shift it into its place */
    memmove(&gh->levels.items[at + 1], &gh->levels.items[at],
            sizeof(TileLevel) * (size_t)(gh->levels.count - 1 - at));
    gh->levels.items[at] = (TileLevel){ h, level };
}

void levels_clear(void) {
    revision++;
    da_clear(&gh->levels);
}

int levels_count(void) { return gh->levels.count; }

/* The step to the tile across an edge depends only on the orientation and the tile's row and column parity, so it is
 * worked out once per case: the tile whose middle is nearest h's middle mirrored at the edge's middle. */
Hex level_neighbor(Hex h, int edge) {
    static bool known[2][2][2][6];
    static Hex step[2][2][2][6];
    edge = ((edge % 6) + 6) % 6;
    int f = gh->isFlat ? 1 : 0, rp = h.row & 1, cp = h.col & 1;
    if (!known[f][rp][cp][edge]) {
        Hex ref = { rp, cp }; /* a tile with the same parities */
        Vec2 c = hex_center(ref), k[6];
        hex_corners(ref, k);
        Vec2 a = k[edge], b = k[(edge + 1) % 6];
        Vec2 target = { a.x + b.x - c.x, a.y + b.y - c.y };
        double best = 1e300;
        Hex found = ref;
        for (int dr = -1; dr <= 1; dr++)
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;
                Hex n = { ref.row + dr, ref.col + dc };
                double d = vec_dist(hex_center(n), target);
                if (d < best) {
                    best = d;
                    found = n;
                }
            }
        step[f][rp][cp][edge] = (Hex){ found.row - ref.row, found.col - ref.col };
        known[f][rp][cp][edge] = true;
    }
    Hex s = step[f][rp][cp][edge];
    return (Hex){ h.row + s.row, h.col + s.col };
}

int level_lines(Hex h, LevelFn level_of, LevelLine *out, int cap) {
    int here = level_of(h), n = 0;
    Vec2 c = hex_center(h), k[6];
    bool have_corners = false;
    for (int e = 0; e < 6 && n < cap; e++) {
        int up = level_of(level_neighbor(h, e)) - here;
        if (up <= 0) continue;
        if (!have_corners) {
            hex_corners(h, k);
            have_corners = true;
        }
        if (up > LEVEL_LINES_MAX) up = LEVEL_LINES_MAX;
        Vec2 a = k[e], b = k[(e + 1) % 6];
        for (int i = 0; i < up && n < cap; i++) {
            double t = (i + 1) * LEVEL_LINE_STEP;
            out[n++] = (LevelLine){ { a.x + (c.x - a.x) * t, a.y + (c.y - a.y) * t },
                                    { b.x + (c.x - b.x) * t, b.y + (c.y - b.y) * t } };
        }
    }
    return n;
}

Color level_tint(int level) {
    int a = (level < 0 ? -level : level) * LEVEL_TINT_STEP;
    if (a > LEVEL_TINT_MAX) a = LEVEL_TINT_MAX;
    uint8_t v = level > 0 ? 255 : 0;
    return (Color){ v, v, v, (uint8_t)a };
}

static bool in_window(Vec2 p) { return p.x >= 0 && p.y >= 0 && p.x <= gh->winW && p.y <= gh->winH; }

void levels_regions(int r0, int r1, int c0, int c1, LevelFn level_of, LevelRegionList *out) {
    da_clear(out);
    if (r1 < r0 || c1 < c0) return;
    int cols = c1 - c0 + 1, total = (r1 - r0 + 1) * cols;
    int *lv = malloc(sizeof(int) * (size_t)total), *queue = malloc(sizeof(int) * (size_t)total);
    bool *seen = calloc((size_t)total, 1);
    if (!lv || !queue || !seen) abort();
    for (int i = 0; i < total; i++) lv[i] = level_of((Hex){ r0 + i / cols, c0 + i % cols });
    for (int start = 0; start < total; start++) {
        if (seen[start]) continue;
        int head = 0, tail = 0, on = 0; /* queue[0..tail) is this area */
        double sx = 0, sy = 0;
        queue[tail++] = start;
        seen[start] = true;
        while (head < tail) {
            int i = queue[head++];
            Hex h = { r0 + i / cols, c0 + i % cols };
            Vec2 p = hex_center(h);
            if (in_window(p)) {
                sx += p.x;
                sy += p.y;
                on++;
            }
            for (int e = 0; e < 6; e++) {
                Hex nb = level_neighbor(h, e);
                if (nb.row < r0 || nb.row > r1 || nb.col < c0 || nb.col > c1) continue;
                int j = (nb.row - r0) * cols + (nb.col - c0);
                if (seen[j] || lv[j] != lv[start]) continue;
                seen[j] = true;
                queue[tail++] = j;
            }
        }
        if (on == 0) continue;
        double mx = sx / on, my = sy / on, best = 1e300;
        Hex at = { r0 + start / cols, c0 + start % cols };
        for (int q = 0; q < tail; q++) {
            Hex h = { r0 + queue[q] / cols, c0 + queue[q] % cols };
            Vec2 p = hex_center(h);
            double d = (p.x - mx) * (p.x - mx) + (p.y - my) * (p.y - my);
            if (in_window(p) && d < best) {
                best = d;
                at = h;
            }
        }
        da_push(out, ((LevelRegion){ at, lv[start] }));
    }
    free(lv);
    free(queue);
    free(seen);
}
