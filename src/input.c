/* Mouse and keyboard handling (main/IOHandler). */
#include "app.h"
#include "phases.h"
#include "charcreate.h"
#include "ops.h"
#include "hud_game.h"
#include "target_ui.h"
#include "move_ui.h"
#include "radial_game.h"
#include "panel.h"
#include "help_ui.h"
#include "menu_ui.h"
#include "session.h"
#include "wall_tool.h"
#include "level_tool.h"
#include "dice_ui.h"
#include "commands.h"

#include <stdio.h>

#define CON (&gh->console)

/* A right press with the Drag tool that hasn't moved further than this (pixels) is a click: it opens the menu (while
 * placing a new character: it goes back to the summary). */
#define RCLICK_SLOP 5

static bool rclick_pending; /* a right press (Drag tool, or placing) that may still become a click */
static Vec2 rclick_at;

static void select_entity(void);
static void select_tile(void);

void io_toggle_game_master(void) { gh->gameMaster = !gh->gameMaster; }

/* ---- tool selection --------------------------------------------------------------------- */

static void select_tool(int index) {
    Toolbox *tb = &gh->toolbox;
    if (index < 0 || index >= tb->ntools) return;
    tb->selected = index;
    gh->mode = tb->tools[index].mode;

    /* drop an unfinished measurement when leaving the measure tool */
    if (gh->mode != LENGTH_MODE && gh->measures.count > 0) {
        if (!gh->measures.items[gh->measures.count - 1].finished) gh->measures.count--;
        io_update_total_length();
        gh->totalLength->coords = gh->totalLength->displayCoords = (Vec2){ tb->size, 20 };
    }
    if (gh->mode != LINE_MODE) gh->hasLineAttack = false;
    if (gh->mode != AREA_MODE) gh->hasAreaAttack = false;
    if (gh->mode != CONE_MODE) gh->hasConeAttack = false;
    da_clear(&gh->attackTiles);
    if (gh->mode != WALL_MODE) wall_tool_cancel();
    if (gh->mode != LEVEL_MODE) level_tool_cancel();
}

static void select_tool_mode(int mode) {
    for (int i = 0; i < gh->toolbox.ntools; i++)
        if (gh->toolbox.tools[i].mode == mode) { select_tool(i); return; }
}

void io_select_tool_mode(int mode) { select_tool_mode(mode); }

/* ---- helpers ---------------------------------------------------------------------------------- */

void io_update_total_length(void) {
    int length = 0;
    for (int i = 0; i < gh->measures.count; i++) length += measure_length(&gh->measures.items[i]);
    if (!gh->totalLength) {
        gh->totalLength = marker_new(gh->mousePos, MARKER_STAT, false);
        snprintf(gh->totalLength->suffix, sizeof(gh->totalLength->suffix), "ft");
    }
    gh->totalLength->stat = length;
    gh->totalLength->coords = gh->totalLength->displayCoords = gh->mousePos;
    gh->totalLength->visible = length > 0; /* hide when 0 */
}

static void log_mouse_pos(Vec2 p) {
    if (!gh->mouseLog) {
        gh->mouseLog = marker_new((Vec2){ 0, 0 }, MARKER_COORDINATES, true);
        marker_add(gh->mouseLog);
    }
    gh->mouseLog->coords = gh->mouseLog->displayCoords = p;
}

static void refresh_preview(void) {
    da_clear(&gh->entityPreviewTiles);
    gfx_add_entity_preview_tiles();
}

/* Hexagon under the cursor and dependent previews. */
static void update_mouse_tile(void) {
    Hex h;
    if (!hex_find_closest(gh->mousePos, &h)) return;
    if (!gh->hasCurrentHex || !hex_eq(h, gh->currentHexagon) || !gh->hasTileUnderMouse) {
        gh->currentHexagon = h;
        gh->hasCurrentHex = true;
        gh->tileUnderMouse = h;
        gh->hasTileUnderMouse = true;
        if (gh->isShiftDown) refresh_preview();
    }
}

