/* Stand-ins for the renderer, console and graphics functions that the game core calls,
 * so entity.c, game.c, hex.c, astar.c and ops.c can be tested without a window. */
#include "app.h"
#include "draw.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

App *gh;

char stub_last_log[1024];
int stub_log_count;
Texture *stub_background;

void console_log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(stub_last_log, sizeof(stub_last_log), fmt, ap);
    va_end(ap);
    stub_log_count++;
}

/* Reference counts per texture pointer, so tests can check that nothing leaks or is released twice. */
static struct { Texture *t; int refs; } stub_tex[32];
int stub_bad_releases;

static int *stub_ref_slot(Texture *t) {
    for (int i = 0; i < 32; i++)
        if (stub_tex[i].t == t) return &stub_tex[i].refs;
    for (int i = 0; i < 32; i++)
        if (!stub_tex[i].t) {
            stub_tex[i].t = t;
            return &stub_tex[i].refs;
        }
    return NULL;
}

int stub_refs(Texture *t) {
    int *r = t ? stub_ref_slot(t) : NULL;
    return r ? *r : 0;
}

void vkr_texture_retain(Texture *t) {
    int *r = t ? stub_ref_slot(t) : NULL;
    if (r) (*r)++;
}

/* The pixels every texture keeps (save files, a player's request); NULL = none kept. */
const uint8_t *stub_tex_pixels;
int stub_tex_w, stub_tex_h;
const uint8_t *vkr_texture_pixels(const Texture *t) { return t ? stub_tex_pixels : NULL; }
uint8_t *vkr_texture_take_pixels(Texture *t) {
    (void)t;
    return NULL; /* the tests own stub_tex_pixels */
}
/* The WebP copies of textures (texenc.c). */
static struct { Texture *t; uint8_t *p; size_t len; int kind, w, h; } stub_blobs[8];
int stub_blob_sets;
void vkr_texture_set_blob(Texture *t, uint8_t *blob, size_t len, int kind, int w, int h) {
    int i = stub_blob_sets++ % 8;
    free(stub_blobs[i].p);
    stub_blobs[i].t = t, stub_blobs[i].p = blob, stub_blobs[i].len = len;
    stub_blobs[i].kind = kind, stub_blobs[i].w = w, stub_blobs[i].h = h;
}
const uint8_t *vkr_texture_blob(const Texture *t, size_t *len, int *kind, int *w, int *h) {
    for (int i = 0; i < 8; i++)
        if (t && stub_blobs[i].t == t) {
            *len = stub_blobs[i].len, *kind = stub_blobs[i].kind, *w = stub_blobs[i].w, *h = stub_blobs[i].h;
            return stub_blobs[i].p;
        }
    return NULL;
}
void stub_blobs_clear(void) {
    for (int i = 0; i < 8; i++) {
        free(stub_blobs[i].p);
        stub_blobs[i].t = NULL, stub_blobs[i].p = NULL;
    }
}
int vkr_texture_width(const Texture *t) { return t ? stub_tex_w : 0; }
int vkr_texture_height(const Texture *t) { return t ? stub_tex_h : 0; }

void vkr_texture_release(Texture *t) {
    int *r = t ? stub_ref_slot(t) : NULL;
    if (!r) return;
    if (--*r < 0) stub_bad_releases++;
}

/* Textures the code under test creates (HUD icons): distinct fake pointers with one reference each. */
static char stub_created[8];
static int stub_ncreated;
Texture *vkr_texture_create(int w, int h, const uint8_t *pixels, bool alpha_only) {
    (void)w;
    (void)h;
    (void)pixels;
    (void)alpha_only;
    Texture *t = (Texture *)&stub_created[stub_ncreated++ % 8];
    vkr_texture_retain(t);
    return t;
}

void gfx_grid_offset(int dx, int dy) {
    (void)dx;
    (void)dy;
}
void gfx_out_of_bounds_correction(void) {}
void gfx_set_background_texture(Texture *t) {
    vkr_texture_retain(t);
    vkr_texture_release(stub_background);
    stub_background = t;
}
void gfx_toggle_grid_orientation(void) { gh->isFlat = !gh->isFlat; }

/* Session: the core tests run offline, except where they set stub_client. */
#include "session.h"
bool stub_client;
int stub_sent_ops;
bool stub_joining;
bool session_is_client(void) { return stub_client || stub_joining; }
bool stub_host;
bool session_is_host(void) { return stub_host; }
const char *session_my_name(void) { return "alice"; }
void session_send_op(const Op *op) {
    (void)op;
    stub_sent_ops++;
}

