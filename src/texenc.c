/* Background WebP encoding of textures (see texenc.h). */
#include "texenc.h"

#include "app.h"
#include "savefmt.h"

#include <pthread.h>

/* The main thread owns the list. A job's thread only reads its pixels, which the texture keeps while the job holds
 * its reference, and writes ok, blob and (under the lock) done. */
typedef struct {
    Texture *t;
    const uint8_t *px;
    int w, h, kind;
    pthread_t thread;
    bool ok, done;
    SaveBlob blob;
} Job;

static DA(Job *) jobs;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static void (*on_done)(void); /* under the lock */

static void *encode(void *arg) {
    Job *j = arg;
    j->ok = savefmt_encode_image(j->px, j->w, j->h, (uint8_t)j->kind, &j->blob);
    pthread_mutex_lock(&lock);
    j->done = true;
    if (on_done) on_done();
    pthread_mutex_unlock(&lock);
    return NULL;
}

static bool is_done(const Job *j) {
    pthread_mutex_lock(&lock);
    bool done = j->done;
    pthread_mutex_unlock(&lock);
    return done;
}

static int find(const Texture *t) {
    for (int i = 0; i < jobs.count; i++)
        if (jobs.items[i]->t == t) return i;
    return -1;
}

/* Waits for job i if it still runs, gives its result to the texture and removes it. */
static void collect(int i) {
    Job *j = jobs.items[i];
    pthread_join(j->thread, NULL);
    da_remove_at(&jobs, i);
    if (j->ok) { /* otherwise the texture keeps its pixels: saving tries again and reports the error */
        if (j->blob.w != j->w || j->blob.h != j->h)
            console_log("An image was scaled down to %dx%d to fit the save format", j->blob.w, j->blob.h);
        vkr_texture_set_blob(j->t, j->blob.webp, j->blob.len, j->kind, j->blob.w, j->blob.h);
    }
    vkr_texture_release(j->t);
    free(j);
}

void texenc_init(void (*notify)(void)) {
    pthread_mutex_lock(&lock);
    on_done = notify;
    pthread_mutex_unlock(&lock);
}

void texenc_start(Texture *t, int kind) {
    size_t len;
    int k, w, h;
    if (!t || find(t) >= 0 || vkr_texture_blob(t, &len, &k, &w, &h) || !vkr_texture_pixels(t)) return;
    Job *j = calloc(1, sizeof(*j));
    if (!j) abort();
    j->t = t;
    j->px = vkr_texture_pixels(t);
    j->w = vkr_texture_width(t);
    j->h = vkr_texture_height(t);
    j->kind = kind;
    if (pthread_create(&j->thread, NULL, encode, j) != 0) { /* saving encodes it then */
        free(j);
        return;
    }
    vkr_texture_retain(t);
    da_push(&jobs, j);
}

bool texenc_busy(const Texture *t) { return find(t) >= 0; }

void texenc_collect(void) {
    for (int i = jobs.count - 1; i >= 0; i--)
        if (is_done(jobs.items[i])) collect(i);
}

void texenc_finish(Texture *t) {
    int i = find(t);
    if (i >= 0) collect(i);
}

void texenc_shutdown(void) {
    texenc_init(NULL);
    texenc_collect();
    for (int i = 0; i < jobs.count; i++) {
        Job *j = jobs.items[i];
        pthread_detach(j->thread);
        /* the thread still reads the pixels and writes to j: both are left to the end of the process */
        vkr_texture_take_pixels(j->t);
        vkr_texture_release(j->t);
    }
    da_free(&jobs);
}
