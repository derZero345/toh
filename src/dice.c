/* Dice in "NdM" notation (calc/Dice), plus an optional +K / -K modifier. */
#include "app.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse_int(const char **s, int *out) {
    const char *p = *s;
    if (!isdigit((unsigned char)*p)) return false;
    long v = 0;
    while (isdigit((unsigned char)*p)) {
        v = v * 10 + (*p - '0');
        if (v > 100000) return false;
        p++;
    }
    *out = (int)v;
    *s = p;
    return true;
}

bool dice_parse(const char *spec, int *num, int *sides, int *modifier) {
    const char *p = spec;
    *modifier = 0;
    if (!parse_int(&p, num)) return false;
    if (*p != 'd' && *p != 'D') return false;
    p++;
    if (!parse_int(&p, sides)) return false;
    if (*p == '+' || *p == '-') {
        int sign = (*p == '-') ? -1 : 1;
        p++;
        if (!parse_int(&p, modifier)) return false;
        *modifier *= sign;
    }
    return *p == '\0' && *sides > 0 && *num <= 1000;
}

int dice_roll(int num, int sides, int modifier, int *rolls) {
    int sum = 0;
    for (int i = 0; i < num; i++) {
        rolls[i] = (int)(rand_unit() * sides) + 1;
        sum += rolls[i];
    }
    return sum + modifier;
}

void dice_format(char *out, size_t cap, const char *who, const char *spec, const int *rolls, int n, int mod,
                 int total) {
    int len = snprintf(out, cap, "%s rolled %s: ", who, spec);
    if (n <= DICE_LIST_MAX) {
        for (int i = 0; i < n && len < (int)cap; i++)
            len += snprintf(out + len, cap - (size_t)len, "%s%d", i ? " + " : "", rolls[i]);
        if (mod && len < (int)cap)
            len += snprintf(out + len, cap - (size_t)len, " %c %d", mod > 0 ? '+' : '-', abs(mod));
        if (len < (int)cap) snprintf(out + len, cap - (size_t)len, " = %d", total);
    } else if (len < (int)cap) {
        snprintf(out + len, cap - (size_t)len, "%d", total);
    }
}

static char history[DICE_HISTORY_MAX][256];
static int history_n;

void dice_history_add(const char *line) {
    memmove(history[1], history[0], sizeof(history[0]) * (DICE_HISTORY_MAX - 1));
    snprintf(history[0], sizeof(history[0]), "%s", line);
    if (history_n < DICE_HISTORY_MAX) history_n++;
}

int dice_history_count(void) { return history_n; }

const char *dice_history_get(int i) { return i >= 0 && i < history_n ? history[i] : NULL; }

void dice_history_clear(void) { history_n = 0; }
