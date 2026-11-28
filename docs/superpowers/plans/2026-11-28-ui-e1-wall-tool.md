# E1 Wall Tool Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A sixth tool in the toolbox, **Walls** (Alt + W, GM only):
- right click or right drag paints walls with the current wall picture;
- Shift + right click or drag erases them;
- a strip beside the toolbox shows the current picture and **Change picture…**.

`:w` keeps working, and the picture it uses becomes the tool's picture.

**Architecture:**
- A core module `src/wall_tool.c` holds the brush (a hex-cut `Texture`) and the stroke: the tiles a drag went over.
  At the end of the stroke it turns them into one `OP_SPAWN` (painting, only on tiles without a wall) or one
  `OP_DELETE` (erasing, the walls on them). So a stroke is one change on the network and in the log.
- `input.c` feeds it from the right button in `WALL_MODE`; `graphics.c` draws the stroke and gets the picture
  through a new file action, `ACTION_WALL_PICTURE`.
- The toolbox gets a GM-only flag and a layout pass that hides the tool for players.
- `src/wall_ui.c` is the strip, an A1 panel that is open while the tool is selected.

**Tech Stack:** C11, ops, images, A1 panels, B1 toolbox layout, core tests, e2e.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (E1). Needs A1 and B1 (the toolbox's top
square is ☰). Decided with the user (2026-11-28): right drag paints, Shift + right drag erases, and the wall
picture can be changed.

---

## Behaviour

- **The tool:**
  - a square in the toolbox below the five others, with a grey stone hexagon as its icon. Alt + W or a click
    selects it.
  - Players don't have it: their toolbox shows five tools, and Alt + W does nothing for them.
  - A player who had it selected when they joined a table is switched to Drag.
- **The strip:** while the tool is selected, a small card beside the toolbox, level with the tool, shows:
  - the current wall picture (or "No picture yet");
  - "Right drag: paint · Shift: erase";
  - **Change picture…**, which opens the PNG dialog. The picture is cut to a hexagon, as `:w` does.

  The strip goes away when another tool is chosen.
- **Painting:**
  - right press on a tile starts a stroke and moving with the button held adds every tile the mouse crosses.
  - While dragging, the stroke's tiles show the picture faded, outlined in green. Tiles that already have a wall
    are skipped and get no preview.
  - Release puts walls on them all at once: one change, which players see at once.
  - Without a picture, the first right press opens the PNG dialog instead; paint after choosing one.
- **Erasing:**
  - Shift + right press starts an erase stroke: the walls on its tiles get a red outline.
  - Release deletes them all at once. Tiles without walls are ignored.
- **The picture** belongs to this game window: it is not saved and not sent. `:w`'s picture becomes it too, so the
  last wall picture used is the one the tool paints with.
- A stroke never moves the view. Keyboard-only play can't paint (`:w` works).
- **Esc** during a stroke cancels it, and so does a press of another mouse button. Nothing is placed.

## File structure

| File | Change |
|---|---|
| `src/wall_tool.h`, `src/wall_tool.c` | new: the brush, the stroke, its op |
| `src/wall_ui.h`, `src/wall_ui.c` | new: the strip |
| `src/app.h` | `WALL_MODE`, `Tool.gmOnly/hidden`, `tools[6]`, `toolbox_layout`, `ACTION_WALL_PICTURE`, `gfx_request_wall_picture` |
| `src/tools.c` | the sixth tool, its drawn icon, `toolbox_layout` |
| `src/input.c` | Alt + W; the right button in `WALL_MODE`; Esc |
| `src/graphics.c` | the picture's file action; the stroke preview; icons placed by hitbox; `:w` sets the brush |
| `src/main.c` | `toolbox_layout` and `wall_ui_update` once per frame |
| `Makefile` | `src/wall_tool.c src/wall_ui.c` in `CORE_SRC`; `tests/e2e_walls.sh` in `e2e` |
| `tests/core_stubs.c` | `gfx_request_wall_picture` |
| `tests/core_test.c` | `test_wall_tool`, `test_wall_strip` |
| `tests/e2e_walls.sh` | new |
| `gmcontrols.md`, `README.md` | the tool |