/* the file dialog and the player's request (graphics.c, session.c are not in the core tests) */
int stub_file_requests;
ActionKind stub_file_kind;
void gfx_request_file(ActionKind kind, const HexList *tiles, int size, int maxHealth, int speed, int initiative,
                      int maxStamina, const char *name, const char *party, const int *attr) {
    (void)tiles, (void)size, (void)maxHealth, (void)speed, (void)initiative, (void)maxStamina, (void)name,
        (void)party, (void)attr;
    stub_file_requests++;
    stub_file_kind = kind;
}
/* stub_request_fail: the request is not sent (session.c logged why); stub_requests counts the tries */
int stub_requests, stub_request_max_health, stub_request_attr[ATTR_COUNT], stub_request_pic_w;
bool stub_request_fail;
char stub_request_name[CHAR_NAME_MAX];
Hex stub_request_tile;
bool session_request_character(const Image *pic, Hex tile, int size, int maxHealth, int speed, int initiative,
                               int maxStamina, const char *name, const int attr[ATTR_COUNT]) {
    (void)size, (void)speed, (void)initiative, (void)maxStamina;
    stub_requests++;
    stub_request_pic_w = pic && pic->px ? pic->w : 0;
    stub_request_tile = tile;
    stub_request_max_health = maxHealth;
    snprintf(stub_request_name, sizeof(stub_request_name), "%s", name ? name : "");
    for (int i = 0; i < ATTR_COUNT; i++) stub_request_attr[i] = attr ? attr[i] : 0;
    if (stub_request_fail) console_log("Could not send that to the host");
    return !stub_request_fail;
}
int stub_pending;
int session_pending_count(void) { return stub_pending; }
const char *session_pending_name(int i) { return i < stub_pending ? "Mao" : ""; }
int stub_broadcasts;
void session_broadcast_op(const Op *op) {
    (void)op;
    stub_broadcasts++;
}
typedef struct { float x, y, w, h; Color c; } StubFill;
/* Drawing: the HUD draws through these; the tests check layout and input only. Text is 0.5 em per byte. */
void dr_set_alpha(float a) { (void)a; }
StubFill stub_fill_ring[32]; /* the last 32 dr_fill_rect calls */
int stub_fills;               /* how many there were in all */
void dr_fill_rect(float x, float y, float w, float h, Color c) {
    stub_fill_ring[stub_fills++ % 32] = (StubFill){ x, y, w, h, c };
}
void dr_polygon(const Vec2 *pts, int n, float th, Color c) { (void)pts, (void)n, (void)th, (void)c; }
/* dr_fill_polygon only fills convex polygons: count the calls and the ones that aren't convex (or wind both ways) */
int stub_polys, stub_bad_polys;
void dr_fill_polygon(const Vec2 *pts, int n, Color c) {
    (void)c;
    stub_polys++;
    int sign = 0;
    for (int i = 0; i < n; i++) {
        Vec2 a = pts[i], b = pts[(i + 1) % n], d = pts[(i + 2) % n];
        double cross = (b.x - a.x) * (d.y - b.y) - (b.y - a.y) * (d.x - b.x);
        int sg = cross > 1e-6 ? 1 : cross < -1e-6 ? -1 : 0;
        if (sg && sign && sg != sign) {
            stub_bad_polys++;
            return;
        }
        if (sg) sign = sg;
    }
}
void dr_stroke_oval(float x, float y, float w, float h, float th, Color c) {
    (void)x, (void)y, (void)w, (void)h, (void)th, (void)c;
}
void dr_stroke_rect(float x, float y, float w, float h, float th, Color c) {
    (void)x, (void)y, (void)w, (void)h, (void)th, (void)c;
}
void dr_fill_round_rect(float x, float y, float w, float h, float aw, float ah, Color c) {
    (void)x, (void)y, (void)w, (void)h, (void)aw, (void)ah, (void)c;
}
void dr_fill_oval(float x, float y, float w, float h, Color c) { (void)x, (void)y, (void)w, (void)h, (void)c; }
void dr_stroke_arc(float x, float y, float w, float h, float start, float extent, float th, Color c) {
    (void)x, (void)y, (void)w, (void)h, (void)start, (void)extent, (void)th, (void)c;
}
void dr_line(float x1, float y1, float x2, float y2, float th, Color c) {
    (void)x1, (void)y1, (void)x2, (void)y2, (void)th, (void)c;
}
void dr_image(Texture *t, float x, float y, float w, float h) { (void)t, (void)x, (void)y, (void)w, (void)h; }
int stub_clip_sets;
bool stub_clip_on;
void dr_set_clip(float x, float y, float w, float h) {
    (void)x, (void)y, (void)w, (void)h;
    stub_clip_sets++;
    stub_clip_on = true;
}
void dr_clear_clip(void) { stub_clip_on = false; }
void dr_text(FontStyle style, float size, float x, float y, Color c, const char *text) {
    (void)style, (void)size, (void)x, (void)y, (void)c, (void)text;
}
float dr_text_width(FontStyle style, float size, const char *text) {
    (void)style;
    return 0.5f * size * (float)strlen(text);
}
void dr_font_metrics(FontStyle style, float size, float *ascent, float *descent) {
    (void)style;
    *ascent = 0.8f * size;
    *descent = 0.2f * size;
}
Rect console_panel_rect(void) { return (Rect){ 0, gh->winH, gh->winW, 0 }; }
const Theme *gfx_theme(void) { return &gh->themes[gh->currentTheme]; } /* no fade in tests */

