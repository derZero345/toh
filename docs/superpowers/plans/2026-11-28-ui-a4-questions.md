# A4 Questions as Cards Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Every yes/no question the game asks shows up as a card with **No** / **Yes** buttons in the top right
corner. Examples: a player's claim, a player's new character, creating characters on several tiles. The console no
longer pops open for them. Typing `y` / `n` in the console still works, and the Y / N keys answer too.

**Architecture:**
- The console stays the single owner of the open question (`console_confirm`); the card is just a view of it.
- `console.c` gets `console_confirm_question()` and `console_answer(yes)`; the typed answer goes through the same
  function.
- A game-side module `src/question_ui.c` opens the card (a non-modal A1 panel) while a question is open, closes it
  when there's none, and calls `console_answer` for its buttons.
- `session.c` tells it how many more requests wait.

**Tech Stack:** C11, A1 panels, core tests, e2e (`tests/e2e_net.sh`).

Roadmap: `docs/superpowers/specs/2026-11-28-console-free-ui-roadmap.md` (A4). Needs A1 (panels, wrapped labels).

---

## Behaviour

- **The card:**
  - Titled **Question**, at the top right of the window.
  - Shows the question without its "(y/n)" ending, e.g. "Bob wants to claim Mao. Allow?" or "Bob: new character
    Mao [2|7] size 1 HP 15 speed 5 init 0 STR 1 AGI 2 COG 0 SPI 0. Allow?". It wraps over up to 4 lines.
  - **No** (red) and **Yes** (green). The GM's requests show `+2 more waiting` left of the buttons when more wait.
  - It has no ✕: a question must be answered. It doesn't block the map.
- **Keys:** with the console closed and no text field focused, **Y** answers yes and **N** answers no.
- **The console:**
  - It no longer opens by itself for a question. The question is still in its input line, so opening it and
    typing `y` / `n` works as before. Enter alone is still yes.
  - Answering in either place closes the card. The next waiting request appears right away.
- **Creating characters on several tiles** (`:c` with several tiles selected) now asks
  "Create 3 characters, one on each selected tile? (y/n)".

## File structure

| File | Change |
|---|---|
| `src/app.h` | `console_confirm_question`, `console_answer` |
| `src/console.c` | both, used by the typed answer too |
| `src/session.h`, `src/session.c` | `session_requests_waiting`; the console no longer opens |
| `src/graphics.c` | the multi-tile question's text; the console no longer opens; `question_ui_update` before the panels |
| `src/question_ui.h`, `src/question_ui.c` | new: the card |
| `src/input.c` | Y / N keys |
| `Makefile` | `src/question_ui.c` in `CORE_SRC` |
| `tests/core_stubs.c` | `console_confirm_question`, `console_answer`, `session_requests_waiting` |
| `tests/core_test.c` | `test_question_card` |
| `tests/e2e_net.sh` | the GM answers a claim on the card |
| `gmcontrols.md`, `README.md` | questions as cards |

### Task 1: The console's question as functions

**Files:**
- Modify: `src/app.h`, `src/console.c`

- [ ] **Step 1: Declare them in `src/app.h`**

After `bool console_confirm_busy(void);`:

```c
/* The open question as it was asked (with its "(y/n)"), or NULL. */
const char *console_confirm_question(void);
/* Answers the open question (the card's buttons, Y / N, a typed y / n); nothing without one. */
void console_answer(bool yes);
```

- [ ] **Step 2: Implement them in `src/console.c`**

After `console_confirm`:

```c
const char *console_confirm_question(void) { return C->confirm ? confirm_question : NULL; }

void console_answer(bool yes) {
    if (!C->confirm) return;
    C->confirm = false;
    size_t q = strlen(confirm_question);
    if (strncmp(C->text, confirm_question, q) == 0) console_set_text(""); /* the input line still asks it */
    ConfirmFn fn = confirm_fn;
    confirm_fn = NULL;
    if (fn) fn(yes, confirm_ctx);
    if (!C->confirm) session_prompt_free(); /* the next request, if one waits */
}
```

In `console_command`, the `if (C->confirm) { … }` block becomes:

