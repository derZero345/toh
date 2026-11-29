#ifndef TOH_SESSION_H
#define TOH_SESSION_H

/*
 * Multiplayer sessions: the GM hosts (:host), players join (:join) with a join code.
 * The host's table is authoritative: clients send their ops, the host checks and applies
 * them and broadcasts every applied op to everyone (OP_APPLIED), so all tables stay identical.
 * All of this runs on the main thread; net.c does the networking in the background.
 * Design: docs/superpowers/specs/2026-11-21-multiplayer-design.md, sections 1-3 and 5.
 */

#include "attrs.h"
#include "image.h"
#include "ops.h"

/* The GM is player 0 and always gold; players get the first free palette color. */
#define SESSION_GM_COLOR 0xE0B000u

void session_init(void);     /* after gfx_init: registers the wake-up event */
void session_shutdown(void); /* on quit: ends the session, removes the port mapping */
void session_poll(void);     /* on gh->netEvent: handles everything the network thread delivered */
void session_set_port(uint16_t port); /* --port */

bool        session_is_host(void);
bool        session_is_client(void); /* joining or joined */
const char *session_my_name(void);
/* Host: our join code once players can join (out: JOINCODE_MAX_LEN bytes); false while connecting or not hosting. */
bool session_join_code(char *out, size_t cap);
/* Why the last join or session ended on this side ("" = it didn't, or it was :leave); for the Join dialog. */
const char *session_end_reason(void);
/* Host, direct: the port and router result that the log showed when players could first join ("" = none, e.g.
 * through the relay); lines separated by '\n'. */
const char *session_host_note(void);
/* Players at the table, not counting the GM (a client counts itself). 0 offline. */
int session_player_count(void);
typedef struct {
    char name[PLAYER_NAME_MAX];
    uint32_t color;        /* 0xRRGGBB */
    const char *colorName; /* "gold", "blue", … */
    bool gm, me;
} SessionPlayer;
/* Who is at the table, the GM first, then in joining order; at most max. 0 offline or while joining. */
int session_players(SessionPlayer *out, int max);
/* Host: the bans in the order made. */
int session_ban_count(void);
bool session_ban(int i, char *name, size_t cap, bool *by_address); /* false outside 0..count-1 */
/* @waitnet: host: at least n players joined; client: joined. */
bool        session_ready(int n);
/* Ring color of a character owned by owner: true when a ring is drawn (in a session, owner not empty).
 * mine: we are that owner. Owners who are not at the table are grey. */
bool        session_owner_color(const char *owner, uint32_t *color, bool *mine);

/* Called by ops_submit. */
void session_send_op(const Op *op);      /* client: send to the host */
void session_broadcast_op(const Op *op); /* host: after applying the GM's own op */

void session_table_replaced(void); /* host: after :load, every player gets the new table */
bool session_roll(const char *spec); /* :r in a session: rolled by the host. false = offline */

/* Commands */
void session_cmd_host(const char *name, bool direct); /* direct: no relay, players connect to us */
void session_cmd_unhost(void);
void session_cmd_join(const char *code, const char *name);
void session_cmd_leave(void);
void session_cmd_players(void);
void session_cmd_kick(const char *name);
void session_cmd_ban(const char *name);   /* NULL: list the bans */
void session_cmd_unban(const char *name);
void session_cmd_claim(void);
/* Players: ask the GM for character id (no owner yet), as :claim does for the selected character. */
void session_claim(uint32_t id);

/* The console's yes/no prompt became free: asks the next queued request. */
void session_prompt_free(void);
int session_requests_waiting(void); /* host: requests waiting behind the one asked now (the question card) */
#define SESSION_REQUESTS_MAX 3 /* a player's claims and new characters waiting for the GM, together */

/* Client: asks the GM for a new character of ours with this picture (at most NET_CREATE_MAX_DIM per side).
 * attr: its attributes (NULL = all 0). True = sent; false: not sent, the reason was logged. */
bool session_request_character(const Image *pic, Hex tile, int size, int maxHealth, int speed, int initiative,
                               int maxStamina, const char *name, const int attr[ATTR_COUNT]);
/* Client: our create requests the GM has not answered yet, oldest first; their names ("" = no name). */
int         session_pending_count(void);
const char *session_pending_name(int i);
/* Host: while a new character is being asked about, draws its picture faintly on its tile (only for the GM). */
void session_draw_request_preview(void);

/* Presence (spec section 4). After a frame was drawn the local presence may have changed; session_tick
 * sends it (at most every SESSION_PRESENCE_MS) and, on the host, forwards the players'. It returns the
 * milliseconds until it needs to run again, or -1. session_draw_presence draws the other people's. */
#define SESSION_PRESENCE_MS 50
void session_presence_changed(void);
int  session_tick(void);
void session_draw_presence(void);

#endif