/* input.c: selects e (the range is not needed by the tests) */
void io_select_entity(const Entity *e) {
    da_clear(&gh->selectedEntities);
    da_push(&gh->selectedEntities, e->id);
    gh->hasSelectedEntity = true;
}

/* commands.c's calls into graphics.c, console.c and input.c */
int stub_theme_changes, stub_log_clears, stub_history_clears, stub_gm_toggles;
bool gfx_change_theme(const char *name) {
    for (int i = 0; i < gh->nthemes; i++)
        if (!strcmp(gh->themes[i].name, name)) {
            gh->currentTheme = i;
            stub_theme_changes++;
            return true;
        }
    console_log("Unknown theme: %s", name);
    return false;
}
void console_clear_logs(void) { stub_log_clears++; }
void console_clear_history(void) { stub_history_clears++; }
void io_toggle_game_master(void) { stub_gm_toggles++; }

/* the open question (console.c) and the GM's waiting requests (session.c) for question_ui.c */
const char *stub_question; /* NULL = none */
int stub_answers, stub_answer_yes, stub_waiting;
const char *console_confirm_question(void) { return stub_question; }
void console_answer(bool yes) {
    if (!stub_question) return;
    stub_answers++;
    stub_answer_yes += yes;
    stub_question = NULL;
}
int session_requests_waiting(void) { return stub_waiting; }

/* console_confirm (console.c) for cond_request.c: the question waits for stub_confirm_reply */
char stub_confirm_q[512];
ConfirmFn stub_confirm_fn; /* NULL = no question open */
void *stub_confirm_ctx;
bool stub_confirm_busy;    /* another question is open: console_confirm refuses */
bool console_confirm(const char *question, ConfirmFn fn, void *ctx) {
    if (stub_confirm_busy || stub_confirm_fn) return false;
    snprintf(stub_confirm_q, sizeof(stub_confirm_q), "%s", question);
    stub_confirm_fn = fn;
    stub_confirm_ctx = ctx;
    return true;
}
void stub_confirm_reply(bool yes) {
    ConfirmFn fn = stub_confirm_fn;
    stub_confirm_fn = NULL;
    if (fn) fn(yes, stub_confirm_ctx);
}

void console_toggle_log_view(void) { gh->console.logView = !gh->console.logView; }

/* save.c for the File menu (menu_ui.c) */
bool stub_modified;
char stub_current_file[256];
int stub_saves, stub_save_as, stub_loads, stub_forced_loads;
bool save_is_modified(void) { return stub_modified; }
const char *save_current_file(void) { return stub_current_file; }
void save_command(const char *path) { (void)path; stub_saves++; }
void save_as_command(void) { stub_save_as++; }
void load_command(const char *path, bool force) {
    (void)path;
    stub_loads++;
    stub_forced_loads += force;
}

/* session.c's commands for the Host and Join dialogs (session_ui.c); stub_*_ok: the command succeeds */
bool stub_host_ok = true, stub_join_ok = true, stub_code_ready;
int stub_hosts, stub_joins, stub_leaves;
bool stub_host_direct;
char stub_host_name[32], stub_join_code[320], stub_join_name[32];
void session_cmd_host(const char *name, bool direct) {
    stub_hosts++;
    stub_host_direct = direct;
    snprintf(stub_host_name, sizeof(stub_host_name), "%s", name);
    stub_host = stub_host_ok;
}
void session_cmd_join(const char *code, const char *name) {
    stub_joins++;
    snprintf(stub_join_code, sizeof(stub_join_code), "%s", code);
    snprintf(stub_join_name, sizeof(stub_join_name), "%s", name);
    stub_joining = stub_join_ok;
}
void session_cmd_leave(void) {
    stub_leaves++;
    stub_client = stub_joining = false;
}
bool session_join_code(char *out, size_t cap) {
    if (!stub_host || !stub_code_ready) return false;
    snprintf(out, cap, "toh1-TEST-CODE");
    return true;
}
bool session_ready(int n) { return stub_client || (stub_host && n == 0); }

