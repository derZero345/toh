/* The radial menus: one tree of entries per menu. Edit these tables to change the menus; radial_game.c chooses
 * which menu a hex gets and handles the actions by id (see radial.h).
 *
 * "actions" is the menu of a character you control, "direction" the one that picks an attack's direction on the
 * attacked tile and "block" the toggle ring of a block's directions on the blocked tile (target_ui.h). "tile" is the
 * menu of a hex without a character (an empty tile or a wall), "character" the one of a character you don't control.
 * The character sheet (sheet_ui.h) opens from the HUD's tab; the GM deletes with the Delete tool (Alt + D). */
#include "radial.h"

#define ACTION(id_, label_, accent_, ...) \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = (accent_), .kind = RADIAL_ACTION, __VA_ARGS__ }
#define SUBMENU(id_, label_, accent_, children_, ...)                                                            \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = (accent_), .kind = RADIAL_SUBMENU,        \
      RADIAL_CHILDREN(children_), __VA_ARGS__ }
#define MENU(id_, center_, entries_) { (id_), (center_), (entries_), (int)(sizeof(entries_) / sizeof((entries_)[0])) }

/* a hex without a character: an empty tile or a wall; clockwise from the top */
static const RadialEntry TILE[] = {
    ACTION("view.center", "Centre the view here", HUD_ACCENT_BLUE),
    ACTION("dice.tray", "Roll dice…", HUD_ACCENT_GOLD),
    ACTION("char.create", "Create character", HUD_ACCENT_GREEN, .visible_if = "gm", .enabled_if = "!occupied"),
    ACTION("delete.wall", "Delete the wall…", HUD_ACCENT_RED, .visible_if = "gm", .enabled_if = "wall"),
    ACTION("waypoint.create", "Make a waypoint here…", HUD_ACCENT_BLUE, .visible_if = "gm"),
};

/* a character you don't control (a player on someone else's; the GM controls every character) */
static const RadialEntry CHARACTER[] = {
    ACTION("char.sheet", "Character sheet", HUD_ACCENT_INFO, .enabled_if = "can_see"),
    ACTION("char.claim", "Claim (ask the GM)", HUD_ACCENT_GOLD, .visible_if = "!gm", .enabled_if = "unowned"),
    ACTION("view.center", "Centre the view here", HUD_ACCENT_BLUE),
};

/* ---- a character you control (radial_game.c): its actions by type, the Tales of Honor action colours ---- */

/* Move actions (moves.h) and recover actions (recover.h): the ids are MOVE_ACTIONS' and RECOVER_ACTIONS' ids, each
 * entry's rule of the same key says whether the character can use it now. */
#define MOVE(id_, label_, accent_) ACTION(id_, label_, accent_, .enabled_if = id_)

/* Each action type (Major, Minor, Mental) holds its actions by the rulebook's Type (Personal Actions: Move, Attack,
 * Block, Dodge, Interact, Instant), one submenu per type the rulebook has for it. A type without an action yet is a
 * placeholder (greyed out); one with a single action shows and does that action without opening (radial.c). */
#define CATEGORY(id_, label_, accent_, children_) SUBMENU(id_, label_, accent_, children_)
#define EMPTY_CATEGORY(id_, label_, accent_) \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = (accent_), .kind = RADIAL_SUBMENU }

static const RadialEntry MINOR_MOVES[] = {
    MOVE("move.step", "Step: 1 tile, 1 stamina", HUD_ACCENT_MINOR),
    MOVE("move.sprint", "Sprint: your speed, 3 stamina, after another move action", HUD_ACCENT_MINOR),
};
static const RadialEntry MINOR_INTERACTS[] = {
    MOVE("stamina.recover", "Recover: 1d4 stamina", HUD_ACCENT_MINOR),
};
static const RadialEntry MINOR[] = {
    CATEGORY("minor.move", "Move", HUD_ACCENT_MINOR, MINOR_MOVES),
    CATEGORY("minor.interact", "Interact", HUD_ACCENT_MINOR, MINOR_INTERACTS),
    EMPTY_CATEGORY("minor.instant", "Instant", HUD_ACCENT_MINOR),
};

/* Attacks (attacks.h): the ids are ATTACK_ACTIONS' ids, with a rule of the same key. "Test attack" is a placeholder
 * until real attacks (weapons) exist. */
static const RadialEntry MAJOR_ATTACKS[] = {
    MOVE("attack.test", "Test attack (placeholder): range 1, 1d4 damage", HUD_ACCENT_MAJOR),
};

/* Blocks (blocks.h): the ids are BLOCK_ACTIONS' ids, with a rule of the same key. Placeholders until real blocks
 * (weapons' parries) exist. */
