/* Commands the console and the UI share: one function per action, with the console's checks and log lines, so a
 * button does exactly what the command does. */
#ifndef TOH_COMMANDS_H
#define TOH_COMMANDS_H

void cmd_theme_set(const char *name); /* :t <name>: shows it and remembers it for the next start (settings.h) */
void cmd_theme_list(void);            /* :t */
void cmd_clear(void);                 /* :cl: the log and the command history */
void cmd_debug_toggle(void);          /* :d */
void cmd_hud(int on);                 /* :hud: 1 on, 0 off, -1 toggle (the bottom HUD) */
void cmd_test_mode(int on);           /* :tm: 1 on, 0 off, -1 toggle; GM only */
void cmd_game_master_toggle(void);    /* :gm; GM only */
int cmd_give_selected(const char *player); /* :c owner <player> on the selected characters; how many (0: logged why) */

#endif
