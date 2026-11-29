/* The Controls help's pages (see help_text.h). */
#include "help_text.h"

static const char *const NAMES[HELP_PAGES] = { "Map", "Characters", "Actions", "Tools", "Console" };

static const char *const TEXTS[HELP_PAGES] = {
    /* Map */
    "Mouse wheel: zoom at the mouse.\n"
    "W A S D: move the view (hold Shift: fast, Ctrl: medium).\n"
    "Drag tool (Alt + X): hold the right mouse button and drag to move the view.\n"
    "Left click: select a tile and the character on it. Ctrl + click adds, Ctrl + drag selects every tile the "
    "mouse passes, Ctrl + A selects all characters.\n"
    "Outside initiative: hold Left Shift to preview a move, Shift + left click a lit tile to move there.\n"
    "The top square of the toolbox (three lines) opens the menu; the bottom square opens the log.",
    /* Characters */
    "The HUD at the bottom shows the selected character, or your oldest one: HP, stamina, STR and AGI. Hover "
    "its tab for COG and SPI, click it for the character sheet; its x clears the selection. Click the HP or "
    "stamina bar to change it.\n"
    "Without a character of your own, the bar shows + Create character.\n"
    "A thick ring in a player's color marks their characters; characters without a ring are the GM's.\n"
    "With the Drag tool, right click a tile for its tile menu. On an empty tile the GM's menu has Create "
    "character.",
    /* Actions */
    "During initiative, right click your character on its turn for the action menu: Minor action at the top, "
    "Take back on the right, Major action on the left.\n"
    "Major: Walk, Run, Crawl, Full Recover, Attack, Block, Dodge. Minor: Step, Sprint, Recover.\n"
    "The tiles an action can reach light up: left click one (an attack or a block then asks for the direction). "
    "Esc cancels, or goes back one step.\n"
    "A greyed-out entry says why when you hover it. Take back undoes your last declaration while it is your "
    "turn.",
    /* Tools */
    "Click a tool in the toolbox or use its shortcut. Tools use the right mouse button.\n"
    "Alt + X Drag: move the view; a right click opens the tile or action menu.\n"
    "Alt + S Measure: right click to start and to finish (5 ft per tile).\n"
    "Alt + V Line, Alt + A Area, Alt + C Cone: aim an attack. Shift + mouse wheel changes the cone's angle.\n"
    "Alt + W Walls (GM): right drag paints walls, Shift + right drag erases.\n"
    "Alt + D Delete (GM): right click to delete.\n"
    "Hold Ctrl to aim at the exact mouse position.",
    /* Console */
    ": opens the console with a : typed; Ctrl + Enter opens and closes it, Alt + Enter hides its log. Enter runs "
    "the command, Tab completes, Up / Down bring back earlier ones.\n"
    "Questions come as a card at the top right: No / Yes, or the Y / N keys.\n"
    "Menu (top of the toolbox) → View → Settings…: theme, UI size, HUD, pop-up messages.\n"
    ":q quits, :q! without saving. The window's close button doesn't quit.\n"
    "F1 opens this help. Every key and command: playercontrols.md and gmcontrols.md.",
};

const char *help_page_name(int i) { return i >= 0 && i < HELP_PAGES ? NAMES[i] : ""; }
const char *help_page_text(int i) { return i >= 0 && i < HELP_PAGES ? TEXTS[i] : ""; }
