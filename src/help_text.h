/* The pages of the Controls help (help_ui.h). Keep them in step with playercontrols.md and gmcontrols.md (see
 * CLAUDE.md): only what is in the game. Each page fits a HUD label: under HUD_LABEL_MAX bytes and at most
 * HUD_MAX_LABEL_LINES lines at HELP_WIDTH. The font has no ☰ glyph: call it "the menu" or "three lines". */
#ifndef TOH_HELP_TEXT_H
#define TOH_HELP_TEXT_H

#define HELP_PAGES 5
#define HELP_WIDTH 520 /* the page label's width at scale 1 */

const char *help_page_name(int i); /* "" outside 0..HELP_PAGES-1 */
const char *help_page_text(int i);

#endif
