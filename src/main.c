/*
 * Tales of Honor (ToH) - hex grid tabletop helper. C / Vulkan port of the Java program.
 *
 * Usage: toh [--exec <line>]... [--auto-file <png>] [--size WxH] [--port N]
 *
 * --exec lines are run one per frame, after the first frame. A line is either a
 * console command (e.g. ":r 2d6") or a scripted input action, which is mainly
 * useful for automated testing:
 *   @move X Y        mouse motion        @click X Y / @rclick X Y   mouse button
 *   @drag X Y        motion with LMB     @wheel N                   wheel notches
 *   @rdown X Y / @rdrag X Y / @rup X Y  right button press, motion with it held, release
 *   @key [mods+]KEY  key press, e.g. @key ctrl+return, @key alt+c, @key lshift+down
 *   @down KEY / @up KEY                  hold or release a key
 *   @type TEXT       typed text          @shot FILE  save a screenshot
 *   @wait N          idle N frames       @quit
 *   @waitnet N       wait (at most 20 s) until N players joined (host) or the client joined
 *   @waitfile FILE   wait (at most 20 s) until FILE exists   @touch FILE  create FILE
 *   @logfile FILE    write the console log (one line per message) to FILE
 *   @waitbars        wait (at most 20 s) until the HUD bars stopped moving; it only sees changes
 *                    already drawn, so wait a few frames first (e.g. @wait 2)
 *   @hudrect PART FILE  write "x y w h" of a HUD part (hud_part_rect: an element key, hotbar.N, panel, tab,
 *                    tab.close) to FILE
 *   @clickhud PART   left click in the middle of a HUD part
 *   @radialpoint PART FILE  write "x y" of an open radial menu part (radial_part_point: center, ring.N,
 *                    parent.N) to FILE
 *   @clickradial PART  left click on a radial menu part
 *   @closewindow     the window's close button (it doesn't quit)
 *   @toastfile FILE  write the toasts on screen (one per line) to FILE
 *   @clicklogbutton  left click in the middle of the toolbox's log button (it moves up while the log view is open)
 *   @panelrect ID PART FILE  write "x y w h" of a part of an open panel (panel.h; hud_part_rect's names) to FILE
 *   @clickpanel ID PART      left click in the middle of a part of an open panel
 * A wait that times out ends the program with exit status 3.
 * --auto-file makes every file dialog (images, :save, :load) return the given file.
 * --port sets the port :host listens on (default 41234). TOH_NO_PORTMAP=1 skips the router.
 * --start-screen shows the start screen also when a script runs (without one it always shows).
 * TOH_SETTINGS=<file> reads and writes the settings there instead of settings.txt next to the program;
 * TOH_SETTINGS= (empty) uses no settings file (the tests do that).
 */
#include "app.h"
#include "font.h"
#include "hud.h"
#include "hud_game.h"
#include "panel.h"
#include "start_ui.h"
#include "toast.h"
#include "radial_game.h"
#include "session.h"
#include "settings.h"
#include "vk_renderer.h"
#include "ops.h"
#include "texenc.h"
#include "wall_ui.h"
#include "level_ui.h"
#include "init_ui.h"
#include "hotbar.h"

#include <stdio.h>
#include <strings.h>
#include <unistd.h>

App *gh;
static App app;
static int exit_status;

/* @waitnet / @waitfile / @waitbars: the script pauses until the condition holds */
static struct {
    enum { WAIT_NONE, WAIT_NET, WAIT_FILE, WAIT_BARS } kind;
    int players;
    char file[256];
    Uint64 deadline;
} script_cond;

/* True when the script may go on. */
static bool script_cond_met(void) {
    if (script_cond.kind == WAIT_NONE) return true;
    bool met = script_cond.kind == WAIT_NET    ? session_ready(script_cond.players)
               : script_cond.kind == WAIT_BARS ? !gfx_bars_moving()
                                               : access(script_cond.file, F_OK) == 0;
    if (met) {
        script_cond.kind = WAIT_NONE;
        return true;
    }
    if (SDL_GetTicks() > script_cond.deadline) {
        fprintf(stderr, "Script wait timed out\n");
        exit_status = 3;
        gh->running = false;
    }
    return false;
}

/* ---- scripted input ---------------------------------------------------------------- */

