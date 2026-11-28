# A3 Log and Toasts Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Players and the GM see the game's messages without opening the console: a log button opens the log (with
scrolling) while the keys keep controlling the map, and while the log isn't on screen each new message pops up
briefly above the HUD.

**Architecture:**
- The console gets a **log view**: its log area without the input line. Only a button at the bottom of the toolbox
  strip opens it. `console_panel_rect` covers it, so the HUD, the toolbox and the wheel (which scrolls the log)
  follow without changes.
- A new pure module `src/toast.c` keeps the last few messages with their time; `console_log` pushes each line to it
  while the log isn't visible.
- `graphics.c` draws the toasts in HUD style above the HUD. While toasts are shown, the frame keeps redrawing so
  they fade and expire.

**Tech Stack:** C11, SDL3 (`SDL_GetTicks`), `draw.h`, `textwrap.h`, core tests, e2e scripts.

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (A3). Builds on A1 (`HUD_LINE_HEIGHT`, the
`@`-hooks pattern). Turning the pop-ups off comes with the settings panel (B4).

---

## Behaviour

- **Log button:** the bottom square of the toolbox strip shows three lines (a log icon). A left click opens or
  closes the log view. While it is open the square has the blue outline of a selected tool.
- **Log view:** the last 5 lines of the log on the console's translucent background at the bottom of the window,
  without the input line. The mouse wheel over it scrolls it, as in the console. Keys go to the map. Opening the
  console (`:` / Ctrl + Enter) shows the full console instead; closing it shows the log view again if it was open.
- **Toasts:**
  - Every log line written while the log isn't visible pops up above the HUD, centred over the map.
  - The log isn't visible when neither the log view nor the console with its log is open (Alt + Enter can hide the
    log inside the open console).
  - At most 4 are shown, the newest at the bottom; a fifth pushes out the oldest.
  - Each stays 4 seconds and fades out during its last 0.4 seconds.
  - A long message wraps to 2 lines, at most 460 px wide at the normal UI size; anything longer is cut.
  - Opening the log view or the console clears the toasts (the log shows those lines).

## File structure

| File | Change |
|---|---|
| `src/toast.h`, `src/toast.c` | new: the toast list (pure) |
| `src/app.h` | `Console.logView`, `console_toggle_log_view`, `console_log_visible`; `toolbox_log_rect` |
| `src/console.c` | log view in `console_panel_rect`; `console_log` pushes toasts |
| `src/tools.c` | `toolbox_log_rect` |
| `src/graphics.c` | draws the log view, the log button and the toasts |
| `src/input.c` | the log button |
| `src/main.c` | `@toastfile FILE` |
| `Makefile` | `src/toast.c` in `CORE_SRC`; `tests/e2e_log.sh` in `e2e` |
| `tests/core_test.c` | `test_toasts` |
| `tests/e2e_log.sh` | new |
| `gmcontrols.md`, `playercontrols.md`, `README.md` | the log button, the log view, toasts |

### Task 1: The toast list

**Files:**
- Create: `src/toast.h`, `src/toast.c`
- Modify: `Makefile` (`CORE_SRC`), `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

Add `#include "toast.h"` to `tests/core_test.c`, then:

```c
/* ---- toasts (A3) ---- */

static void test_toasts(void) {
    toast_clear();
    CHECK(toast_visible(0) == 0);
    toast_push("one", 1000);
    toast_push("two", 1100);
    CHECK(toast_visible(1100) == 2 && !strcmp(toast_text(0), "one") && !strcmp(toast_text(1), "two"));
    CHECK(near(toast_alpha(0, 1000), 1, 0.001f));
    /* fades during the last TOAST_FADE_MS, then is gone */
    CHECK(near(toast_alpha(0, 1000 + TOAST_MS - TOAST_FADE_MS / 2), 0.5f, 0.01f));
    CHECK(toast_visible(1000 + TOAST_MS) == 1 && !strcmp(toast_text(0), "two"));
    /* at most TOAST_MAX: the oldest goes */
    toast_clear();
    char t[8];
    for (int i = 0; i < TOAST_MAX + 1; i++) {
        snprintf(t, sizeof(t), "m%d", i);
        toast_push(t, 5000);
    }
    CHECK(toast_visible(5000) == TOAST_MAX && !strcmp(toast_text(0), "m1"));
    CHECK(!strcmp(toast_text(TOAST_MAX - 1), "m4") && toast_text(TOAST_MAX)[0] == '\0');
    /* long texts are cut */
    char longer[TOAST_TEXT_MAX + 50];
    memset(longer, 'x', sizeof(longer) - 1);
    longer[sizeof(longer) - 1] = '\0';
    toast_push(longer, 5000);
    CHECK(strlen(toast_text(TOAST_MAX - 1)) == TOAST_TEXT_MAX - 1);
    /* the time running backwards (a new start of the clock) doesn't keep a toast forever */
    CHECK(toast_visible(10) == TOAST_MAX);
    toast_clear();
}
```

