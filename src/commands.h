/* Commands the console and the UI share: one function per action, with the console's checks and log lines, so a
 * button does exactly what the command does. */
#ifndef TOH_COMMANDS_H
#define TOH_COMMANDS_H

#include "app.h" /* Hex */

void cmd_theme_set(const char *name); /* :t <name>: shows it and remembers it for the next start (settings.h) */
void cmd_theme_list(void);            /* :t */
void cmd_clear(void);                 /* :cl: the log and the command history */
void cmd_debug_toggle(void);          /* :d */
void cmd_hud(int on);                 /* :hud: 1 on, 0 off, -1 toggle (the bottom HUD) */
void cmd_test_mode(int on);           /* :tm: 1 on, 0 off, -1 toggle; GM only */
void cmd_game_master_toggle(void);    /* :gm; GM only */
int cmd_give_selected(const char *player); /* :c owner <player> on the selected characters; how many (0: logged why) */

/* ---- deleting (the GM; ops refuse it for players) ---- */
int cmd_count(bool characters);               /* characters, or walls (every other entity) */
void cmd_delete_ids(const uint32_t *ids, int n); /* one OP_DELETE */
void cmd_delete_all(bool characters);         /* :c delete / :w delete */
/* The same after "Delete all 12 characters?" / "Delete all 40 walls?" (A1 dialog_confirm). */
void cmd_confirm_delete_all(bool characters);
/* The same after "Delete Mao?" / "Delete the wall on [3|4]?" (A1 dialog_confirm). */
void cmd_confirm_delete_character(uint32_t id);
void cmd_confirm_delete_wall(Hex h);

/* ---- waypoints (create / move / delete: the GM; ops refuse it for players) ---- */
Waypoint *cmd_find_waypoint(const char *name); /* ignores ASCII case; NULL if none */
/* Why name can't be a waypoint's ("Missing waypoint name", "\"wp\" can't be used as a waypoint name", "Waypoint
 * names can be at most 31 characters long"), NULL if it can. */
const char *cmd_waypoint_name_problem(const char *name);
/* tp waypoint create: creates name at tile, or moves the waypoint with that name; logs what it did or why not. */
bool cmd_waypoint_set(const char *name, Hex tile);
bool cmd_waypoint_delete(const char *name); /* tp waypoint delete; logs */

/* ---- initiative (:i …; ops refuse what players may not do) ---- */
void cmd_init_add_all(void);         /* :i: every character not in the order yet, each with a fresh roll; no walls */
void cmd_init_add_selected(void);    /* :i add */
void cmd_init_remove_selected(void); /* :i remove */
void cmd_init_next(void);            /* :i next: names the current turn, so a crossing "next" can't skip one */
void cmd_init_show(void);            /* :i show: the turn markers */
void cmd_init_clear(void);           /* :i clear */
int cmd_init_selected_in(void);      /* how many selected entities are in the order (Remove selected) */

/* ---- dice ---- */
/* :r: rolls spec (dice_parse) and shows it; in a session the host rolls. false = wrong syntax (logged). */
bool cmd_roll(const char *spec);
#define CMD_ROLL_SYNTAX "Wrong dice syntax - use e.g. 2d6 or 1d20+3"

/* ---- the table (the GM) ---- */
void cmd_background_remove(void); /* no background, for everyone */
void cmd_grid_toggle(void);       /* :g: flat / pointy hexes, for everyone (unstable) */

/* ---- levels (levels.h; setting them: the GM, ops refuse it for players) ---- */
void cmd_level_view(int on); /* :lv view: 1 on, 0 off, -1 switch (the L key) */
void cmd_level_tint(int on);   /* :lv tint: 1 on, 0 off, -1 switch (the height tint) */
bool cmd_level_set(int level); /* :lv <n>: the selected tiles get that level; logs what it did or why not */
void cmd_level_report(void);   /* :lv: logs the selected tiles' levels */

/* ---- conditions (conditions.h; on the one selected character: the GM, or a player on their own) ---- */
void cmd_condition_report(void); /* :cd: logs the selected character's conditions */
void cmd_condition_list(void);   /* :cd list: the table, one line each ("hungry: Hungry (a value)") */
/* :cd add (COND_GAIN) / set and remove (COND_SET, remove: value 0). key: the condition's key; target: the name of the
 * character a pointed condition points at, NULL = none. Logs why not and returns false when it can't start. */
bool cmd_condition(int mode, const char *key, int value, const char *target);

#endif