static void push_mouse_button(float x, float y, Uint8 button, bool down) {
    SDL_Event e;
    SDL_zero(e);
    e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.x = x;
    e.button.y = y;
    e.button.button = button;
    e.button.down = down;
    e.button.clicks = 1;
    io_handle_event(&e);
}

static void push_motion(float x, float y, SDL_MouseButtonFlags state) {
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.x = x;
    e.motion.y = y;
    e.motion.state = state;
    io_handle_event(&e);
}

static void push_key(SDL_Keycode key, bool down) {
    SDL_Event e;
    SDL_zero(e);
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.key = key;
    e.key.down = down;
    io_handle_event(&e);
}

static SDL_Keycode key_from_name(const char *name) {
    if (!strcasecmp(name, "lshift")) return SDLK_LSHIFT;
    if (!strcasecmp(name, "rshift")) return SDLK_RSHIFT;
    if (!strcasecmp(name, "shift"))  return SDLK_LSHIFT;
    if (!strcasecmp(name, "ctrl"))   return SDLK_LCTRL;
    if (!strcasecmp(name, "alt"))    return SDLK_LALT;
    if (!strcasecmp(name, "enter"))  return SDLK_RETURN;
    return SDL_GetKeyFromName(name);
}

/* Returns the number of extra frames to wait. */
static int run_script_line(const char *line, const char **screenshot) {
    if (line[0] != '@') {
        console_command(line);
        return 0;
    }
    char cmd[32] = { 0 }, arg[256] = { 0 };
    float x = 0, y = 0;
    sscanf(line, "@%31s %255[^\n]", cmd, arg);
    sscanf(arg, "%f %f", &x, &y);
    if (!strcmp(cmd, "move")) {
        push_motion(x, y, 0);
    } else if (!strcmp(cmd, "drag")) {
        push_motion(x, y, SDL_BUTTON_LMASK);
    } else if (!strcmp(cmd, "rdown") || !strcmp(cmd, "rup")) {
        push_mouse_button(x, y, SDL_BUTTON_RIGHT, cmd[1] == 'd');
    } else if (!strcmp(cmd, "rdrag")) {
        push_motion(x, y, SDL_BUTTON_RMASK);
    } else if (!strcmp(cmd, "click") || !strcmp(cmd, "rclick")) {
        Uint8 b = cmd[0] == 'r' ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
        push_motion(x, y, 0);
        push_mouse_button(x, y, b, true);
        push_mouse_button(x, y, b, false);
    } else if (!strcmp(cmd, "wheel")) {
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_MOUSE_WHEEL;
        e.wheel.integer_y = -(int)x; /* notches, Java sign convention */
        e.wheel.mouse_x = (float)gh->mousePos.x;
        e.wheel.mouse_y = (float)gh->mousePos.y;
        io_handle_event(&e);
    } else if (!strcmp(cmd, "key")) {
        SDL_Keycode mods[4];
        int nmods = 0;
        char *tok = arg, *plus;
        while ((plus = strchr(tok, '+')) && plus[1] && nmods < 4) {
            *plus = '\0';
            mods[nmods++] = key_from_name(tok);
            tok = plus + 1;
        }
        SDL_Keycode k = key_from_name(tok);
        for (int i = 0; i < nmods; i++) push_key(mods[i], true);
        push_key(k, true);
        push_key(k, false);
        for (int i = nmods - 1; i >= 0; i--) push_key(mods[i], false);
    } else if (!strcmp(cmd, "down") || !strcmp(cmd, "up")) {
        push_key(key_from_name(arg), cmd[0] == 'd');
    } else if (!strcmp(cmd, "type")) {
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.text = arg;
        io_handle_event(&e);
    } else if (!strcmp(cmd, "shot")) {
        static char path[256];
        snprintf(path, sizeof(path), "%s", arg);
        *screenshot = path;
    } else if (!strcmp(cmd, "wait")) {
        return (int)x;
    } else if (!strcmp(cmd, "waitnet") || !strcmp(cmd, "waitfile")) {
        script_cond.kind = cmd[4] == 'n' ? WAIT_NET : WAIT_FILE;
        script_cond.players = (int)x;
        snprintf(script_cond.file, sizeof(script_cond.file), "%s", arg);
        script_cond.deadline = SDL_GetTicks() + 20000;
    } else if (!strcmp(cmd, "waitbars")) {
        script_cond.kind = WAIT_BARS;
        script_cond.deadline = SDL_GetTicks() + 20000;
    } else if (!strcmp(cmd, "hudrect") || !strcmp(cmd, "clickhud")) {
        char part[64] = { 0 }, file[256] = { 0 };
        sscanf(arg, "%63s %255s", part, file);
        HudRect r;
        hud_game_refresh_screen();
        if (!hud_part_rect(part, &r)) {
            fprintf(stderr, "@%s: no HUD part \"%s\"\n", cmd, part);
        } else if (cmd[0] == 'c') {
            float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
            push_motion(cx, cy, 0);
            push_mouse_button(cx, cy, SDL_BUTTON_LEFT, true);
            push_mouse_button(cx, cy, SDL_BUTTON_LEFT, false);
        } else {
            FILE *f = file[0] ? fopen(file, "w") : NULL;
            if (!f) {
                fprintf(stderr, "@hudrect: cannot write \"%s\"\n", file);
            } else {
                fprintf(f, "%d %d %d %d\n", (int)r.x, (int)r.y, (int)r.w, (int)r.h);
                fclose(f);
            }
        }
    } else if (!strcmp(cmd, "panelrect") || !strcmp(cmd, "clickpanel")) {
        char id[64] = { 0 }, part[64] = { 0 }, file[256] = { 0 };
        sscanf(arg, "%63s %63s %255s", id, part, file);
        HudScreen scr = hud_game_screen();
        panel_set_screen(&scr);
        HudRect r;
        if (!panel_part_rect(id, part, &r)) {
            fprintf(stderr, "@%s: no part \"%s\" of panel \"%s\"\n", cmd, part, id);
        } else if (cmd[0] == 'c') {
            float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
            push_motion(cx, cy, 0);
            push_mouse_button(cx, cy, SDL_BUTTON_LEFT, true);
            push_mouse_button(cx, cy, SDL_BUTTON_LEFT, false);
        } else {
            FILE *f = file[0] ? fopen(file, "w") : NULL;
            if (!f) {
                fprintf(stderr, "@panelrect: cannot write \"%s\"\n", file);
            } else {
                fprintf(f, "%d %d %d %d\n", (int)r.x, (int)r.y, (int)r.w, (int)r.h);
                fclose(f);
            }
        }
    } else if (!strcmp(cmd, "radialpoint") || !strcmp(cmd, "clickradial")) {
        char part[64] = { 0 }, file[256] = { 0 };
        sscanf(arg, "%63s %255s", part, file);
        float px, py;
        radial_game_refresh_screen();
        if (!radial_part_point(part, &px, &py)) {
            fprintf(stderr, "@%s: no radial menu part \"%s\"\n", cmd, part);
        } else if (cmd[0] == 'c') {
            push_motion(px, py, 0);
            push_mouse_button(px, py, SDL_BUTTON_LEFT, true);
            push_mouse_button(px, py, SDL_BUTTON_LEFT, false);
        } else {
            FILE *f = file[0] ? fopen(file, "w") : NULL;
            if (!f) {
                fprintf(stderr, "@radialpoint: cannot write \"%s\"\n", file);
            } else {
                fprintf(f, "%d %d\n", (int)px, (int)py);
                fclose(f);
            }
        }
    } else if (!strcmp(cmd, "logfile")) { /* the console log, for checks */
        FILE *f = fopen(arg, "w");
        if (f) {
            console_write_log(f);
            fclose(f);
        } else {
            fprintf(stderr, "@logfile: cannot write \"%s\"\n", arg);
        }
    } else if (!strcmp(cmd, "clicklogbutton")) {
        Rect r = toolbox_log_rect(&gh->toolbox, gh->winH - console_panel_rect().h);
        float cx = (float)r.x + (float)r.w / 2, cy = (float)r.y + (float)r.h / 2;
        push_motion(cx, cy, 0);
        push_mouse_button(cx, cy, SDL_BUTTON_LEFT, true);
        push_mouse_button(cx, cy, SDL_BUTTON_LEFT, false);
    } else if (!strcmp(cmd, "closewindow")) { /* the window's close button */
        SDL_Event ev;
        SDL_zero(ev);
        ev.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        ev.window.windowID = SDL_GetWindowID(gh->window);
        SDL_PushEvent(&ev);
    } else if (!strcmp(cmd, "toastfile")) { /* the toasts on screen now, one per line */
        FILE *f = fopen(arg, "w");
        if (f) {
            int n = console_log_visible() ? 0 : toast_visible(SDL_GetTicks());
            for (int i = 0; i < n; i++) fprintf(f, "%s\n", toast_text(i));
            fclose(f);
        } else {
            fprintf(stderr, "@toastfile: cannot write \"%s\"\n", arg);
        }
    } else if (!strcmp(cmd, "touch")) {
        FILE *f = fopen(arg, "w");
        if (f) fclose(f);
    } else if (!strcmp(cmd, "quit")) {
        gh->running = false;
    } else {
        fprintf(stderr, "Unknown script action: %s\n", line);
    }
    return 0;
}