Call `test_toasts();` from `main`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: toast.h: No such file or directory`.

- [ ] **Step 3: Write `src/toast.h`**

```c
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
void toast_clear(void);

#endif
```

- [ ] **Step 4: Write `src/toast.c`**

```c
/* The toast list (see toast.h). */
#include "toast.h"

#include <stdio.h>
#include <string.h>

static struct {
    char text[TOAST_TEXT_MAX];
    uint64_t at;
} toasts[TOAST_MAX];
static int count;

void toast_push(const char *text, uint64_t now) {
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
```

Add `src/toast.c` to `CORE_SRC` in the `Makefile`.

- [ ] **Step 5: Run the tests**

Run: `make test`
Expected: PASS.

- [ ] **Step 6: Commit**

```bash
git add src/toast.h src/toast.c Makefile tests/core_test.c
git commit -m "Toasts: the newest messages with their time, fading out"
```

### Task 2: Log view, toasts from the log, log button

**Files:**
- Modify: `src/app.h`, `src/console.c`, `src/tools.c`, `src/graphics.c`, `src/input.c`, `src/main.c`
- Test: `tests/e2e_log.sh` (new), `Makefile`

- [ ] **Step 1: Write the failing e2e test**

Create `tests/e2e_log.sh` (and `chmod +x` it):

```bash
#!/usr/bin/env bash
# End-to-end check of the messages without the console: log lines pop up as toasts while the log is hidden, the
# log button at the bottom of the toolbox opens the log view (no more toasts then), and the console shows none.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_log.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
run() { timeout 60 ./toh --size 400x300 "$@" --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"; }

# 1. a line logged with the console closed is a toast
run --exec ":t dark" --exec ":t nope" --exec "@wait 2" --exec "@toastfile $out/1.txt"
grep -q "nope" "$out/1.txt" || fail "no toast for the log line: $(cat "$out/1.txt")"

# 2. the log button (the bottom square of the 32 px toolbox: 1..31 x 269..299) opens the log view: no toasts
run --exec "@click 16 284" --exec "@wait 2" --exec ":t nope" --exec "@wait 2" --exec "@toastfile $out/2.txt" \
    --exec "@shot $out/2.png"
[ ! -s "$out/2.txt" ] || fail "toasts while the log view is open: $(cat "$out/2.txt")"

# 3. a second click closes it again
run --exec "@click 16 284" --exec "@wait 2" --exec "@click 16 284" --exec "@wait 2" --exec ":t nope" \
    --exec "@wait 2" --exec "@toastfile $out/3.txt"
grep -q "nope" "$out/3.txt" || fail "no toast after closing the log view"

# 4. the open console (with its log) shows no toasts
run --exec "@key ctrl+return" --exec "@wait 2" --exec ":t nope" --exec "@wait 2" --exec "@toastfile $out/4.txt"
[ ! -s "$out/4.txt" ] || fail "toasts while the console is open"

echo "e2e log: OK"
```

Add `./tests/e2e_log.sh` to the `e2e` target in the `Makefile` (after `./tests/e2e_settings.sh`).

- [ ] **Step 2: Run it to make sure it fails**

Run: `make && ./tests/e2e_log.sh`
Expected: FAIL, because `@toastfile` is unknown (`Unknown script action` in the log, no file written).

- [ ] **Step 3: Console: log view and toasts**

`src/app.h`:
- in `Console`, after `bool showLog;`, add
  `bool logView; /* the log without the input line while the console is closed (the toolbox's log button) */`;
- after `void console_toggle_log(void);` add:

```c
void console_toggle_log_view(void); /* the toolbox's log button */
bool console_log_visible(void);     /* the log is on screen: the log view, or the console with its log */
```

- in the toolbox section after `void toolbox_change_size(Toolbox *tb, int delta);` add:

```c
/* The log button: the bottom square of the toolbox strip, which is strip_h high. */
Rect toolbox_log_rect(const Toolbox *tb, int strip_h);
```

`src/console.c`: add `#include "toast.h"`, then:
- in `console_log`, after `C->logScroll = 0;`: `if (!console_log_visible()) toast_push(buf, SDL_GetTicks());`;
- add after `console_toggle_log`:

```c
bool console_log_visible(void) { return (C->active && C->showLog) || (!C->active && C->logView); }

void console_toggle_log_view(void) {
    C->logView = !C->logView;
    if (C->logView) toast_clear(); /* the log shows those lines now */
}
```

- `console_panel_rect` becomes:

```c
Rect console_panel_rect(void) {
    if (C->active) {
        int h = console_panel_height();
        return (Rect){ 0, gh->winH - h, gh->winW, h };
    }
    if (C->logView) { /* the log lines only */
        int h = 1 + C->fontSize * 8 / 5 * CONSOLE_LOG_LINES;
        return (Rect){ 0, gh->winH - h, gh->winW, h };
    }
    return (Rect){ 0, gh->winH, gh->winW, 0 };
}
```

`src/graphics.c`: add `#include "toast.h"`. `gfx_set_console_visibility` goes through `gfx_toggle_console`, so one
change covers both:

```c
void gfx_toggle_console(void) {
    gh->console.active = !gh->console.active;
    gh->console.swallowText = false;
    if (gh->console.active) toast_clear(); /* the console's log shows those lines */
}
```

- [ ] **Step 4: Draw the log view and the log button**

`src/tools.c`, after `toolbox_change_size`:

```c
Rect toolbox_log_rect(const Toolbox *tb, int strip_h) {
    return (Rect){ 1, strip_h - tb->size + 1, tb->size - 2, tb->size - 2 };
}
```

`src/graphics.c`, `draw_console`: replace the first lines

```c
    Console *con = &gh->console;
    if (!con->active) return;
```

with

```c
    Console *con = &gh->console;
    if (!con->active && !con->logView) return;
```

and right after `dr_font_metrics(FONT_PLAIN, fs, &ascent, &descent);` insert:

```c
    if (!con->active) { /* the log view: the log without the input line */
        dr_fill_rect(r.x, r.y, r.w, r.h, color_alpha(t->primary, 220));
        float line_h = ((float)r.h - 10) / CONSOLE_LOG_LINES;
        dr_set_clip(r.x + 5, r.y, r.w - 10, r.h);
        draw_log(con, r.x + 5, r.y + 5, r.w - 10, line_h, t->secondary);
        dr_clear_clip();
        draw_border(r.x, r.y, r.w, r.h, t->secondary);
        return;
    }
```

In `draw_toolbox`, before `dr_clear_clip();`:

```c
    /* the log button at the bottom: three lines like text */
    Rect lr = toolbox_log_rect(tb, (int)h);
    Color ink = t->primary;
    for (int i = 0; i < 3; i++) {
        float ly = lr.y + lr.h * (0.3f + 0.2f * (float)i), lx = lr.x + lr.w * 0.2f;
        dr_line(lx, ly, lx + lr.w * (i == 2 ? 0.4f : 0.6f), ly, fmaxf(1.5f, lr.h / 14.0f), ink);
    }
    if (gh->console.logView) dr_stroke_rect(lr.x, lr.y, lr.w, lr.h, 2, COLOR_BLUE);
```

The strip is filled with `t->secondary`, so the lines use `t->primary` to stand out.

- [ ] **Step 5: The log button in `src/input.c`**

Add above `lmb_pressed`:

```c
/* A press on the toolbox's log button opens or closes the log view; true = it hit it. */
static bool log_button_pressed(void) {
    int strip_h = gh->winH - console_panel_rect().h;
    if (!rect_contains(toolbox_log_rect(&gh->toolbox, strip_h), gh->mousePos)) return false;
    console_toggle_log_view();
    return true;
}
```

In `io_handle_event`, left button down: after the panel line (A1) and before `radial_game_mouse_down`, add
`if (log_button_pressed()) break;`.

- [ ] **Step 6: Draw the toasts**

`src/graphics.c`, after `draw_test_mode`:

```c
/* ---- toasts (toast.h): the newest log lines above the HUD while the log is hidden -------------------------- */

static bool toasts_shown; /* in the previous frame: keep redrawing so they fade */

static void draw_toasts(void) {
    Uint64 now = SDL_GetTicks();
    int n = console_log_visible() ? 0 : toast_visible(now);
    toasts_shown = n > 0;
    if (n == 0) return;
    float s = gh->console.fontSize > 0 ? (float)gh->console.fontSize / 16.0f : 1;
    float fs = HUD_THEME.font * s, pad = HUD_THEME.tipPad * s, gap = 6 * s, lh = fs * HUD_LINE_HEIGHT;
    float maxw = 460 * s, ascent, descent;
    dr_font_metrics(FONT_PLAIN, fs, &ascent, &descent);
    HudRect hud;
    float bottom = (float)console_panel_rect().y;
    if (hud_part_rect("tab", &hud) || hud_part_rect("panel", &hud)) bottom = hud.y; /* the tab is above the panel */
    float left = (float)gh->toolbox.size, y = bottom - gap;
    for (int i = n - 1; i >= 0; i--) { /* the newest at the bottom */
        const char *text = toast_text(i);
        TextSpan sp[2];
        int lines = text_wrap(FONT_PLAIN, fs, text, maxw - 2 * pad, sp, 2);
        if (lines > 2) lines = 2;
        float w = 0;
        char line[2][TOAST_TEXT_MAX];
        for (int k = 0; k < lines; k++) {
            snprintf(line[k], sizeof(line[k]), "%.*s", sp[k].len, text + sp[k].start);
            float lw = dr_text_width(FONT_PLAIN, fs, line[k]);
            if (lw > w) w = lw;
        }
        w += 2 * pad;
        float h = (float)lines * lh + 2 * pad, x = left + ((float)gh->winW - left - w) / 2;
        y -= h;
        if (y < 0) break;
        dr_set_alpha(toast_alpha(i, now));
        hud_draw_panel((HudRect){ x, y, w, h }, s * 0.6f);
        for (int k = 0; k < lines; k++)
            dr_text(FONT_PLAIN, fs, x + pad, y + pad + (float)k * lh + (lh + ascent - descent) / 2, HUD_THEME.text,
                    line[k]);
        dr_set_alpha(1);
        y -= gap;
    }
}
```

In `gfx_draw_frame`, call `draw_toasts();` after `draw_test_mode();`, and change the return to
`return bars_moving || theme_fading || radial_moving || toasts_shown;`.

`hud_part_rect` works on the main surface here: `gfx_draw_frame` draws the HUD before and the panels after, and
both leave the main surface selected. `hud_draw_panel` is declared in `hud.h`. If `graphics.c` doesn't include it yet,
`hud_game.h` brings it in.

- [ ] **Step 7: `@toastfile`**

`src/main.c`: add `#include "toast.h"`. In `run_script_line`, next to `logfile`:

```c
    } else if (!strcmp(cmd, "toastfile")) { /* the toasts on screen now, one per line */
        FILE *f = fopen(arg, "w");
        if (f) {
            int n = console_log_visible() ? 0 : toast_visible(SDL_GetTicks());
            for (int i = 0; i < n; i++) fprintf(f, "%s\n", toast_text(i));
            fclose(f);
        } else {
            fprintf(stderr, "@toastfile: cannot write \"%s\"\n", arg);
        }
```

Add to the usage comment: ` *   @toastfile FILE  write the toasts on screen (one per line) to FILE`.

- [ ] **Step 8: Run the tests**

Run: `make && make test && ./tests/e2e_log.sh && make e2e`
Expected: `e2e log: OK`; every other e2e script still passes. If a script's screenshot check now sees a toast,
widen that check's wait or crop. Toasts only cover a strip above the HUD.

- [ ] **Step 9: Update the guides (below), then commit everything together**

CLAUDE.md: a feature goes into the guides in the commit that implements it. Make the edits of "Guide edits" below,
then:

```bash
git add src/app.h src/console.c src/tools.c src/graphics.c src/input.c src/main.c Makefile tests/e2e_log.sh \
        gmcontrols.md playercontrols.md README.md
git commit -m "Log view and toasts: messages without the console"
```

### Guide edits (part of Task 2's commit)

**Files:**
- Modify: `gmcontrols.md`, `playercontrols.md`, `README.md`

- [ ] **Step 1: `gmcontrols.md`**

In section 1 (The console), after the table, add:

```markdown
**Without the console.** The bottom square of the toolbox (three lines) opens the **log view**: the last five log
lines at the bottom of the window, without the input line. The mouse wheel over it scrolls the log; the keys keep
controlling the map. Click the square again to close it (it has a blue outline while open). Opening the console
shows the console instead.

While the log isn't on screen (log view closed, console closed or its log hidden with Alt + Enter), every new log
line pops up for 4 seconds above the HUD. At most four are shown, the newest at the bottom. A long one wraps to two
lines and is cut after that. Opening the log view or the console clears them.
```

In section 16 (Display and comfort), add a row to the table:
`| Log button (bottom of the toolbox) | Open / close the log view (see section 1) |`.

- [ ] **Step 2: `playercontrols.md`**

Read its section order (most to least important). Add, in the section with the log and console keys (the one with
Alt + Enter), a first row:
`| Log button (bottom square of the toolbox) | Show / hide the last messages; new messages also pop up above the HUD for a few seconds |`.

- [ ] **Step 3: `README.md`**

In the Controls table add, after the Ctrl + Enter / Alt + Enter row:
`| Log button (bottom of the toolbox) | log view: the last messages without the console; while the log is hidden, new messages pop up above the HUD |`.

Test mode: no new requirement.
