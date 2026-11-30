/* The HUD adapter: chooses the character, publishes the values the config's keys name, and turns HUD events into
 * game actions. This is the only HUD file that touches game state (see hud.h). */
#include "hud_game.h"

#include "hotbar.h"
#include "hotbar_ui.h"
#include "radial_game.h"
#include "charcreate.h"
#include "cond_ui.h"
#include "conditions.h"
#include "hud_create.h"
#include "party.h"
#include "quick_ui.h"
#include "session.h"
#include "sheet_ui.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static unsigned frame = 1; /* counts updates; Entity.panelFrame 0 means never shown */
static uint32_t shown_id;  /* the character the bar shows (a click on the tab opens its sheet); 0 = none */

/* ---- which character ---- */

static bool mine(const Entity *e) {
    return e && e->type == ENTITY_CHARACTER && e->owner[0] && strcasecmp(e->owner, session_my_name()) == 0;
}

bool hud_can_see(const Entity *e) {
    if (!e || e->type != ENTITY_CHARACTER) return false;
    if (!session_is_client()) return true;
    return mine(e) || party_visible(e, session_my_name());
}

Entity *hud_pick_character(int *others, bool *from_selection) {
    Entity *best = NULL;
    int n = 0;
    for (int i = 0; i < gh->selectedEntities.count; i++) {
        bool dup = false;
        for (int j = 0; j < i && !dup; j++) dup = gh->selectedEntities.items[j] == gh->selectedEntities.items[i];
        Entity *e = dup ? NULL : entity_by_id(gh->selectedEntities.items[i]);
        if (!hud_can_see(e)) continue;
        n++;
        if (!best || e->id < best->id) best = e;
    }
    *others = best ? n - 1 : 0;
    *from_selection = best != NULL;
    if (best || !session_is_client()) return best;
    for (int i = 0; i < gh->entities.count; i++) {
        Entity *e = gh->entities.items[i];
        if (mine(e) && (!best || e->id < best->id)) best = e;
    }
    return best;
}

/* ---- publishing ---- */

static void publish_character(Entity *e, int others, bool from_selection, float dt, bool *moving) {
    char name[CHAR_NAME_MAX + 16], extra[HUD_TEXT_MAX] = "";
    entity_display_name(e, name, sizeof(name));
    bool dead = hp_stage(e->health, e->maxHealth) == HP_DEAD;
    bool tired = e->maxStamina > 0 && e->stamina <= 0;
    int n = others > 0 ? snprintf(extra, sizeof(extra), "+%d", others) : 0;
    if (dead || tired)
        snprintf(extra + n, sizeof(extra) - (size_t)n, "%s(%s)", n ? " " : "", dead ? "dead" : "exhausted");
    hud_set_target(name, extra, from_selection);
    char v[16], tip[HUD_TEXT_MAX];
    snprintf(v, sizeof(v), "%d", e->attr[ATTR_STR]);
    hud_set_pill("pill.left", "STR", v);
    snprintf(v, sizeof(v), "%d", e->attr[ATTR_AGI]);
    hud_set_pill("pill.right", "AGI", v);
    snprintf(tip, sizeof(tip), "COG %d · SPI %d · Click: character sheet", e->attr[ATTR_COG], e->attr[ATTR_SPI]);
    hud_set_target_tip(tip);

    /* bar animation: a character that wasn't shown in the previous frame starts without one */
    float hpf = bar_fraction(e->health, e->maxHealth), stf = bar_fraction(e->stamina, e->maxStamina);
    if (e->panelFrame != frame - 1) {
        bar_anim_reset(&e->hpAnim, hpf);
        bar_anim_reset(&e->staminaAnim, stf);
    }
    e->panelFrame = frame;
    if (bar_anim_step(&e->hpAnim, hpf, dt)) *moving = true;
    if (e->maxStamina <= 0) bar_anim_reset(&e->staminaAnim, stf); /* no bar: a new one appears at its value */
    else if (bar_anim_step(&e->staminaAnim, stf, dt)) *moving = true;

    HudBar hp = { 0 };
    bar_anim_spans(&e->hpAnim, &hp.solidLo, &hp.solidHi, &hp.lightLo, &hp.lightHi);
    HpBar layout = hp_bar_layout(e->health, e->maxHealth, 0, 1); /* in fractions of the frame */
    if (layout.lines) hp.markers[hp.nmarkers++] = (HudMarker){ layout.injured_x, HUD_MARK_LINE };
    if (layout.critical) hp.markers[hp.nmarkers++] = (HudMarker){ layout.critical_x, HUD_MARK_TICK };
    snprintf(hp.text, sizeof(hp.text), "%d/%d", e->health, e->maxHealth);
    hud_set_bar("hp", &hp);

    if (e->maxStamina > 0) {
        HudBar st = { 0 };
        bar_anim_spans(&e->staminaAnim, &st.solidLo, &st.solidHi, &st.lightLo, &st.lightHi);
        snprintf(st.text, sizeof(st.text), "%d/%d", e->stamina, e->maxStamina);
        hud_set_bar("stamina", &st);
    }
}