/* Moves the keyboard cursor to neighbour 1..6, scrolling the view when it leaves the window. */
static void move_tile_under_mouse(int dir) {
    if (!gh->hasTileUnderMouse) {
        Hex h;
        if (hex_find_closest((Vec2){ gh->winW / 2, gh->winH / 2 }, &h)) {
            gh->tileUnderMouse = h;
            gh->hasTileUnderMouse = true;
        }
    }
    if (gh->hasTileUnderMouse) {
        Hex cur = gh->tileUnderMouse;
        Hex next = hex_neighbor_raw(cur, dir - 1);
        Vec2 oc = hex_center(cur), nc = hex_center(next);
        if (nc.x < 0 || nc.y < 0 || nc.x > gh->winW || nc.y > console_panel_rect().y ||
            hud_game_contains(nc))
            gfx_grid_offset((int)(oc.x - nc.x), (int)(oc.y - nc.y));
        gh->tileUnderMouse = next;
        gh->hasTileUnderMouse = true;
    }
    gh->mouseActive = false;
}

/* ---- selection ---------------------------------------------------------------------------- */

/* The entity on the current tile nearest to the pointer. Characters sharing a tile are drawn side by side,
 * so they are told apart by where their picture was drawn; walls count from the tile's centre. */
/* The entity on tile h whose picture is nearest to p (characters sharing a tile stand side by side). */
static Entity *entity_near(Hex h, Vec2 p) {
    Entity *best = NULL;
    double best_d = 0;
    for (int i = 0; i < gh->entities.count; i++) {
        Entity *e = gh->entities.items[i];
        /* where it will be, or where its token stands until its declared moves resolve (phases.h) */
        if (!entity_occupies(e, h) && !phases_shown_on(e, h)) continue;
        Vec2 c = e->type == ENTITY_CHARACTER && e->drawSize > 0
                     ? (Vec2){ e->location.x + e->drawSize / 2, e->location.y + e->drawSize / 2 }
                     : hex_center(e->tile);
        double d = (c.x - p.x) * (c.x - p.x) + (c.y - p.y) * (c.y - p.y);
        if (!best || d < best_d) {
            best = e;
            best_d = d;
        }
    }
    return best;
}

static Entity *entity_under_cursor(void) {
    return entity_near(gh->currentHexagon, gh->mouseActive ? gh->mousePos : hex_center(gh->currentHexagon));
}

/* Adds e (may be NULL) to the selection and shows the first selected character's movement range. */
static void select_one(Entity *e) {
    if (e) {
        bool have = false;
        for (int i = 0; i < gh->selectedEntities.count; i++) have |= gh->selectedEntities.items[i] == e->id;
        if (!have) da_push(&gh->selectedEntities, e->id);
        gh->hasSelectedEntity = true;
    }

    if (gh->hasSelectedEntity) ts_free(&gh->entityRangeTiles);
    if (!gh->hasSelectedEntity || gh->selectedEntities.count == 0) return;

    /* movement range of the first selected character; astar_range already checks
     * that the character fits on every tile it would cover */
    Entity *ch = entity_by_id(gh->selectedEntities.items[0]);
    if (!ch || ch->type != ENTITY_CHARACTER) return;
    astar_range(ch->tile, ch->speed, ch, &gh->entityRangeTiles);
}

/* Click: selects the entity under the pointer, or deselects it when it is selected already. */
static void select_entity(void) {
    Entity *e = entity_under_cursor();
    for (int i = 0; e && i < gh->selectedEntities.count; i++) {
        if (gh->selectedEntities.items[i] == e->id) {
            da_remove_at(&gh->selectedEntities, i); /* toggle off */
            return;
        }
    }
    select_one(e);
}

void io_select_entity(const Entity *e) {
    gh->currentHexagon = e->tile;
    gh->hasCurrentHex = true;
    select_one((Entity *)e);
}

static void select_tile(void) {
    da_clear(&gh->path);
    for (int i = 0; i < gh->selectedTiles.count; i++) {
        if (hex_eq(gh->currentHexagon, gh->selectedTiles.items[i])) {
            da_remove_at(&gh->selectedTiles, i); /* toggle off */
            return;
        }
    }
    if (!gh->isShiftDown) da_push(&gh->selectedTiles, gh->currentHexagon);
    if (gh->selectedEntities.count == 0) return;

    Entity *sel = entity_by_id(gh->selectedEntities.items[0]);
    bool is_char = sel && sel->type == ENTITY_CHARACTER;
    /* Shift+click inside the range moves the character; GM mode moves anywhere. */
    if (is_char && ((gh->isShiftDown && ts_has(&gh->entityRangeTiles, gh->currentHexagon)) || gh->gameMaster)) {
        Op op = { .type = OP_MOVE, .id = sel->id, .tile = gh->currentHexagon };
        if (ops_submit(&op) != OPR_OK) return;

        gh->hasSelectedEntity = false;
        da_clear(&gh->selectedEntities);
        ts_free(&gh->entityRangeTiles);
        da_clear(&gh->selectedTiles);

        /* reselect it at its new position (in a session the move comes back from the host first,
         * and session.c selects it then) */
        if (hex_eq(sel->tile, gh->currentHexagon)) io_select_entity(sel);
    }
}

