/* The ☰ menu: the top square of the toolbox opens a popup (panel.h) with a button per group; a group opens its
 * entries beside it, and choosing one closes both and runs it.
 *
 * How to add an entry: add a MenuItem to a group's array in menu_ui.c (a key "menu.<group>.<entry>", a label or a
 * label function, the function it runs, and optionally a why_not check that greys it out with the reason). Add a
 * group: a new array and a line in GROUPS; shown() hides it from some users. */
#ifndef TOH_MENU_UI_H
#define TOH_MENU_UI_H

#include <stdbool.h>
#include <stddef.h>

#define MENU_PANEL "menu"
#define MENU_SUB_PANEL "menu.sub"

/* The ☰ button: opens the menu with its top left corner at x, y, or closes it when it is open. */
void menu_ui_toggle(float x, float y);
bool menu_ui_is_open(void);
void menu_ui_close(void);
void menu_file_label(char *out, size_t cap); /* the File group's first line: the file and "· unsaved changes" */
void menu_ui_item_label(const char *key, char *out, size_t cap); /* tests: an item's label */

#endif
