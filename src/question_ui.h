/* The open yes/no question (console_confirm) as a card at the top right with No / Yes buttons: a panel (panel.h)
 * that only shows the console's question and answers it with console_answer. */
#ifndef TOH_QUESTION_UI_H
#define TOH_QUESTION_UI_H

#include <stddef.h>

#define QUESTION_PANEL "question"

/* Once per frame before panel_update: opens the card while a question is open, closes it when there is none. */
void question_ui_update(void);
/* The question without its "(y/n)" ending and the blanks before it. */
void question_text(const char *question, char *out, size_t cap);

#endif