/* ---- mouse buttons -------------------------------------------------------------------------- */

/* A press on the toolbox selects that tool; true = it hit one. */
static bool toolbox_pressed(void) {
    for (int i = 0; i < gh->toolbox.ntools; i++)
        if (rect_contains(gh->toolbox.tools[i].hitbox, gh->mousePos)) {
            select_tool(i);
            return true;
        }
    return false;
}

/* A press on the toolbox's log button opens or closes the log view; true = it hit it. */
static bool log_button_pressed(void) {
    int strip_h = gh->winH - console_panel_rect().h;
    if (!rect_contains(toolbox_log_rect(&gh->toolbox, strip_h), gh->mousePos)) return false;
    console_toggle_log_view();
    return true;
}

/* A press on the die button (above the log button) opens or closes the dice tray; true = it hit it. */
static bool dice_button_pressed(void) {
    int strip_h = gh->winH - console_panel_rect().h;
    if (!rect_contains(toolbox_dice_rect(&gh->toolbox, strip_h), gh->mousePos)) return false;
    dice_ui_toggle();
    return true;
}

/* A press on ☰ (the top of the toolbox) opens the menu; while it is open the press closes it (panel_mouse_down). */
static bool menu_button_pressed(void) {
    if (!rect_contains(toolbox_menu_rect(&gh->toolbox), gh->mousePos)) return false;
    menu_ui_toggle((float)gh->toolbox.size + 4, 4);
    return true;
}

static void lmb_pressed(void) {
    gh->LMBDown = true;
    toolbox_pressed();

    if (!gh->isCtrlDown && !gh->isShiftDown) {
        da_clear(&gh->selectedEntities);
        da_clear(&gh->selectedTiles);
    }
    Hex h;
    if (!hex_find_closest(gh->mousePos, &h)) return;
    gh->currentHexagon = h;
    gh->hasCurrentHex = true;
    select_tile();
    if (!gh->isShiftDown) select_entity();
}

static void rmb_pressed(void) {
    switch (gh->mode) {
    case DRAG_MODE:
        if (gh->mouseActive) {
            gh->dragStart = gh->mousePos;
            gh->hasDragStart = true;
        }
        break;
    case LENGTH_MODE:
        if (gh->measures.count > 0 && measure_finish(&gh->measures.items[gh->measures.count - 1]))
            return; /* double click on the origin cleared all measurements */
        if (!gh->hasTileUnderMouse) return;
        da_push(&gh->measures, ((Measure){ .origin = gh->tileUnderMouse }));
        break;
    case LINE_MODE:
        if (!gh->hasTileUnderMouse) return;
        gh->lineAttack = (LineAttack){ .origin = gh->tileUnderMouse };
        gh->hasLineAttack = true;
        break;
    case AREA_MODE:
        if (!gh->hasTileUnderMouse) return;
        gh->areaAttack = (AreaAttack){ .origin = gh->tileUnderMouse, .originPoint = hex_center(gh->tileUnderMouse) };
        gh->hasAreaAttack = true;
        break;
    case CONE_MODE:
        if (!gh->hasTileUnderMouse) return;
        gh->coneAttack = (ConeAttack){ .origin = gh->tileUnderMouse, .originPoint = hex_center(gh->tileUnderMouse),
                                       .angle = 91 };
        gh->hasConeAttack = true;
        break;
    case WALL_MODE: {
        /* the mouse only (not Enter); the press's own tile: drags don't update tileUnderMouse */
        Hex h;
        if (!gh->RMBDown || session_is_client() || !hex_find_closest(gh->mousePos, &h)) return;
        if (!wall_tool_begin(gh->isShiftDown)) { /* no picture yet */
            gfx_request_wall_picture();
            return;
        }
        wall_tool_add(h);
        break;
    }
    case DELETE_MODE: { /* the GM: the character or wall under the mouse, after asking (commands.h) */
        Hex h;
        if (session_is_client() || !hex_find_closest(gh->mousePos, &h)) return;
        Entity *e = entity_near(h, gh->mousePos);
        if (!e) console_log("Nothing to delete here");
        else if (e->type == ENTITY_CHARACTER) cmd_confirm_delete_character(e->id);
        else cmd_confirm_delete_wall(h);
        break;
    }
    case LEVEL_MODE: { /* the GM: the mouse only (not Enter); the press's own tile, drags don't update tileUnderMouse */
        Hex h;
        if (!gh->RMBDown || session_is_client() || !hex_find_closest(gh->mousePos, &h)) return;
        if (gh->isCtrlDown) { /* pick the tile's level */
            level_tool_pick(h);
            return;
        }
        level_tool_begin(gh->isShiftDown);
        level_tool_add(h);
        break;
    }
    }
}

