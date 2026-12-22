/* The toast list (see toast.h). */
#include "toast.h"

#include <stdio.h>
#include <string.h>

static struct {
    char text[TOAST_TEXT_MAX];
    uint64_t at;
} toasts[TOAST_MAX];
static int count;
static bool enabled = true;

void toast_set_enabled(bool on) {
    enabled = on;
    if (!on) count = 0;
}

bool toast_enabled(void) { return enabled; }

void toast_push(const char *text, uint64_t now) {
    if (!enabled) return;
    if (count == TOAST_MAX) {
        memmove(&toasts[0], &toasts[1], sizeof(toasts[0]) * (TOAST_MAX - 1));
        count--;
    }
    snprintf(toasts[count].text, sizeof(toasts[count].text), "%s", text ? text : "");
    toasts[count].at = now;
    count++;
}

static bool expired(int i, uint64_t now) { return now >= toasts[i].at && now - toasts[i].at >= TOAST_MS; }

int toast_visible(uint64_t now) {
    int keep = 0;
    for (int i = 0; i < count; i++)
        if (!expired(i, now)) toasts[keep++] = toasts[i];
    count = keep;
    return count;
}

const char *toast_text(int i) { return i >= 0 && i < count ? toasts[i].text : ""; }

float toast_alpha(int i, uint64_t now) {
    if (i < 0 || i >= count || now < toasts[i].at) return 1;
    uint64_t age = now - toasts[i].at;
    if (age >= TOAST_MS) return 0;
    uint64_t left = TOAST_MS - age;
    return left >= TOAST_FADE_MS ? 1 : (float)left / (float)TOAST_FADE_MS;
}

void toast_clear(void) { count = 0; }

int toast_next_change(uint64_t now) {
    int next = -1;
    for (int i = 0; i < count; i++) {
        if (expired(i, now)) continue;
        uint64_t fade = toasts[i].at + TOAST_MS - TOAST_FADE_MS;
        int left = fade > now ? (int)(fade - now) : 0;
        if (next < 0 || left < next) next = left;
    }
    return next;
}