/* ---- main ---------------------------------------------------------------------------- */

static void find_resource_dir(char *out, size_t n) {
    const char *base = SDL_GetBasePath();
    if (base) {
        snprintf(out, n, "%sresources", base);
        SDL_PathInfo info;
        if (SDL_GetPathInfo(out, &info) && info.type == SDL_PATHTYPE_DIRECTORY) return;
    }
    snprintf(out, n, "resources");
}

/* settings.txt next to the program; TOH_SETTINGS=<file> another file, TOH_SETTINGS= (empty) none */
static void init_settings(void) {
    const char *env = getenv("TOH_SETTINGS");
    if (env) {
        settings_init(env[0] ? env : NULL);
        return;
    }
    char path[1024];
    const char *base = SDL_GetBasePath();
    snprintf(path, sizeof(path), "%ssettings.txt", base ? base : "");
    settings_init(path);
}

/* On an encoder thread (texenc.h): wakes the main loop. */
static void push_encode_event(void) {
    SDL_Event e;
    SDL_zero(e);
    e.type = gh->encodeEvent;
    SDL_PushEvent(&e);
}

static void update_window_size(void) {
    SDL_GetWindowSize(gh->window, &gh->winW, &gh->winH);
    float density = SDL_GetWindowPixelDensity(gh->window);
    gh->pixelScale = density > 0 ? density : 1.0f;
}