/* ---- mouse motion & wheel --------------------------------------------------------------------- */

static void mouse_moved(Vec2 p) {
    if (gh->debugMode) log_mouse_pos(p);
    gh->mousePos = p;
    if (gh->mouseActive) update_mouse_tile();
    if (gh->mode == LENGTH_MODE) io_update_total_length();
}

static void mouse_dragged(Vec2 p) {
    gh->mousePos = p;
    if (gh->debugMode) log_mouse_pos(p);
    Hex h;
    if (hex_find_closest(p, &h)) {
        gh->currentHexagon = h;
        gh->hasCurrentHex = true;
        /* Ctrl + drag: multi-select tiles */
        if (gh->isCtrlDown && gh->LMBDown && !hl_contains(&gh->selectedTiles, h)) {
            da_push(&gh->selectedTiles, h);
            select_entity();
        }
    }
    if (gh->mode == DRAG_MODE) gfx_drag(p);
    if (gh->mode == WALL_MODE && wall_tool_active() && hex_find_closest(p, &h)) wall_tool_add(h);
    if (gh->mode == LEVEL_MODE && level_tool_active() && hex_find_closest(p, &h)) level_tool_add(h);
}

static void mouse_wheel(int notches) {
    if (notches == 0) return;
    if (rect_contains(console_panel_rect(), gh->mousePos)) {
        console_scroll_log(notches);
        return;
    }
    if (gh->isCtrlDown) {
        /* reserved */
    } else if (gh->isShiftDown) {
        if (gh->mode == CONE_MODE && gh->hasConeAttack) cone_change_angle(&gh->coneAttack, notches);
        else if (gh->mode == LEVEL_MODE && !session_is_client()) /* wheel up: one level up */
            level_tool_set_brush(level_tool_brush() - notches);
    } else {
        gfx_zoom(notches, gh->mousePos, true);
    }
}

/* ---- keyboard ------------------------------------------------------------------------------------ */

static void copy_entities(void) {
    for (int i = 0; i < gh->clipboard.count; i++) entity_free(gh->clipboard.items[i]);
    da_clear(&gh->clipboard);
    for (int i = 0; i < gh->selectedEntities.count; i++) {
        Entity *en = entity_by_id(gh->selectedEntities.items[i]);
        if (en) da_push(&gh->clipboard, entity_clone(en, false));
    }
}

static void paste_entities(void) {
    if (gh->clipboard.count == 0 || !gh->hasTileUnderMouse) return;
    Hex copy = gh->clipboard.items[0]->tile, paste = gh->tileUnderMouse;
    Cube pivot = hex_to_cube(paste.row - copy.row, paste.col - copy.col);
    Op op = { .type = OP_SPAWN };
    for (int i = 0; i < gh->clipboard.count; i++) {
        Entity *en = gh->clipboard.items[i];
        Cube cp = hex_to_cube(en->tile.row, en->tile.col);
        /* like the Java version, the clipboard moves along, so the next paste is relative to this one */
        en->tile = cube_to_hex((Cube){ pivot.x + cp.x, pivot.y + cp.y, pivot.z + cp.z });
        da_push(&op.specs, op_spec_from_entity(en)); /* copies have no owner */
    }
    ops_submit(&op);
    op_free(&op);
}

static void select_all_entities(void) {
    for (int i = 0; i < gh->entities.count; i++) {
        Entity *en = gh->entities.items[i];
        gh->currentHexagon = en->tile;
        gh->hasCurrentHex = true;
        select_one(en);
    }
}

static void zoom_at_cursor(int notches) {
    if (gh->hasTileUnderMouse) gfx_zoom(notches, hex_center(gh->tileUnderMouse), true);
    else gfx_zoom(notches, (Vec2){ gh->winW / 2, gh->winH / 2 }, true);
}