```c
    if (C->confirm) {
        /* Y/N answer to a confirmation prompt */
        Answer ans = confirm_answer(confirm_question, input);
        if (ans == ANSWER_UNCLEAR) {
            console_log("Please answer y or n");
            console_set_text(confirm_question);
            return;
        }
        console_answer(ans == ANSWER_YES);
        return;
    }
```

- [ ] **Step 3: Build and run the tests**

Run: `make && make test && ./tests/e2e_net.sh`
Expected: PASS. The typed `y` in `e2e_net.sh` still answers.

- [ ] **Step 4: Commit**

```bash
git add src/app.h src/console.c
git commit -m "Console: the open question and its answer as functions"
```

### Task 2: The card

**Files:**
- Create: `src/question_ui.h`, `src/question_ui.c`
- Modify: `src/session.h`, `src/session.c`, `Makefile`, `tests/core_stubs.c`, `tests/core_test.c`

- [ ] **Step 1: Write the failing test**

`tests/core_stubs.c`, at the end:

```c
/* the open question (console.c) and the GM's waiting requests (session.c) for question_ui.c */
const char *stub_question; /* NULL = none */
int stub_answers, stub_answer_yes, stub_waiting;
const char *console_confirm_question(void) { return stub_question; }
void console_answer(bool yes) {
    if (!stub_question) return;
    stub_answers++;
    stub_answer_yes += yes;
    stub_question = NULL;
}
int session_requests_waiting(void) { return stub_waiting; }
```

`tests/core_test.c`: add `#include "question_ui.h"` and
`extern const char *stub_question; extern int stub_answers, stub_answer_yes, stub_waiting;`, then:

```c
/* ---- questions as cards (A4) ---- */

static void test_question_card(void) {
    char t[HUD_LABEL_MAX];
    question_text("Bob wants to claim Mao. Allow? (y/n)", t, sizeof(t));
    CHECK(!strcmp(t, "Bob wants to claim Mao. Allow?"));
    question_text("Create 2 characters? (Y/N)  ", t, sizeof(t));
    CHECK(!strcmp(t, "Create 2 characters?"));
    question_text("No ending", t, sizeof(t));
    CHECK(!strcmp(t, "No ending"));

    HudScreen scr = { 800, 600, 600, 32, 1 };
    panel_set_screen(&scr);
    stub_answers = stub_answer_yes = 0;
    stub_question = NULL;
    question_ui_update();
    CHECK(!panel_find(QUESTION_PANEL));
    stub_question = "Bob wants to claim Mao. Allow? (y/n)";
    stub_waiting = 2;
    question_ui_update();
    CHECK(panel_find(QUESTION_PANEL) && !panel_any_modal()); /* it doesn't block the map */
    panel_update(false);
    HudRect r, yes;
    CHECK(panel_part_rect(QUESTION_PANEL, "panel", &r) && r.x + r.w > 700); /* top right */
    CHECK(panel_part_rect(QUESTION_PANEL, "q.yes", &yes) && !panel_part_rect(QUESTION_PANEL, "tab.close", &r));
    panel_mouse_down(yes.x + 2, yes.y + 2);
    panel_mouse_up(yes.x + 2, yes.y + 2);
    CHECK(stub_answers == 1 && stub_answer_yes == 1);
    question_ui_update(); /* answered: the card goes */
    CHECK(!panel_find(QUESTION_PANEL));
    stub_question = "Again? (y/n)";
    question_ui_update();
    panel_update(false);
    CHECK(panel_part_rect(QUESTION_PANEL, "q.no", &r));
    panel_mouse_down(r.x + 2, r.y + 2);
    panel_mouse_up(r.x + 2, r.y + 2);
    CHECK(stub_answers == 2 && stub_answer_yes == 1);
    question_ui_update();
    panel_close_all();
    panel_flush();
    stub_waiting = 0;
}
```

Call `test_question_card();` from `main`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `make build/core_test`
Expected: `fatal error: question_ui.h: No such file or directory`.

- [ ] **Step 3: Write `src/question_ui.h`**

```c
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
```

- [ ] **Step 4: Write `src/question_ui.c`**

