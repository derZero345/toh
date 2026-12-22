/* Toasts: the newest log lines, shown briefly above the HUD while the log isn't on screen (console.c pushes them,
 * graphics.c draws them). Times are milliseconds (SDL_GetTicks). No drawing and no game state here. */
#ifndef TOH_TOAST_H
#define TOH_TOAST_H

#include <stdbool.h>
#include <stdint.h>

#define TOAST_MAX 4          /* shown at once; a new one pushes out the oldest */
#define TOAST_MS 4000        /* how long one stays */
#define TOAST_FADE_MS 400    /* it fades out during the end of that time */
#define TOAST_TEXT_MAX 256   /* longer messages are cut */

void toast_push(const char *text, uint64_t now);
/* Drops the expired toasts and returns how many are left (oldest first). */
int toast_visible(uint64_t now);
const char *toast_text(int i); /* "" outside 0..count-1 */
float toast_alpha(int i, uint64_t now); /* 1, falling to 0 during the last TOAST_FADE_MS */
/* Milliseconds until a toast starts to fade: nothing changes on screen before that. 0 while one fades, -1 without
 * toasts. */
int toast_next_change(uint64_t now);
void toast_clear(void);
/* The Settings dialog's "Pop-up messages" (settings file: toasts = on|off). Off: toast_push keeps nothing, and
 * the ones shown go. On at start. */
void toast_set_enabled(bool on);
bool toast_enabled(void);

#endif