/* the HUD's text-field handling, run on the top panel's surface (panel_run_on_top); Tab goes on to panel_keys */
static bool panel_edit_key(const void *arg) {
    SDL_Keycode key = *(const SDL_Keycode *)arg;
    return key != SDLK_TAB && hud_game_text_key(key);
}
static bool panel_text_input(const void *arg) { return hud_game_text((const char *)arg); }

/* Keys for the open panels while the console is closed. True = used. A modal panel keeps every other key from the
 * map, except the modifiers, Ctrl / Alt + Enter (console, log), ':' (the console, so :q always works) and
 * Ctrl + / - (UI size). */
static bool panel_keys(const SDL_KeyboardEvent *k) {
    SDL_Keycode key = k->key;
    bool enter = key == SDLK_RETURN || key == SDLK_KP_ENTER;
    if (key == SDLK_TAB) return panel_key(gh->isShiftDown || gh->isRShiftDown ? PANEL_KEY_BACKTAB : PANEL_KEY_TAB);
    if (panel_nav_active()) { /* the arrows move a panel's keyboard focus (G2) */
        if (key == SDLK_UP) return panel_key(PANEL_KEY_UP);
        if (key == SDLK_DOWN) return panel_key(PANEL_KEY_DOWN);
        if (key == SDLK_LEFT) return panel_key(PANEL_KEY_LEFT);
        if (key == SDLK_RIGHT) return panel_key(PANEL_KEY_RIGHT);
    }
    if (key == SDLK_ESCAPE) return panel_key(PANEL_KEY_ESCAPE);
    if (enter && !gh->isCtrlDown && !gh->isAltDown) return k->repeat ? panel_any_modal() : panel_key(PANEL_KEY_ENTER);
    if (!panel_any_modal()) return false;
    switch (key) {
    case SDLK_LSHIFT: case SDLK_RSHIFT: case SDLK_LCTRL: case SDLK_RCTRL: case SDLK_LALT: case SDLK_RALT:
    case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_PERIOD: case SDLK_COLON: case SDLK_SEMICOLON:
        return false;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS: case SDLK_MINUS: case SDLK_KP_MINUS:
        return !gh->isCtrlDown;
    default:
        return true;
    }
}

