#ifndef TOH_TEXENC_H
#define TOH_TEXENC_H

/*
 * Encodes textures as WebP on background threads, so that saving and hosting don't freeze the window. A finished
 * encoding becomes the texture's blob (vkr_texture_set_blob, which also frees its pixels) when the main thread
 * collects it. Everything here is called on the main thread; only `notify` runs on another one.
 */
#include "vk_renderer.h"

/* notify (may be NULL): called on a background thread when an encoding is done; then call texenc_collect. */
void texenc_init(void (*notify)(void));
/* Encodes t (kind: SAVE_IMG_*) unless it has a blob, keeps no pixels or is being encoded already. Holds a reference. */
void texenc_start(Texture *t, int kind);
bool texenc_busy(const Texture *t); /* still being encoded, or done but not collected */
void texenc_collect(void);          /* hands finished encodings to their textures */
void texenc_finish(Texture *t);     /* waits for t's encoding, if there is one, and collects it */
/* At the end of the program: doesn't wait; encodings still running are given up. */
void texenc_shutdown(void);

#endif