/* The hotbar (hotbar.h): the favourite actions of the character the HUD shows (NULL: none). */
static void publish_hotbar(const Entity *e) {
    for (int i = 0; i < HOTBAR_SLOTS; i++) {
        HudSlot s = { 0 };
        const HotbarAction *a = hotbar_action(hotbar_get(i));
        if (a) {
            const char *why = radial_game_action_why(e ? e->id : 0, a->id);
            s.state = why ? HUD_SLOT_UNAVAILABLE : HUD_SLOT_AVAILABLE;
            snprintf(s.label, sizeof(s.label), "%s", a->label);
            if (why) snprintf(s.tip, sizeof(s.tip), "%s: %s", a->label, why);
            else snprintf(s.tip, sizeof(s.tip), "%s", a->name);
            s.ownAccent = true;
            s.accent = a->accent;
        }
        hud_set_slot("hotbar", i, &s);
    }
}

static uint32_t hotbar_actor; /* the character publish_hotbar last showed */

HudScreen hud_game_screen(void) {
    Rect con = console_panel_rect(); /* y = window height while the console is closed */
    float scale = gh->console.fontSize > 0 ? (float)gh->console.fontSize / 16.0f : 1;
    return (HudScreen){ (float)gh->winW, (float)gh->winH, (float)con.y, (float)gh->toolbox.size, scale };
}

void hud_game_refresh_screen(void) {
    HudScreen s = hud_game_screen();
    hud_set_screen(&s);
}

/* the rows hud_game asked for last (NULL = HUD_ROWS); switched only on a change, since hud_use_config drops the
 * focus and the layout */
static const HudRow *shown_rows;
static int shown_n;
static int focused_step = -1; /* the step whose name field got the focus; -1 = none */
static unsigned focused_gen;   /* and the draft's (CharCreate.gen) */

/* The condition chips (hud_config_conditions): the oldest HUD_COND_CHIPS, then "+N". */
static void publish_conditions(const Entity *e) {
    int n = e->conds.count;
    for (int i = 0; i < n && i < HUD_COND_CHIPS; i++) {
        const Condition *c = &e->conds.items[i];
        const ConditionDef *d = cond_def(c->def);
        char t[HUD_TEXT_MAX], full[HUD_TEXT_MAX * 2], tip[HUD_TEXT_MAX * 2 + 32]; /* hud_set_tip cuts it */
        cond_short_text(c, t, sizeof(t));
        cond_text(c, full, sizeof(full));
        snprintf(tip, sizeof(tip), "%s · Click: conditions", full);
        hud_set_button(HUD_COND_KEYS[i], t, true, NULL);
        hud_set_button_accent(HUD_COND_KEYS[i], !d                           ? HUD_ACCENT_GREY
                                                : d->effect == COND_HARMFUL    ? HUD_ACCENT_RED
                                                : d->effect == COND_BENEFICIAL ? HUD_ACCENT_GREEN
                                                                               : HUD_ACCENT_GREY);
        hud_set_tip(HUD_COND_KEYS[i], tip);
    }
    if (n > HUD_COND_CHIPS) {
        char t[16];
        snprintf(t, sizeof(t), "+%d", n - HUD_COND_CHIPS);
        hud_set_button("cond.more", t, true, NULL);
        hud_set_tip("cond.more", "More conditions · Click: conditions");
    }
}

static void use_rows(const HudRow *r, int n) {
    if (r == shown_rows && n == shown_n) return;
    shown_rows = r;
    shown_n = n;
    hud_use_config(r, n);
}

static void reset_rows(void) {
    shown_rows = NULL;
    shown_n = 0;
    focused_step = -1;
    hud_use_config(NULL, 0);
}