```c
/* The question card (see question_ui.h). */
#include "question_ui.h"

#include "app.h"
#include "panel.h"
#include "session.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static const HudElement TEXT[] = { { .type = HUD_LABEL, .key = "q.text", .width = 300, .lines = 4 } };
static const HudElement BUTTONS[] = {
    { .type = HUD_LABEL, .key = "q.more", .width = 120 }, /* flex: "+2 more waiting" pushes the buttons right */
    { .type = HUD_BUTTON, .key = "q.no", .accent = HUD_ACCENT_RED, .label = "No", .width = 70 },
    { .type = HUD_BUTTON, .key = "q.yes", .accent = HUD_ACCENT_GREEN, .label = "Yes", .width = 70 },
};
#define ROW(e) { (e), (int)(sizeof(e) / sizeof((e)[0])) }
static const HudRow ROWS[] = { ROW(TEXT), ROW(BUTTONS) };

static void trim(char *s) {
    size_t n = strlen(s);
    while (n > 0 && s[n - 1] == ' ') s[--n] = '\0';
}

void question_text(const char *question, char *out, size_t cap) {
    snprintf(out, cap, "%s", question ? question : "");
    trim(out);
    size_t n = strlen(out), e = strlen("(y/n)");
    if (n >= e && strcasecmp(out + n - e, "(y/n)") == 0) out[n - e] = '\0';
    trim(out);
}

static void publish(Panel *p) {
    char t[HUD_LABEL_MAX];
    question_text(console_confirm_question(), t, sizeof(t));
    hud_set_label("q.text", t);
    int more = session_requests_waiting();
    char m[HUD_TEXT_MAX] = "";
    if (more > 0) snprintf(m, sizeof(m), "+%d more waiting", more);
    hud_set_label("q.more", m);
    hud_set_button("q.no", "No", true, NULL);
    hud_set_button("q.yes", "Yes", true, NULL);
}

static void on_event(Panel *p, const HudEvent *ev) {
    if (ev->type != HUD_EV_BUTTON) return;
    if (!strcmp(ev->key, "q.yes")) console_answer(true);
    else if (!strcmp(ev->key, "q.no")) console_answer(false);
}

static const PanelDef CARD = {
    .id = QUESTION_PANEL, .rows = ROWS, .nrows = 2, .place = HUD_PLACE_AT, .x = 100000, .y = 0, /* kept inside: top right */
    .title = "Question", .publish = publish, .on_event = on_event,
};

void question_ui_update(void) {
    bool asked = console_confirm_question() != NULL;
    Panel *p = panel_find(QUESTION_PANEL);
    if (asked && !p) panel_open(&CARD);
    else if (!asked && p) panel_close(p);
}
```

The card has no `defaultKey`: Enter on the map stays the keyboard cursor's click, and Y / N (Task 3) answer.

- [ ] **Step 5: `session_requests_waiting`**

`src/session.h`, after `session_prompt_free`:
`int session_requests_waiting(void); /* host: requests waiting behind the one asked now (the question card) */`.

`src/session.c`, after `session_prompt_free`:

```c
int session_requests_waiting(void) {
    if (S.role != ROLE_HOST) return 0;
    int n = S.requests.count - (S.claimAsked ? 1 : 0);
    return n > 0 ? n : 0;
}
```

`Makefile`: add `src/question_ui.c` to `CORE_SRC`.

- [ ] **Step 6: Run the tests**

Run: `make test`
Expected: PASS.

- [ ] **Step 7: Commit**

```bash
git add src/question_ui.h src/question_ui.c src/session.h src/session.c Makefile tests/core_stubs.c tests/core_test.c
git commit -m "Question card: the open yes/no question with No / Yes buttons"
```

### Task 3: Show the card instead of the console; Y / N keys

**Files:**
- Modify: `src/graphics.c`, `src/session.c`, `src/input.c`
- Test: `tests/e2e_net.sh`
- Guides: `gmcontrols.md`, `README.md`

- [ ] **Step 1: Write the failing e2e check**

`tests/e2e_net.sh`, in the host's command list: replace the first answer `--exec "y"` (in the line
`--exec "@waitfile $out/claimed" --exec "@wait 30" --exec "y" --exec "@touch $out/granted" \`) with a click on the
card:

```bash
    --exec "@waitfile $out/claimed" --exec "@wait 30" --exec "@clickpanel question q.yes" --exec "@wait 5" \
    --exec "@touch $out/granted" \