int main(int argc, char **argv) {
    const char **script = calloc((size_t)argc + 1, sizeof(char *));
    int nscript = 0;
    int width = 600, height = 400;
    bool start_screen = false;
    gh = &app;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--exec") && i + 1 < argc) script[nscript++] = argv[++i];
        else if (!strcmp(argv[i], "--auto-file") && i + 1 < argc) app.autoFile = argv[++i];
        else if (!strcmp(argv[i], "--size") && i + 1 < argc) sscanf(argv[++i], "%dx%d", &width, &height);
        else if (!strcmp(argv[i], "--start-screen")) start_screen = true;
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) {
            int port = atoi(argv[++i]);
            if (port < 1 || port > 65535) {
                fprintf(stderr, "--port: expected 1..65535\n");
                return 2;
            }
            session_set_port((uint16_t)port);
        } else {
            fprintf(stderr, "usage: %s [--exec <line>]... [--auto-file <png>] [--size WxH] [--port N]"
                            " [--start-screen]\n", argv[0]);
            return 2;
        }
    }

    srand((unsigned)SDL_GetPerformanceCounter());
    SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0"); /* the close button doesn't quit */
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    app.window = SDL_CreateWindow("Bitti bitti 15 Punkte", width, height,
                                  SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!app.window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return 1;
    }
    update_window_size();

    if (!vkr_init(app.window)) return 1;
    if (!font_init()) return 1;
    char resdir[512];
    find_resource_dir(resdir, sizeof(resdir));
    init_settings();
    hotbar_load();
    gfx_init(&app, resdir);
    app.encodeEvent = SDL_RegisterEvents(1);
    texenc_init(push_encode_event);
    save_init();
    session_init();
    if (nscript == 0 || start_screen) start_ui_open(); /* scripts start on the map unless they ask for it */
    SDL_StartTextInput(app.window);

    Uint64 last = SDL_GetTicks();
    Uint64 tick_acc = 0;
    int script_pos = 0, script_wait = 1;

    /* Frames are only drawn when something may have changed: after input, while the
     * camera scrolls, while a script runs, while a HUD bar moves or a pop-up message fades and when
     * the console caret blinks.
     * Otherwise the loop sleeps until the next event. */
    bool redraw = true, animating = false;
    while (app.running) {
        bool scrolling = app.ADown || app.DDown || app.SDown || app.WDown;
        bool scripted = script_pos < nscript;
        SDL_Event e;
        bool have_event = false;
        if (!redraw && !scrolling && !scripted && !animating) {
            /* idle: wake for the next event, or for the next caret blink phase */
            Sint32 timeout = app.console.active ? (Sint32)(500 - SDL_GetTicks() % 500) + 1 : 1000;
            int pending = session_tick(); /* presence waiting for its send slot */
            if (pending >= 0 && pending + 1 < timeout) timeout = pending + 1;
            Uint64 redraw_at = gfx_redraw_at(), t = SDL_GetTicks(); /* a pop-up message starts to fade */
            if (redraw_at && redraw_at < t + (Uint64)timeout) timeout = redraw_at > t ? (Sint32)(redraw_at - t) : 0;
            have_event = SDL_WaitEventTimeout(&e, timeout);
            if (!have_event && app.console.active) redraw = true;
            if (redraw_at && SDL_GetTicks() >= redraw_at) redraw = true;
            /* don't replay the idle time as camera ticks */
            last = SDL_GetTicks();
            tick_acc = 0;
        }
        while (have_event || SDL_PollEvent(&e)) {
            have_event = false;
            redraw = true;
            if (e.type == SDL_EVENT_QUIT) { /* SIGINT / SIGTERM: Ctrl + C, logging out, shutting down */
                app.running = false;
            } else if (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                console_log("Type :q to quit"); /* as in the Java version: only :q / :q! end the game */
            } else if (e.type == SDL_EVENT_WINDOW_RESIZED || e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ||
                       e.type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED) {
                update_window_size();
                vkr_resize();
            } else if (script_pos < nscript &&
                       (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                        e.type == SDL_EVENT_MOUSE_BUTTON_UP || e.type == SDL_EVENT_MOUSE_WHEEL)) {
                /* while a script runs, ignore the real mouse so it cannot interfere */
            } else if (e.type == app.netEvent) {
                session_poll();
            } else if (e.type == app.encodeEvent) {
                texenc_collect();
                ops_flush_deferred();
            } else if (e.type == app.dialogEvent) {
                gfx_handle_file_result((const char *)e.user.data1);
                SDL_free(e.user.data1);
            } else {
                io_handle_event(&e);
            }
        }

        /* fixed 16 ms game tick, like the Java producer thread */
        Uint64 now = SDL_GetTicks();
        tick_acc += now - last;
        last = now;
        if (tick_acc > 250) tick_acc = 250;
        while (tick_acc >= 16) {
            int ox = app.gridOffsetX, oy = app.gridOffsetY;
            game_tick();
            if (ox != app.gridOffsetX || oy != app.gridOffsetY) redraw = true;
            tick_acc -= 16;
        }
        if (animating) redraw = true;

        const char *screenshot = NULL;
        if (script_pos < nscript) {
            if (script_cond_met() && --script_wait <= 0)
                script_wait = 1 + run_script_line(script[script_pos++], &screenshot);
            redraw = true;
        }

        if (SDL_GetWindowFlags(app.window) & SDL_WINDOW_MINIMIZED) {
            SDL_Delay(16);
            continue;
        }
        if (!redraw) {
            /* keys held but nothing moved yet: wait for the next tick instead of spinning */
            if (scrolling) SDL_Delay(1);
            continue;
        }
        toolbox_layout(&gh->toolbox, !session_is_client());
        if ((gh->mode == WALL_MODE || gh->mode == DELETE_MODE || gh->mode == LEVEL_MODE) && session_is_client())
            io_select_tool_mode(DRAG_MODE);
        const Tool *wt = &gh->toolbox.tools[5], *lt = &gh->toolbox.tools[7];
        wall_ui_update(gh->mode == WALL_MODE && !session_is_client(), gh->toolbox.size + 4, wt->hitbox.y);
        level_ui_update(gh->mode == LEVEL_MODE && !session_is_client(), gh->toolbox.size + 4, lt->hitbox.y);
        init_ui_update();
        gfx_update_tools();
        animating = gfx_draw_frame(screenshot);
        redraw = false;
        session_presence_changed();
        session_tick();
    }

    ops_drop_deferred();
    texenc_shutdown();
    session_shutdown(); /* tells the players, removes the router mapping */
    SDL_StopTextInput(app.window);
    gfx_shutdown();
    settings_free();
    font_shutdown();
    vkr_shutdown();
    SDL_DestroyWindow(app.window);
    SDL_Quit();
    free(script);
    return exit_status;
}
