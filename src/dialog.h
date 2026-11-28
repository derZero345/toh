/* Dialogs: a modal panel (panel.h) with a text and one or two buttons. One at a time: a new dialog replaces the
 * open one, which then counts as cancelled. Enter presses the OK button, Esc and the tab's ✕ the cancel button. */
#ifndef TOH_DIALOG_H
#define TOH_DIALOG_H

#include <stdbool.h>

typedef void (*DialogFn)(bool ok, void *ctx);

/* The text with an OK button. */
void dialog_message(const char *title, const char *text);
/* The text with a cancel and an OK button (their labels); fn(true, ctx) for OK, fn(false, ctx) for every other way
 * the dialog closes. fn may be NULL. */
void dialog_confirm(const char *title, const char *text, const char *ok, const char *cancel, DialogFn fn, void *ctx);
bool dialog_is_open(void);

#endif
