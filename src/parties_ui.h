/* The Parties panel (☰ → View → Parties…): what :party lists, 5 parties per page. */
#ifndef TOH_PARTIES_UI_H
#define TOH_PARTIES_UI_H

#include <stdbool.h>
#include <stddef.h>

#define PARTIES_PANEL "parties"
#define PARTIES_PAGE 5
#define PARTIES_LINE_MAX 1100

void parties_ui_open(void);
int parties_ui_page(void); /* 0-based */
/* Line i (0..PARTIES_PAGE-1) of the current page: "Heroes: Mao (anna), …"; line 0 says "No parties" when there is
 * nothing to list; "" past the end. */
void parties_ui_line(int i, char *out, size_t cap);

#endif