static const RadialEntry MAJOR_BLOCKS[] = {
    MOVE("block.test", "Test block (placeholder): your tiles, BV 2", HUD_ACCENT_MAJOR),
    MOVE("block.test_range", "Test block (placeholder): a tile within 1, BV 2", HUD_ACCENT_MAJOR),
};

static const RadialEntry MAJOR_MOVES[] = {
    MOVE("move.walk", "Walk: half your speed", HUD_ACCENT_MAJOR),
    MOVE("move.run", "Run: your speed, 2 stamina", HUD_ACCENT_MAJOR),
    MOVE("move.crawl", "Crawl: half your speed, 2 stamina", HUD_ACCENT_MAJOR),
};
static const RadialEntry MAJOR_DODGES[] = {
    MOVE("dodge", "Dodge: step to an adjacent tile; attacks on the tile you left meet DV 1d8 + AGI", HUD_ACCENT_MAJOR),
};
static const RadialEntry MAJOR_INTERACTS[] = {
    MOVE("stamina.full_recover", "Full Recover: all your stamina", HUD_ACCENT_MAJOR),
};
static const RadialEntry MAJOR[] = {
    CATEGORY("major.move", "Move", HUD_ACCENT_MAJOR, MAJOR_MOVES),
    CATEGORY("major.attack", "Attack", HUD_ACCENT_MAJOR, MAJOR_ATTACKS),
    CATEGORY("major.block", "Block", HUD_ACCENT_MAJOR, MAJOR_BLOCKS),
    CATEGORY("major.dodge", "Dodge", HUD_ACCENT_MAJOR, MAJOR_DODGES),
    CATEGORY("major.interact", "Interact", HUD_ACCENT_MAJOR, MAJOR_INTERACTS),
};

/* no mental actions yet: the rulebook's types for them */
static const RadialEntry MENTAL[] = {
    EMPTY_CATEGORY("mental.attack", "Attack", HUD_ACCENT_MENTAL),
    EMPTY_CATEGORY("mental.interact", "Interact", HUD_ACCENT_MENTAL),
    EMPTY_CATEGORY("mental.instant", "Instant", HUD_ACCENT_MENTAL),
};

/* clockwise from the top */
static const RadialEntry ACTIONS[] = {
    SUBMENU("minor", "Minor action", HUD_ACCENT_MINOR, MINOR),
    ACTION("take_back", "Take back the last declaration", HUD_ACCENT_INFO, .enabled_if = "take_back"),
    SUBMENU("mental", "Mental action", HUD_ACCENT_MENTAL, MENTAL),
    SUBMENU("major", "Major action", HUD_ACCENT_MAJOR, MAJOR),
};

/* an attack's direction (attacks.h), opened on the attacked tile; clockwise from the top. The ids are
 * "dir." + ATTACK_DIR_NAMES. */
static const RadialEntry DIRECTIONS[] = {
    ACTION("dir.up", "Up: the tiles behind it, away from you", HUD_ACCENT_RED),
    ACTION("dir.right", "Right: the tile on its right, as you see it", HUD_ACCENT_RED),
    ACTION("dir.neutral", "Neutral: the tile itself", HUD_ACCENT_RED),
    ACTION("dir.left", "Left: the tile on its left, as you see it", HUD_ACCENT_RED),
};

/* a block's directions (blocks.h), opened on the blocked tile: toggles, the centre confirms (greyed out until one is
 * on). Neutral is always blocked. Clockwise from the top. */
#define TOGGLE(id_, label_, accent_) \
    { .id = (id_), .icon = "placeholder", .label = (label_), .accent = (accent_), .kind = RADIAL_TOGGLE }
static const RadialEntry BLOCK_DIRECTIONS[] = {
    TOGGLE("block.up", "Up: attacks from the front, as the attacker sees it", HUD_ACCENT_BLUE),
    TOGGLE("block.right", "Right: attacks on the attacker's right", HUD_ACCENT_BLUE),
    TOGGLE("block.left", "Left: attacks on the attacker's left", HUD_ACCENT_BLUE),
};
static const RadialEntry BLOCK_CONFIRM = ACTION("block.confirm", "Block: the chosen directions and neutral",
                                                HUD_ACCENT_BLUE, .enabled_if = "block.dirs");

const RadialMenu RADIAL_MENUS[] = {
    MENU("tile", NULL, TILE),
    MENU("character", NULL, CHARACTER),
    MENU("actions", NULL, ACTIONS),
    MENU("direction", NULL, DIRECTIONS),
    MENU("block", &BLOCK_CONFIRM, BLOCK_DIRECTIONS),
};
const int RADIAL_NMENUS = (int)(sizeof(RADIAL_MENUS) / sizeof(RADIAL_MENUS[0]));