`playercontrols.md` doesn't change: players don't have the tool.

### Task 1: Strokes

**Files:**
- Create: `src/wall_tool.h`, `src/wall_tool.c`
- Modify: `Makefile`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_test.c`: add `#include "wall_tool.h"` and:

```c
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
```

Call it from `main`. `cmd_count` is D5's (the roadmap builds D before E). The stub `vkr_texture_create` ignores
its pixels, so `NULL` is fine.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: wall_tool.h: No such file or directory`.

- [ ] **Step 3: Write `src/wall_tool.h`**

```c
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
```

- [ ] **Step 4: Write `src/wall_tool.c`**

```c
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
```

`OP_SPAWN` borrows the image: each new wall takes its own reference (`EntitySpec.image`'s comment). Check
`op_free` doesn't release the specs' images (it doesn't for `ACTION_WALLS` either: `gfx_handle_file_result`
releases its own reference after `op_free`).

Add `src/wall_tool.c` to `CORE_SRC`.

- [ ] **Step 5: Run the tests**

Run: `make test`
Expected: PASS.

- [ ] **Step 6: Commit**

```bash
git add src/wall_tool.h src/wall_tool.c Makefile tests/core_test.c
git commit -m "Wall tool state: a brush and strokes that paint or erase walls in one op"
```

### Task 2: The tool in the toolbox

**Files:**
- Modify: `src/app.h`, `src/tools.c`, `src/graphics.c`, `src/main.c`

- [ ] **Step 1: The data**

`src/app.h`:
- `enum { DRAG_MODE = 0, LENGTH_MODE = 1, AREA_MODE = 2, LINE_MODE = 3, CONE_MODE = 4 };` gets `WALL_MODE = 5`;
- `Tool` gets `bool gmOnly; /* the wall tool */` and `bool hidden; /* gmOnly for a player: not drawn, no hitbox */`;
- `Tool tools[5];` becomes `Tool tools[6];`;
- after `toolbox_change_size`:
  `void toolbox_layout(Toolbox *tb, bool gm); /* places the shown tools one square apart below ☰ */`.

- [ ] **Step 2: The sixth tool**

`src/tools.c`:

```c
/* The wall tool's icon: a grey stone hexagon, drawn here (no PNG). */
static Texture *wall_icon(void) {
    enum { S = 64 };
    Image img = { .w = S, .h = S, .px = malloc(S * S * 4) };
    if (!img.px) abort();
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            bool mortar = y % 16 < 2 || (x + (y / 16 % 2) * 16) % 32 < 2; /* bricks, every other row shifted */
            uint8_t v = mortar ? 70 : 150;
            uint8_t *p = img.px + (y * S + x) * 4;
            p[0] = p[1] = p[2] = v;
            p[3] = 255;
        }
    Image cut = image_cut_hex(&img, false);
    image_free(&img);
    Texture *t = vkr_texture_create(cut.w, cut.h, cut.px, false);
    image_free(&cut);
    return t;
}
```

(add `#include <stdlib.h>`; `Image` is `{ int w, h; uint8_t *px; }`). In `toolbox_init`:
- the loop over `defs` stays for the five PNG tools;
- after it:

```c
    Tool *w = &tb->tools[5];
    *w = (Tool){ .icon = wall_icon(), .mode = WALL_MODE, .sort = 5, .gmOnly = true };
    tb->ntools = 6;
    toolbox_layout(tb, true);
```

- remove the hitbox line from the loop (`toolbox_layout` sets them) and `tb->ntools = 5;`.

Then replace `toolbox_change_size`'s loop and add the layout:

```c
static bool layout_gm = true; /* the last toolbox_layout's */

void toolbox_layout(Toolbox *tb, bool gm) {
    layout_gm = gm;
    int at = 0;
    for (int i = 0; i < tb->ntools; i++) {
        Tool *t = &tb->tools[i];
        t->hidden = t->gmOnly && !gm;
        if (t->hidden) {
            t->hitbox = (Rect){ 0, 0, 0, 0 };
            continue;
        }
        t->sort = at++;
        t->hitbox = (Rect){ 1, (t->sort + 1) * tb->size - 1, tb->size - 2, tb->size - 2 }; /* below ☰ (B1) */
    }
    if (tb->selected >= 0 && tb->tools[tb->selected].hidden) tb->selected = 0; /* the Drag tool */
}

void toolbox_change_size(Toolbox *tb, int delta) {
    tb->size += delta;
    toolbox_layout(tb, layout_gm);
}
```

When `toolbox_layout` switches the selection to Drag, `gh->mode` must follow, and `select_tool` in `input.c` does
that. Add to `input.c` `void io_select_tool_mode(int mode) { select_tool_mode(mode); }`, declared in `app.h` next
to `io_toggle_game_master`. `main.c` calls it (Step 4), and so does the strip (Task 4).

- [ ] **Step 3: Drawing the toolbox by hitbox**

`src/graphics.c`, `draw_toolbox`: the icon loop becomes

```c
    for (int i = 0; i < tb->ntools; i++) {
        const Tool *tool = &tb->tools[i];
        if (tool->icon && !tool->hidden) dr_image(tool->icon, 1, tool->hitbox.y + 1, tb->size - 2, tb->size - 2);
    }
```

(B1 changed the `i * tb->size` there to one square lower; the hitbox already is). The selected outline already uses
the hitbox.

- [ ] **Step 4: Once per frame**

`src/main.c`, before `gfx_update_tools();`:

```c
        toolbox_layout(&gh->toolbox, !session_is_client());
        if (gh->mode == WALL_MODE && session_is_client()) io_select_tool_mode(DRAG_MODE);
```

- [ ] **Step 5: Build**

Run: `make && make test`
Expected: builds, PASS. `./toh` shows six tools below ☰.

### Task 3: Input, picture, preview

**Files:**
- Modify: `src/app.h`, `src/input.c`, `src/graphics.c`, `tests/core_stubs.c`

- [ ] **Step 1: The picture**

`src/app.h`: in `ActionKind`, after `ACTION_WALLS`: `ACTION_WALL_PICTURE, /* the wall tool's brush (wall_tool.h) */`.
After `gfx_summon_wall`: `void gfx_request_wall_picture(void); /* the PNG dialog for the wall tool's picture */`.

`src/graphics.c`: add `#include "wall_tool.h"` and:

```c
void gfx_request_wall_picture(void) {
    gfx_request_file(ACTION_WALL_PICTURE, NULL, 0, 0, 0, 0, 0, NULL, NULL, NULL);
}
```

In `gfx_handle_file_result`, a new case before `ACTION_CHARACTER_ICON`:

```c
    case ACTION_WALL_PICTURE: {
        Image cut = image_cut_hex(&img, gh->isFlat);
        image_free(&img);
        Texture *t = texture_from_image(&cut);
        wall_tool_set_brush(t);
        vkr_texture_release(t);
        console_log("Wall picture changed");
        break;
    }
```

and in `case ACTION_WALLS`, after `ops_submit(&op);`: `wall_tool_set_brush(t); /* the wall tool paints with it next */`.
`texture_from_image` takes over `cut`'s pixels (the texture keeps them for saving). `gfx_request_file` opens the PNG
dialog for every kind but save and load, and `--auto-file` answers it at once, so the new kind needs nothing there.

`tests/core_stubs.c`: `int stub_wall_pictures; void gfx_request_wall_picture(void) { stub_wall_pictures++; }`.

- [ ] **Step 2: The right button**

`src/input.c`: add `#include "wall_tool.h"`.

- `rmb_pressed`, a new case:

```c
    case WALL_MODE:
        if (!gh->RMBDown || session_is_client() || !gh->hasTileUnderMouse) return; /* the mouse only (not Enter) */
        if (!wall_tool_begin(gh->isShiftDown)) { /* no picture yet */
            gfx_request_wall_picture();
            return;
        }
        wall_tool_add(gh->tileUnderMouse);
        break;
```

- `mouse_dragged`, at the end: `if (gh->mode == WALL_MODE && wall_tool_active() && hex_find_closest(p, &h)) wall_tool_add(h);`
  (`h` is the local the function already declares; move the `Hex h;` above its first use if needed).
- the right button's release (`SDL_EVENT_MOUSE_BUTTON_UP`, `SDL_BUTTON_RIGHT`): after `gh->RMBDown = false;`
  add `if (gh->mode == WALL_MODE) wall_tool_end();`.
- the left button's press: at its start, `if (wall_tool_active()) { wall_tool_cancel(); break; }`. The other
  button cancels the stroke.
- Esc reaches the strip (Task 4) while the tool is selected: it cancels the stroke there.
- `select_tool`: `if (gh->mode != WALL_MODE) wall_tool_cancel();` next to the other mode clean-ups.
- Alt + W: next to `case SDLK_X: if (gh->isAltDown) select_tool_mode(DRAG_MODE); break;` add
  `case SDLK_W: if (gh->isAltDown && !session_is_client()) select_tool_mode(WALL_MODE); break;`. W is also the
  camera key: in the movement `switch` (console closed), `case SDLK_W: gh->WDown = true; break;` becomes
  `case SDLK_W: if (!gh->isAltDown) gh->WDown = true; break;`, so Alt + W doesn't move the view. If both `switch`
  statements see the same key press (read the function: the movement one is in the `else` of the console check),
  that one change is enough.
- `rmb_pressed` is also called for Right Shift + Enter (keyboard-only right click): `gh->RMBDown` is false then, so
  the wall case returns.
- `rclick_pending = gh->mode == DRAG_MODE;` stays: the wall tool's right click isn't a menu click.

- [ ] **Step 3: The preview**

`src/graphics.c`, at the end of the function that ends with `draw_attack_marks();`:

```c
    /* the wall tool's stroke: a faded brush where it paints, red outlines on the walls it erases */
    if (wall_tool_active()) {
        const HexList *s = wall_tool_stroke();
        double hs = gh->hexSize;
        for (int i = 0; i < s->count; i++) {
            if (!wall_tool_paints(s->items[i])) continue;
            Vec2 c = hex_center(s->items[i]);
            dr_set_alpha(0.5f);
            dr_image(wall_tool_brush(), (int)(c.x - hs), (int)(c.y - SQRT3 * hs / 2), (int)(2 * hs),
                     (int)(SQRT3 * hs));
            dr_set_alpha(1);
            draw_hex(s->items[i], 2, rgb_hex(0x3FAF5F));
        }
        for (int i = 0; i < gh->entities.count; i++)
            if (wall_tool_erases(gh->entities.items[i])) draw_hex(gh->entities.items[i]->tile, 3, COLOR_RED);
    }
```

The rectangle is the one `draw_entities` uses for walls (`entity_draw_size` is `SQRT3` for a wall:
`ds * hs * 2 / SQRT3` = `2 * hs`, `ds * hs` = `SQRT3 * hs`).

- [ ] **Step 4: Build and try it**

Run: `make && make test`
Expected: PASS. In `./toh`: Alt + W, right press opens the PNG dialog; choose one; right drag paints; Shift +
right drag erases.

### Task 4: The strip

**Files:**
- Create: `src/wall_ui.h`, `src/wall_ui.c`
- Modify: `src/main.c`, `Makefile`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_stubs.c`: `int stub_tool_mode; void io_select_tool_mode(int mode) { stub_tool_mode = mode; }`.

`tests/core_test.c`: add `#include "wall_ui.h"`, `extern int stub_wall_pictures, stub_tool_mode;` and:

```c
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
```

Call it from `main` after `test_wall_tool();`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: wall_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/wall_ui.h`**

```c
/* The wall tool's strip: a small non-modal panel beside the toolbox while the tool is selected, with the current
 * picture and Change picture…. */
#ifndef TOH_WALL_UI_H
#define TOH_WALL_UI_H

#include <stdbool.h>

#define WALL_STRIP_PANEL "wall.strip"

/* Once per frame: shown, with its top left corner at x, y (beside the tool); or closed. */
void wall_ui_update(bool shown, float x, float y);

#endif
```

- [ ] **Step 4: Write `src/wall_ui.c`**

```c
/* The wall tool's strip (see wall_ui.h). */
#include "wall_ui.h"

#include "app.h"
#include "panel.h"
#include "wall_tool.h"

#include <string.h>

#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }

static const HudElement TOP[] = {
    { .type = HUD_IMAGE, .key = "wt.pic", .width = 48 },
    { .type = HUD_LABEL, .key = "wt.help", .width = 200, .lines = 2 },
};
static const HudElement BUTTON[] = {
    { .type = HUD_BUTTON, .key = "wt.change", .accent = HUD_ACCENT_BLUE, .label = "Change picture…", .width = 256 },
};
static const HudRow ROWS[] = { ROW(TOP), ROW(BUTTON) };

static void publish(Panel *p) {
    hud_set_image("wt.pic", wall_tool_brush());
    hud_set_label("wt.help", wall_tool_brush() ? "Right drag: paint\nShift: erase" : "No picture yet\nRight click: choose one");
    hud_set_button("wt.change", "Change picture…", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON || !ev->key) return;
    if (!strcmp(ev->key, "wt.change")) gfx_request_wall_picture();
    else if (!strcmp(ev->key, "wt.esc")) { /* Esc: the stroke, else the tool */
        if (wall_tool_active()) wall_tool_cancel();
        else io_select_tool_mode(DRAG_MODE);
    }
}

void wall_ui_update(bool shown, float x, float y) {
    bool open = panel_find(WALL_STRIP_PANEL) != NULL;
    if (!shown) {
        if (open) panel_close_id(WALL_STRIP_PANEL);
        return;
    }
    if (open) return;
    PanelDef def = { .id = WALL_STRIP_PANEL, .rows = ROWS, .nrows = 2, .place = HUD_PLACE_AT, .x = x, .y = y,
                     .cancelKey = "wt.esc", .publish = publish, .on_event = on_event };
    panel_open(&def);
}
```

A1 sends Esc to the top panel, and a panel without a cancel key closes on it; the next frame would open the strip
again. So the strip has a cancel key of its own, `wt.esc` (no button has it). Esc cancels the stroke, or without
one switches back to the Drag tool, which then closes the strip.

Add `src/wall_ui.c` to `CORE_SRC`.

`src/main.c`, after the `toolbox_layout` lines (Task 2):

```c
        const Tool *wt = &gh->toolbox.tools[5];
        wall_ui_update(gh->mode == WALL_MODE && !session_is_client(), gh->toolbox.size + 4, wt->hitbox.y);
```

- [ ] **Step 5: Run the tests**

Run: `make && make test`
Expected: PASS.

### Task 5: e2e, guides, commit

**Files:**
- Create: `tests/e2e_walls.sh`
- Modify: `Makefile`, `gmcontrols.md`, `README.md`

- [ ] **Step 1: e2e**

`tests/e2e_walls.sh` (`chmod +x`):

```bash
#!/usr/bin/env bash
# End-to-end check of the wall tool: Alt + W, the first right press asks for a picture (--auto-file answers),
# a right drag paints walls on the tiles it crosses, a Shift + right drag erases them.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_walls.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
occupied() {
    local v
    v=$(magick "$1" -crop 16x16+$(($2 - 8))+$(($3 - 8)) +repage -colorspace gray -format '%[fx:mean]' info:)
    awk -v v="$v" 'BEGIN { exit !(v < 0.8) }'
}
pic=resources/images/toolIcons/area.png