static void key_pressed(const SDL_KeyboardEvent *k) {
    SDL_Keycode key = k->key;
    CON->swallowText = false;
    bool arrow = key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_UP || key == SDLK_DOWN;
    if (!CON->active && (!k->repeat || arrow) && radial_game_key(key)) return; /* the open menu takes the keys (G2) */
    if (!CON->active && panel_text_focused() && panel_run_on_top(panel_edit_key, &key)) return; /* a panel's field */
    if (!CON->active && hud_game_text_key(key)) return; /* the HUD's name field has the focus */
    if (!CON->active && panel_any_open() && panel_keys(k)) return;
    if (!CON->active && key == SDLK_F1 && !k->repeat && !panel_any_modal()) { /* the Controls help */
        help_ui_open();
        return;
    }
    /* Y / N answer the open question (the card) while the console is closed */
    if (!CON->active && !k->repeat && console_confirm_busy() && !gh->isCtrlDown && !gh->isAltDown &&
        (key == SDLK_Y || key == SDLK_N)) {
        console_answer(key == SDLK_Y);
        return;
    }

    if (CON->active) {
        switch (key) {
        case SDLK_UP:   console_arrow_up(); break;
        case SDLK_DOWN: console_arrow_down(); break;
        case SDLK_TAB:  console_autocomplete(); break;
        default:
            console_reset_suggestions();
            console_key_edit(key);
            break;
        }
    } else {
        switch (key) {
        case SDLK_W: if (!gh->isAltDown) gh->WDown = true; break;
        case SDLK_A: gh->ADown = true; break;
        case SDLK_S: gh->SDown = true; break;
        case SDLK_D: if (!gh->isAltDown) gh->DDown = true; break;
        case SDLK_TAB: /* the bar's keyboard focus (G2) */
            hud_game_nav(gh->isShiftDown || gh->isRShiftDown ? HUD_NAV_PREV : HUD_NAV_NEXT);
            break;
        /* the arrows move the bar's keyboard focus while it has one, else the tile cursor */
        case SDLK_LEFT:
            if (hud_game_nav_active()) hud_game_nav(HUD_NAV_LEFT);
            else move_tile_under_mouse(gh->isRShiftDown ? 5 : 6);
            break;
        case SDLK_RIGHT:
            if (hud_game_nav_active()) hud_game_nav(HUD_NAV_RIGHT);
            else move_tile_under_mouse(gh->isRShiftDown ? 2 : 3);
            break;
        case SDLK_UP:
            if (hud_game_nav_active()) hud_game_nav(HUD_NAV_PREV);
            else if (gh->isRShiftDown) zoom_at_cursor(-1);
            else move_tile_under_mouse(1);
            break;
        case SDLK_DOWN:
            if (hud_game_nav_active()) hud_game_nav(HUD_NAV_NEXT);
            else if (gh->isRShiftDown) zoom_at_cursor(1);
            else move_tile_under_mouse(4);
            break;
        case SDLK_L: /* the levels view (Alt + L: the Level tool, below) */
            if (!gh->isAltDown && !gh->isCtrlDown && !k->repeat) cmd_level_view(-1);
            break;
        default:
            if (!k->repeat) hud_game_key(key); /* holding a slot key fires it once */
            break; /* 1..9, 0: hotbar slots */
        }
    }

    /* always active */
    switch (key) {
    case SDLK_ESCAPE:
        if (hud_game_nav_active()) hud_game_nav_clear(); /* drops the bar's keyboard focus first (G2) */
        else if (radial_is_open()) radial_game_close();
        else if (move_ui_active()) {
            move_ui_cancel();
            console_log("Move cancelled");
        } else if (target_ui_active()) {
            target_ui_cancel();
            console_log("%s cancelled", target_ui_name());
        } else if (cc_placing()) {
            cc_back(); /* back to the summary */
        }
        break;
    case SDLK_LSHIFT:
        gh->isShiftDown = true;
        if (gh->selectedEntities.count > 0) refresh_preview();
        break;
    case SDLK_RSHIFT: gh->isRShiftDown = true; break;
    case SDLK_LCTRL: case SDLK_RCTRL: gh->isCtrlDown = true; break;
    case SDLK_LALT:  case SDLK_RALT:  gh->isAltDown = true; break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
        if (k->repeat) break;
        if (gh->isCtrlDown) { gfx_toggle_console(); break; }
        if (gh->isAltDown)  { console_toggle_log(); break; }
        if (CON->active)    { console_command(CON->text); break; }
        if (hud_game_nav_active()) { hud_game_nav(HUD_NAV_PRESS); break; } /* the bar's focused button (G2) */
        if (!gh->mouseActive && cc_placing()) { /* keyboard-only placing */
            if (gh->isRShiftDown) cc_back();
            else if (gh->hasTileUnderMouse) cc_place(gh->tileUnderMouse);
            break;
        }
        if (!gh->mouseActive) {
            /* simulate a click on the keyboard cursor */
            gh->mousePos = gh->hasTileUnderMouse ? hex_center(gh->tileUnderMouse)
                                                 : (Vec2){ gh->winW / 2, gh->winH / 2 };
            if (gh->isRShiftDown && gh->mode == DRAG_MODE) radial_game_open(gh->mousePos); /* the tile's menu (G2) */
            else if (gh->isRShiftDown) rmb_pressed();
            else lmb_pressed();
        }
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (gh->isCtrlDown) gfx_change_ui_scale(1);
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (gh->isCtrlDown) gfx_change_ui_scale(-1);
        break;
    case SDLK_A:
        if (gh->isCtrlDown) select_all_entities();
        else if (gh->isAltDown) select_tool_mode(AREA_MODE);
        break;
    case SDLK_C:
        if (gh->isCtrlDown) copy_entities();
        else if (gh->isAltDown) select_tool_mode(CONE_MODE);
        break;
    case SDLK_V:
        if (gh->isCtrlDown) {
            paste_entities();
            if (CON->active) {
                char *clip = SDL_GetClipboardText();
                if (clip) {
                    for (char *p = clip; *p; p++) if (*p == '\n' || *p == '\r') *p = ' ';
                    console_insert(clip);
                    SDL_free(clip);
                }
            }
        } else if (gh->isAltDown) {
            select_tool_mode(LINE_MODE);
        }
        break;
    case SDLK_S: if (gh->isAltDown) select_tool_mode(LENGTH_MODE); break;
    case SDLK_X: if (gh->isAltDown) select_tool_mode(DRAG_MODE); break;
    case SDLK_W: if (gh->isAltDown && !session_is_client()) select_tool_mode(WALL_MODE); break;
    case SDLK_D: if (gh->isAltDown && !session_is_client()) select_tool_mode(DELETE_MODE); break;
    case SDLK_L: if (gh->isAltDown && !session_is_client()) select_tool_mode(LEVEL_MODE); break;
    case SDLK_PERIOD: case SDLK_COLON: case SDLK_SEMICOLON:
        /* ':' opens the console with ":" typed (Shift+. on German layouts) */
        if (!CON->active && (key == SDLK_COLON || (gh->isShiftDown || gh->isRShiftDown))) {
            gfx_set_console_visibility(true);
            console_set_text(":");
            CON->swallowText = true;
        }
        break;
    default: break;
    }
}

