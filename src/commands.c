/* Shared commands (see commands.h). The texts are the console's. */
#include "commands.h"

#include "app.h"
#include "hud.h"
#include "ops.h"
#include "session.h"
#include "settings.h"

void cmd_theme_set(const char *name) {
    /* remembered for the next start; a theme shown by :load is not */
    if (gfx_change_theme(name) && !settings_set("theme", gh->themes[gh->currentTheme].name))
        console_log("Could not save the theme to %s", settings_path());
}

void cmd_theme_list(void) {
    console_log("The following themes are available:");
    for (int i = 0; i < gh->nthemes; i++) {
        const Theme *t = &gh->themes[i];
        console_log("%s: Primary ff%02x%02x%02x, Secondary ff%02x%02x%02x", t->name, t->primary.r, t->primary.g,
                    t->primary.b, t->secondary.r, t->secondary.g, t->secondary.b);
    }
}

void cmd_clear(void) {
    console_clear_history();
    console_clear_logs();
}

void cmd_debug_toggle(void) { gh->debugMode = !gh->debugMode; }

void cmd_hud(int on) {
    HudSurface *prev = hud_select(NULL); /* the bottom HUD, also when a panel's surface is selected */
    hud_set_visible(on < 0 ? !hud_visible() : on != 0);
    hud_select(prev);
}

void cmd_test_mode(int on) {
    bool want = on < 0 ? !gh->testMode : on != 0;
    if (session_is_client()) {
        console_log("%s", ops_result_text(OPR_GM_ONLY));
    } else if (want == gh->testMode) {
        console_log("Test mode is already %s", want ? "on" : "off");
    } else {
        Op tm = { .type = OP_SET_TEST_MODE, .value = want };
        ops_submit(&tm);
    }
}

void cmd_game_master_toggle(void) {
    if (session_is_client()) console_log("%s", ops_result_text(OPR_GM_ONLY));
    else io_toggle_game_master();
}