timeout 60 ./toh --size 800x600 --auto-file "$pic" \
    --exec "@down lalt" --exec "@key w" --exec "@up lalt" --exec "@wait 2" \
    --exec "@panelrect wall.strip wt.change $out/strip.txt" \
    --exec "@move 300 200" --exec "@rdown 300 200" --exec "@rup 300 200" --exec "@wait 5" \
    --exec "@rdown 300 200" --exec "@rdrag 360 200" --exec "@rdrag 420 200" --exec "@rdrag 480 200" \
    --exec "@rdrag 540 200" --exec "@rup 540 200" \
    --exec "@wait 5" --exec "@move 600 500" --exec "@wait 2" --exec "@shot $out/painted.png" \
    --exec "@down lshift" --exec "@rdown 420 200" --exec "@rup 420 200" --exec "@up lshift" \
    --exec "@wait 5" --exec "@move 600 500" --exec "@wait 2" --exec "@shot $out/erased.png" \
    --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

[ -s "$out/strip.txt" ] || fail "Alt + W did not show the wall strip"
occupied "$out/painted.png" 300 200 && occupied "$out/painted.png" 420 200 && occupied "$out/painted.png" 540 200 \
    || fail "the right drag did not paint"
! occupied "$out/erased.png" 420 200 || fail "Shift + right click did not erase"
occupied "$out/erased.png" 300 200 && occupied "$out/erased.png" 540 200 || fail "erasing removed too much"

echo "e2e walls: OK"
```

`@rdown`, `@rdrag` and `@rup` are the scripts' right button press, held motion and release. The first press and
release opens the picture dialog, which `--auto-file` answers. Moving the mouse away before each screenshot keeps
the hover outline off the checked tiles. The default hexes are 40 px (`gh->hexSize`), more than 60 px
across, so points 120 px apart on one row are different tiles; the drag's steps of 60 px cross every tile between
them.

Add `./tests/e2e_walls.sh` to the `e2e` target.

Run: `make && ./tests/e2e_walls.sh && make e2e`
Expected: `e2e walls: OK`, all others OK (`e2e_moves.sh` and the others select tools by Alt + letter; none uses
Alt + W).

- [ ] **Step 2: Guides**

`gmcontrols.md`:
- section 10's title: "Tools: measure, line, area, cone, drag" → "Tools: measure, line, area, cone, drag, walls";
- its table, after the Cone row:

```markdown
| Alt + W | Walls (only you) | Right click or right drag paints walls with the wall picture on every tile the mouse crosses (one change when you let go; tiles with a wall are skipped). Shift + right click / drag erases the walls instead. The faded picture (green outline) or a red outline shows the stroke. Esc or a left click cancels it. A strip beside the toolbox shows the picture and **Change picture…** (a PNG, cut to a hexagon like `:w`). Without a picture the first right click asks for one. |
```

- section 5 (Walls): add at the end: "**Or paint them:** the Walls tool (Alt + W, section 10). The picture you last
  gave `:w` or **Change picture…** is the one it paints with; it isn't saved."
- section 19: players' tools: "use the measure and attack tools" stays (they don't have Walls); add nothing.

`README.md`, Controls table: add `| Alt + W (GM) | wall tool: right drag paints walls, Shift + right drag erases |`.

- [ ] **Step 3: Commit**

```bash
git add src/app.h src/tools.c src/input.c src/graphics.c src/main.c src/wall_ui.h src/wall_ui.c Makefile \
        tests/core_stubs.c tests/core_test.c tests/e2e_walls.sh gmcontrols.md README.md
git commit -m "Wall tool: Alt + W, right drag paints walls, Shift erases, a strip to change the picture"
```

Test mode: no new requirement (walls are the GM's; no turn, cost or cooldown).