/* nothing for the bar to show: a player owns no character; the GM (or alone) has none on the board */
static bool viewer_has_none(void) {
    for (int i = 0; i < gh->entities.count; i++) {
        const Entity *e = gh->entities.items[i];
        if (session_is_client() ? mine(e) : e->type == ENTITY_CHARACTER) return false;
    }
    return true;
}

bool hud_game_update(float dt) {
    shown_id = 0;
    frame++;
    hud_game_refresh_screen();
    if (gh->nthemes > 0) hud_set_border(gfx_theme()->secondary); /* like the console's border, also while fading */
    hud_begin_frame();
    if (!hud_visible()) return false;
    if (gh->console.active) hud_blur(); /* typing goes to the console now */
    const CharCreate *c = cc_state();
    const HudRow *r;
    int n;
    if (c->active && !c->placing) { /* the steps */
        hud_create_rows(&r, &n);
        use_rows(r, n);
        hud_create_publish();
        /* a step opens, or a new draft on the same step: the name field gets the focus (and the draft's text) */
        if ((int)c->step != focused_step || c->gen != focused_gen) {
            focused_step = (int)c->step;
            focused_gen = c->gen;
            if (c->step == CC_NAME && !gh->console.active) hud_focus("cc.name");
        }
        return false;
    }
    focused_step = -1;
    if (!c->active) hud_set_plus(!session_is_client()); /* the GM's "+"; hidden while creating (also placing) */
    if (!c->active && viewer_has_none()) { /* while placing the bar shows its normal rows */
        hud_create_empty_rows(session_is_client() ? session_pending_count() : 0, &r, &n);
        use_rows(r, n);
        hud_create_publish_empty();
        hotbar_actor = 0;
        publish_hotbar(NULL);
        return false;
    }
    bool moving = false;
    int others;
    bool from_selection;
    Entity *e = hud_pick_character(&others, &from_selection);
    if (e && e->conds.count > 0) { /* the rows with the condition chips */
        const HudRow *cr;
        int cn;
        hud_config_conditions(e->conds.count, &cr, &cn);
        use_rows(cr, cn);
    } else {
        use_rows(NULL, 0);
    }
    shown_id = e ? e->id : 0;
    if (e) {
        publish_character(e, others, from_selection, dt, &moving);
        publish_conditions(e);
    }
    hotbar_actor = e ? e->id : 0;
    publish_hotbar(e);
    return moving;
}

/* ---- events ---- */

static void on_event(const HudEvent *ev) {
    if (hud_create_event(ev)) return; /* the creation rows' "cc.*" keys */
    switch (ev->type) {
    case HUD_EV_TARGET_CLOSED: /* like a click on empty map */
        entities_clear_highlights();
        da_clear(&gh->selectedTiles);
        break;
    case HUD_EV_TARGET_CLICKED: /* the character sheet (not while the creation steps use the bar) */
        if (shown_id) sheet_ui_open(shown_id);
        break;
    case HUD_EV_SLOT_USED: /* the slot's action for the character the HUD shows */
        radial_game_start_action(hotbar_actor, hotbar_get(ev->slot));
        break;
    case HUD_EV_SLIDER_CHANGED: /* the config has no slider */
        break;
    case HUD_EV_PLUS: /* the GM's "+": the rows switch to the steps in the next update */
        cc_start(NULL);
        break;
    case HUD_EV_BUTTON: /* the HP and stamina bars (hud_config.c gives them a label: clickable), the condition chips */
        if (shown_id && ev->key && (!strcmp(ev->key, "hp") || !strcmp(ev->key, "stamina"))) {
            HudRect bar, panel;
            if (hud_part_rect(ev->key, &bar) && hud_part_rect("panel", &panel)) {
                float above = 110 * hud_layout_scale(); /* about the popup's height */
                quick_ui_open(shown_id, ev->key[0] == 'h' ? QUICK_HP : QUICK_STAMINA, bar.x, panel.y - above);
            }
        } else if (shown_id && ev->key && !strncmp(ev->key, "cond.", 5)) {
            HudRect chip, panel;
            if (hud_part_rect(ev->key, &chip) && hud_part_rect("panel", &panel))
                cond_ui_open(shown_id, chip.x, panel.y - 200 * hud_layout_scale()); /* above the HUD */
        }
        break;
    case HUD_EV_TEXT: case HUD_EV_SUBMIT: case HUD_EV_STEP: case HUD_EV_CHOICE:
        break; /* only the creation rows have controls */
    }
}