```

Keep the second `--exec "y"` (for the new character): typing still has to work.

Run: `make && ./tests/e2e_net.sh`
Expected: FAIL. The host's log has `@clickpanel: no part "q.yes" of panel "question"`, the claim is never granted,
and the check "Bob could not move the character he claimed" fails.

- [ ] **Step 2: Open the card every frame, stop opening the console**

`src/graphics.c`:
- add `#include "question_ui.h"`;
- in `draw_panels` (A1), call `question_ui_update();` before `panel_update(...)`;
- in `gfx_spawn_character`, replace

```c
        gfx_set_console_visibility(true);
        char msg[128];
        snprintf(msg, sizeof(msg), "are you sure you want to create [%d] Characters: (Y/N)", gh->selectedTiles.count);
        console_confirm(msg, spawn_confirmed, NULL);
```

with

```c
        char msg[128];
        snprintf(msg, sizeof(msg), "Create %d characters, one on each selected tile? (y/n)", gh->selectedTiles.count);
        console_confirm(msg, spawn_confirmed, NULL); /* the question card shows it (question_ui.h) */
```

`src/session.c`, `ask_next_request`: delete the line `gfx_set_console_visibility(true);` before
`S.claimAsked = console_confirm(q, request_answer, NULL);`.

- [ ] **Step 3: Y / N keys**

`src/input.c`: in `key_pressed`, after the line `if (!CON->active && panel_any_open() && panel_keys(k)) return;`
(A1):

```c
    /* Y / N answer the open question (the card) while the console is closed */
    if (!CON->active && !k->repeat && console_confirm_busy() && !gh->isCtrlDown && !gh->isAltDown &&
        (key == SDLK_Y || key == SDLK_N)) {
        console_answer(key == SDLK_Y);
        return;
    }
```

The HUD's and the panels' text fields come first (earlier lines), so typing a name with Y or N in it never answers.

- [ ] **Step 4: Run the tests**

Run: `make && make test && ./tests/e2e_net.sh && TOH_E2E_RELAY=1 ./tests/e2e_net.sh && make e2e`
Expected: all pass. If `host-request.png`'s preview check fails because the card covers the request's tile, move the
card's check later or crop elsewhere. The card sits in the top right corner, at most 344 px wide at scale 1.

- [ ] **Step 5: Guides**

`gmcontrols.md`:
- Section 1, replace the sentence that starts "When the game asks a yes/no question in the console, type `y` or
  `n`…" up to "…and the question is asked again." with:

```markdown
When the game asks a yes/no question, a **Question** card appears at the top right of the window with **No** and
**Yes** (the question without its "(y/n)"). Click one, or press **Y** or **N** (console closed, no text field
focused). The card has no ✕ and doesn't block the map. The question is also in the console's input line: there you
can type `y` or `n` (or `yes` / `no`) and press Enter; Enter alone also means yes, and anything else is not taken
as an answer (the log says "Please answer y or n" and the question is asked again). The console doesn't open by
itself for a question.
```

- Section 4, "Typed": `every selected tile, if several are selected (the console asks first);` →
  `every selected tile, if several are selected (a question card asks first: "Create 3 characters, one on each selected tile?");`
- Section 14, **Claims**: replace `The console then asks you "<player> wants to claim character #... Allow? (y/n)".
  Type `y` or `n` and press Enter (Enter alone is yes; anything else asks again).` with
  `A question card asks you "<player> wants to claim character #... Allow?": click **Yes** or **No**, press Y or N,
  or type y / n in the console (Enter alone is yes). While more requests wait, the card says "+2 more waiting".`
- Section 14, **Player-created characters**: `and the console asks, for example,` → `and a question card asks, for
  example,`; and `Until you answer, …` stays.

`README.md`: in the Controls table, add after the tile-menu row:
`| Question card (top right) | yes/no questions (claims, players' new characters, creating on several tiles): No / Yes, or the Y / N keys; typing y / n in the console still works |`.

`playercontrols.md`: players are never asked, nothing to change.

- [ ] **Step 6: Commit**

```bash
git add src/graphics.c src/session.c src/input.c tests/e2e_net.sh gmcontrols.md README.md
git commit -m "Questions on a card instead of the console; Y / N keys"
```

Test mode: no new requirement.