static void key_released(const SDL_KeyboardEvent *k) {
    switch (k->key) {
    case SDLK_W: gh->WDown = false; break;
    case SDLK_A: gh->ADown = false; break;
    case SDLK_S: gh->SDown = false; break;
    case SDLK_D: gh->DDown = false; break;
    case SDLK_LSHIFT:
        gh->isShiftDown = false;
        da_clear(&gh->entityPreviewTiles);
        break;
    case SDLK_RSHIFT: gh->isRShiftDown = false; break;
    case SDLK_LCTRL: case SDLK_RCTRL: gh->isCtrlDown = false; break;
    case SDLK_LALT:  case SDLK_RALT:  gh->isAltDown = false; break;
    default: break;
    }
}

static void text_input(const char *text) {
    if (CON->swallowText) {
        CON->swallowText = false;
        return;
    }
    SDL_Keymod mods = SDL_GetModState();
    if (mods & (SDL_KMOD_CTRL | SDL_KMOD_LALT)) return;
    if (!CON->active && panel_text_focused() && panel_run_on_top(panel_text_input, text)) return;
    if (!CON->active && hud_game_text(text)) return; /* the HUD's name field has the focus */
    if (!CON->active) return;
    console_insert(text);
}

/* ---- dispatch ---------------------------------------------------------------------------------- */