/* graphics.c's UI size for the Settings dialog */
int stub_ui_steps;
int gfx_ui_scale_steps(void) { return stub_ui_steps; }
void gfx_change_ui_scale(int delta) { stub_ui_steps += delta; }

/* session.c's status for the chip (session_chip.c) */
int stub_player_count, stub_unhosts;
char stub_end_reason[192], stub_host_note[512];
const char *session_end_reason(void) { return stub_end_reason; }
const char *session_host_note(void) { return stub_host_note; }
int session_player_count(void) { return stub_player_count; }
void session_cmd_unhost(void) {
    stub_unhosts++;
    stub_host = false;
}

/* session.c's lists and commands for the Players panel (players_ui.c) */
SessionPlayer stub_players[12];
int stub_nplayers, stub_kicks, stub_bans_made, stub_unbans;
char stub_kicked[32], stub_banned[32], stub_unbanned[32];
char stub_ban_names[4][32];
int stub_nbans;
int session_players(SessionPlayer *out, int max) {
    int n = stub_nplayers < max ? stub_nplayers : max;
    memcpy(out, stub_players, sizeof(SessionPlayer) * (size_t)n);
    return n;
}
int session_ban_count(void) { return stub_nbans; }
bool session_ban(int i, char *name, size_t cap, bool *by_address) {
    if (i < 0 || i >= stub_nbans) return false;
    snprintf(name, cap, "%s", stub_ban_names[i]);
    *by_address = i == 0;
    return true;
}
void session_cmd_kick(const char *name) {
    stub_kicks++;
    snprintf(stub_kicked, sizeof(stub_kicked), "%s", name);
}
void session_cmd_ban(const char *name) {
    stub_bans_made++;
    snprintf(stub_banned, sizeof(stub_banned), "%s", name ? name : "");
}
void session_cmd_unban(const char *name) {
    stub_unbans++;
    snprintf(stub_unbanned, sizeof(stub_unbanned), "%s", name);
}

/* graphics.c's picture dialog for one character (the sheet) */
int stub_icon_requests;
uint32_t stub_icon_for;
void gfx_request_icon(uint32_t id) {
    stub_icon_requests++;
    stub_icon_for = id;
}

/* session.c's claim of one character (the tile menu's Claim) */
uint32_t stub_claimed;
void session_claim(uint32_t id) { stub_claimed = id; }
int stub_wall_pictures;
void gfx_request_wall_picture(void) { stub_wall_pictures++; }
int stub_tool_mode;
void io_select_tool_mode(int mode) { stub_tool_mode = mode; }
int stub_centered;
Hex stub_center_tile;
void gfx_center_on(Hex h) {
    stub_centered++;
    stub_center_tile = h;
}

/* :r (commands.c): in a "session" the host rolls; offline the markers show. */
bool stub_in_session;
char stub_session_roll[64];
int stub_dice_shown = -1; /* the number of dice console_show_dice got; -1 = not called */
bool session_roll(const char *spec) {
    if (!stub_in_session) return false;
    snprintf(stub_session_roll, sizeof(stub_session_roll), "%s", spec);
    return true;
}
void console_show_dice(const int *rolls, int n, int total) {
    (void)rolls, (void)total;
    stub_dice_shown = n;
}

/* tools.c isn't in the core tests: the die button's square, as tools.c places it (above the log button). */
Rect toolbox_dice_rect(const Toolbox *tb, int strip_h) {
    return (Rect){ 1, strip_h - 2 * tb->size + 1, tb->size - 2, tb->size - 2 };
}

/* the measuring and attack tools (tools.c) for presence.c; the tests use none of them */
bool measure_line(Measure *m, Vec2 *a, Vec2 *b) { (void)m; (void)a; (void)b; return false; }
int measure_length(const Measure *m) { (void)m; return 0; }
bool line_get(LineAttack *l, Vec2 *a, Vec2 *b) { (void)l; (void)a; (void)b; return false; }
int line_length(const LineAttack *l) { (void)l; return 0; }
double area_radius(AreaAttack *a) { (void)a; return 0; }
double area_radius_in_tiles(AreaAttack *a) { (void)a; return 0; }
double cone_radius(ConeAttack *c) { (void)c; return 0; }
double cone_radius_in_tiles(ConeAttack *c) { (void)c; return 0; }
double cone_start_angle(ConeAttack *c) { (void)c; return 0; }