void hud_game_init(const char *resource_dir) {
    hud_icons_init(resource_dir);
    hud_set_event_handler(on_event);
    reset_rows();
}

void hud_game_shutdown(void) {
    hud_set_event_handler(NULL);
    hud_icons_free();
    reset_rows();
}

/* ---- input ---- */

bool hud_game_mouse_down(Vec2 p) {
    hud_game_refresh_screen();
    return hud_mouse_down((float)p.x, (float)p.y);
}

bool hud_game_right_down(Vec2 p) {
    hud_blur();
    if (!hud_visible()) return false;
    hud_game_refresh_screen();
    for (int i = 0; i < HOTBAR_SLOTS; i++) {
        char part[16];
        HudRect r;
        snprintf(part, sizeof(part), "hotbar.%d", i + 1); /* hud_part_rect's slots are 1-based */
        if (hud_part_rect(part, &r) && hud_rect_contains(r, (float)p.x, (float)p.y)) {
            hotbar_ui_open(i, r.x, r.y);
            return true;
        }
    }
    return false;
}

bool hud_game_mouse_move(Vec2 p) {
    hud_game_refresh_screen();
    return hud_mouse_move((float)p.x, (float)p.y);
}

bool hud_game_mouse_up(Vec2 p) {
    hud_game_refresh_screen();
    return hud_mouse_up((float)p.x, (float)p.y);
}

bool hud_game_contains(Vec2 p) {
    hud_game_refresh_screen();
    return hud_contains((float)p.x, (float)p.y);
}

bool hud_game_key(SDL_Keycode key) {
    if (gh->console.active || gh->isCtrlDown || gh->isAltDown) return false;
    int slot = -1;
    if (key >= SDLK_1 && key <= SDLK_9) slot = (int)(key - SDLK_1);
    else if (key == SDLK_0) slot = 9;
    else if (key >= SDLK_KP_1 && key <= SDLK_KP_9) slot = (int)(key - SDLK_KP_1);
    else if (key == SDLK_KP_0) slot = 9;
    return slot >= 0 && hud_key(slot);
}

bool hud_game_text(const char *utf8) { return hud_text_input(utf8); }

bool hud_game_nav(HudNav n) {
    hud_game_refresh_screen();
    return hud_nav(n);
}
bool hud_game_nav_active(void) { return hud_nav_key() != NULL; }
void hud_game_nav_clear(void) { hud_nav_clear(); }

bool hud_game_text_key(SDL_Keycode key) {
    if (!hud_focused()) return false;
    switch (key) {
    case SDLK_LSHIFT: case SDLK_RSHIFT: case SDLK_LCTRL: case SDLK_RCTRL: case SDLK_LALT: case SDLK_RALT:
        return false; /* the game tracks them */
    case SDLK_RETURN: case SDLK_KP_ENTER:
        if (gh->isCtrlDown || gh->isAltDown) return false; /* console / log toggles */
        return hud_text_key(HUD_EDIT_ENTER);
    case SDLK_V:
        if (gh->isCtrlDown) { /* paste; line breaks become spaces */
            char *clip = SDL_GetClipboardText();
            if (clip) {
                for (char *p = clip; *p; p++)
                    if (*p == '\n' || *p == '\r') *p = ' ';
                hud_text_input(clip);
                SDL_free(clip);
            }
        }
        return true;
    case SDLK_LEFT: return hud_text_key(HUD_EDIT_LEFT);
    case SDLK_RIGHT: return hud_text_key(HUD_EDIT_RIGHT);
    case SDLK_HOME: return hud_text_key(HUD_EDIT_HOME);
    case SDLK_END: return hud_text_key(HUD_EDIT_END);
    case SDLK_BACKSPACE: return hud_text_key(HUD_EDIT_BACKSPACE);
    case SDLK_DELETE: return hud_text_key(HUD_EDIT_DELETE);
    case SDLK_ESCAPE: return hud_text_key(HUD_EDIT_ESCAPE);
    case SDLK_TAB: /* leaves the field for the next control (G2) */
        return hud_nav(gh->isShiftDown || gh->isRShiftDown ? HUD_NAV_PREV : HUD_NAV_NEXT);
    default:
        return true; /* every other key belongs to the field while it has the focus */
    }
}