void io_handle_event(const SDL_Event *e) {
    switch (e->type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        gh->mouseActive = true;
        gh->mousePos = (Vec2){ e->button.x, e->button.y };
        if (e->button.button == SDL_BUTTON_LEFT) {
            if (wall_tool_active()) { /* the other button cancels the wall tool's stroke */
                wall_tool_cancel();
                break;
            }
            if (level_tool_active()) { /* the other button cancels the level tool's stroke */
                level_tool_cancel();
                break;
            }
            if (panel_mouse_down(gh->mousePos.x, gh->mousePos.y)) break; /* a panel, or outside a modal one */
            if (log_button_pressed()) break;
            if (dice_button_pressed()) break;
            if (menu_button_pressed()) break;
            if (radial_game_mouse_down(gh->mousePos)) break; /* the open menu takes every left press */
            if (hud_game_mouse_down(gh->mousePos)) break;     /* the HUD keeps its clicks from the map */
            Hex h;
            if (move_ui_active() && hex_find_closest(gh->mousePos, &h) && move_ui_click(h)) break;
            if (target_ui_active() && hex_find_closest(gh->mousePos, &h) && target_ui_click(h)) break;
            if (cc_placing()) { /* placing a new character: the click is for it, not the map (the toolbox works) */
                if (!toolbox_pressed() && hex_find_closest(gh->mousePos, &h)) cc_place(h);
                break;
            }
            lmb_pressed();
        } else if (e->button.button == SDL_BUTTON_RIGHT) {
            rclick_pending = false;
            if (hud_game_right_down(gh->mousePos)) break; /* a hotbar slot: its picker */
            if (panel_right_down(gh->mousePos.x, gh->mousePos.y)) break;
            if (radial_game_right_down(gh->mousePos)) break; /* closed the menu */
            if (move_ui_active()) { /* a right click cancels choosing a tile */
                move_ui_cancel();
                console_log("Move cancelled");
                break;
            }
            if (target_ui_active()) {
                target_ui_cancel();
                console_log("%s cancelled", target_ui_name());
                break;
            }
            if (hud_game_contains(gh->mousePos)) break;
            if (cc_placing()) { /* a right click goes back to the summary; the Drag tool still drags the map */
                gh->RMBDown = true;
                if (gh->mode == DRAG_MODE) rmb_pressed();
                rclick_pending = true;
                rclick_at = gh->mousePos;
                break;
            }
            gh->RMBDown = true;
            rmb_pressed();
            rclick_pending = gh->mode == DRAG_MODE; /* the other tools use the right button themselves */
            rclick_at = gh->mousePos;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e->button.button == SDL_BUTTON_LEFT) {
            Vec2 p = { e->button.x, e->button.y };
            if (!panel_mouse_up(p.x, p.y) && !radial_game_mouse_up(p)) hud_game_mouse_up(p);
            gh->LMBDown = false;
        } else if (e->button.button == SDL_BUTTON_RIGHT) {
            gh->RMBDown = false;
            if (gh->mode == WALL_MODE) wall_tool_end();
            if (gh->mode == LEVEL_MODE) level_tool_end();
            if (gh->mode == DRAG_MODE) gh->hasDragStart = false;
            if (rclick_pending && cc_placing()) cc_back();
            else if (rclick_pending && gh->mode == DRAG_MODE) radial_game_open(rclick_at);
            rclick_pending = false;
        }
        break;
    case SDL_EVENT_MOUSE_MOTION: {
        Vec2 p = { e->motion.x, e->motion.y };
        if (rclick_pending && (p.x - rclick_at.x) * (p.x - rclick_at.x) + (p.y - rclick_at.y) * (p.y - rclick_at.y) >
                                  RCLICK_SLOP * RCLICK_SLOP)
            rclick_pending = false; /* a drag, not a click */
        bool held = (e->motion.state & (SDL_BUTTON_LMASK | SDL_BUTTON_MMASK | SDL_BUTTON_RMASK)) != 0;
        if (panel_mouse_move(p.x, p.y, held)) { /* over a panel (or a modal one is open): nothing below reacts */
            gh->mousePos = p;
            gh->hasTileUnderMouse = false;
            da_clear(&gh->entityPreviewTiles);
            break;
        }
        if (radial_game_mouse_move(p)) { /* over the open menu: nothing under it is highlighted */
            gh->mousePos = p;
            gh->hasTileUnderMouse = false;
            da_clear(&gh->entityPreviewTiles);
            break;
        }
        if (hud_game_mouse_move(p)) { /* dragging the HUD's slider */
            gh->mousePos = p;
            if (gh->hasDragStart) gh->dragStart = p; /* a right drag must not jump after a press on the HUD */
            break;
        }
        if (!(e->motion.state & (SDL_BUTTON_LMASK | SDL_BUTTON_MMASK | SDL_BUTTON_RMASK)) &&
            hud_game_contains(p)) { /* nothing under the panel is highlighted */
            gh->mousePos = p;
            gh->hasTileUnderMouse = false;
            da_clear(&gh->entityPreviewTiles);
            break;
        }
        if (e->motion.state & (SDL_BUTTON_LMASK | SDL_BUTTON_MMASK | SDL_BUTTON_RMASK)) mouse_dragged(p);
        else mouse_moved(p);
        break;
    }
    case SDL_EVENT_MOUSE_WHEEL: {
        int y = e->wheel.integer_y, x = e->wheel.integer_x;
        if (e->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) { y = -y; x = -x; }
        int notches = -y; /* Java: positive rotation = towards the user */
        if (notches == 0 && gh->isShiftDown) notches = -x;
        gh->mousePos = (Vec2){ e->wheel.mouse_x, e->wheel.mouse_y };
        if (panel_contains(gh->mousePos.x, gh->mousePos.y) || hud_game_contains(gh->mousePos) ||
            radial_game_contains(gh->mousePos))
            break;
        mouse_wheel(notches);
        break;
    }
    case SDL_EVENT_KEY_DOWN:
        key_pressed(&e->key);
        break;
    case SDL_EVENT_KEY_UP:
        key_released(&e->key);
        break;
    case SDL_EVENT_TEXT_INPUT:
        text_input(e->text.text);
        break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        hud_clear_hover(); /* a held slider press stays */
        panel_clear_hover();
        radial_clear_hover();
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        /* avoid stuck keys (a known issue of the Java version) */
        gh->isShiftDown = gh->isRShiftDown = gh->isCtrlDown = gh->isAltDown = false;
        gh->WDown = gh->ADown = gh->SDown = gh->DDown = false;
        gh->LMBDown = gh->RMBDown = false;
        hud_cancel_press(); /* a release we won't see */
        panel_cancel_press();
        radial_cancel_press();
        rclick_pending = false;
        gh->hasDragStart = false;
        wall_tool_cancel(); /* the right button's release won't come */
        level_tool_cancel();
        da_clear(&gh->entityPreviewTiles);
        break;
    default:
        break;
    }
}
