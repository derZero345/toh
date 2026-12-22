# Tales of Honor (ToH) — C / Vulkan

A C11 rewrite of the Java/Swing hex-grid tabletop tool (originally called `pathfinder`). It renders with Vulkan
and uses SDL3 for the window, input and file dialogs.

## Building

Dependencies:

| Library | Used for |
|---|---|
| SDL3 ≥ 3.4 | window, input, file dialogs, PNG loading (`SDL_LoadPNG`) |
| Vulkan loader + headers | rendering |
| FreeType 2 + fontconfig | text (looks up "Arial", falls back to the system sans font) |
| `glslc` (shaderc) | compiles `shaders/*.vert/frag` to SPIR-V at build time |
| libwebp, libzstd, libsodium | save files: image compression, state compression, integrity tag; multiplayer encryption |
| miniupnpc, libnatpmp (optional) | `:host --direct` opens the port on the router; without them the build prints a note and hosting works on LAN / VPN or with a manually forwarded port |

```sh
make            # builds ./toh
./toh           # run from this directory, or anywhere: resources/ is found next to the binary
```

Sanitizer build: `make clean && make CFLAGS="-O1 -g -fsanitize=address,undefined"`.

Tests: `make test` (save format, game core and network message and relay unit tests), `make fuzz` (libFuzzer on the save file
and network message decoders, needs clang; `FUZZ_TIME=600` fuzzes each longer) and `make e2e` (saves and loads in a real
window, then runs a host and a client on localhost; needs a display and ImageMagick).
Set `TOH_VK_VALIDATION=1` to enable the Khronos validation layer when it is installed.

Your settings (the theme chosen with `:t`, the UI size from Ctrl + / Ctrl -, and whether messages pop up (Settings dialog)) are kept in `settings.txt` next to the program, a plain text file
of `key = value` lines that git ignores. `TOH_SETTINGS=<file>` uses another file, `TOH_SETTINGS=` none (the e2e tests do that).

## Controls

Full guides: [gmcontrols.md](gmcontrols.md) (every control and command) and
[playercontrols.md](playercontrols.md) (the basics for players). The mouse and keyboard controls are the same as
in the Java version.

| Input | Action |
|---|---|
| Start screen | Play, Host a table… (name, relay or direct, then the join code), Join a table… (code and name), Load a table…, Settings…; quit with :q |
| ☰ (top of the toolbox) | menu: File (save, save as, load), Session (host, join, players, join code, stop hosting, leave), Table (GM: delete all characters / walls, background, flat / pointy hexes, GM mode, test mode, initiative), View (log, dice tray, HUD, tile coordinates, levels, height tint, Parties…, Waypoints…, Settings…), Help (Controls…) |
| ☰ → Table (GM) | delete all characters / walls (asks first), background picture or none, flat / pointy hexes, GM mode and test mode on / off, start initiative; the Delete tool (Alt + D) or the tile menu's Delete the wall… for one |
| ☰ → View → Waypoints… | jump to a waypoint or a tile; GM: delete; tile menu: make one |
| Session chip (top right) | while hosting or at a table: the state; click for Players…, the join code, Stop hosting… or Leave the table… |
| Question card (top right) | yes/no questions (claims, players' new characters, creating on several tiles): No / Yes, or the Y / N keys; typing y / n in the console still works |
| Click the HUD's tab | character sheet: GM edits everything :c sets, then Apply; players rename their own |
| Click the HUD's HP / stamina bar | popup: Damage / Heal / Set HP, Spend / Recover / Set stamina |
| Click a condition on the HUD, or the sheet's Conditions… | the Conditions card: − / +, Remove, Add… (the rulebook's conditions) |
| + Create character (bar, when you have no character) / + box left of the bar (GM) | create a character in steps: name, size, attributes (STR / AGI shown beside the HP bar), picture, then place it (left click a green tile; Esc / right click back; Enter / Right-Shift + Enter in keyboard mode; Tab / Shift + Tab and Enter press the steps' buttons) |
| Right click without moving (Drag tool) | your character: its actions; another character: sheet, claim, centre; a tile: centre, dice (GM: create character, delete the wall, waypoint); Esc / click outside closes |
| Right click an unowned character → Claim (ask the GM) | ask the GM for it (players) |
| Right click your character (Drag tool) | action menu: Minor (top) / Take back (right) / Mental / Major (left), each with submenus by type (Move, Attack, Block, Dodge, Interact, Instant; a type with one action does it directly, an empty one is greyed out); during initiative actions are declared on the character's turn and happen in the resolution phase (Take back undoes the last declaration); its move actions (Walk, Run, Crawl, Step, Sprint) move it on its turn, Recover (1d4) / Full Recover restore its stamina, Major action -> Attack attacks a tile in range in a direction (up / left / right / neutral), and Major action -> Block blocks directions on a tile (switch Up / Right / Left on, confirm in the centre; so far only placeholder attacks and blocks), and Major action -> Dodge steps to an adjacent tile; attacks on the tile left meet the dodge (DV 1d8 + AGI against AV + ET) |
| The strip at the top | initiative order (current green, next gold); GM: Start / Next, Add, Remove, Markers, End; players: End my turn |
| Die button (bottom of the toolbox) | the dice tray: dice with count and modifier, a typed spec, the last rolls |
| Log button (bottom of the toolbox) | log view: the last messages without the console; while the log is hidden, new messages pop up above the HUD |
| F1 | the Controls help (also ☰ → Help → Controls…) |
| Left click (or Enter in keyboard mode) | select tile / entity |
| Right click (or Right-Shift + Enter) | tool action (drag start, measure point, place attack) |
| Shift + left click | move the selected character inside its (green) range (players: outside initiative) |
| Hold Left Shift | preview footprint and path of the selected character |
| Ctrl + click / drag | multi-select |
| Mouse wheel | zoom (scrolls the log when over the console) |
| Shift + wheel | change the cone angle |
| WASD | pan (Shift = fast, Ctrl = medium, Alt = paused) |
| Arrows + Enter, Right Shift + Enter, Tab | play without a mouse: the cursor, the tile menu, the buttons; Right Shift + Up/Down zooms |
| Ctrl + C / V / A | copy / paste / select all entities |
| Ctrl + `+` / `-` | console, toolbox, HUD and radial menu size (remembered in `settings.txt`) |
| 1 … 9, 0 / click a slot | start that hotbar action (console closed); right-click a slot to choose it |
| Alt + X / S / A / C / V | drag / measure / area / cone / line tool |
| Alt + D (GM) | delete tool: right click a character or a wall, then confirm |
| Alt + W (GM) | wall tool: right drag paints walls, Shift + right drag erases |
| Alt + L (GM) | level tool: right drag sets tiles to the strip's level (or raises them by one), Shift: back to 0 / one down, Ctrl + right click picks a level; shows each area's level |
| L | show / hide the level of every area; lines on the map mark levels (one per level, on the lower side) |
| `:` (Shift + `.` on German layouts) | open the console with `:` typed |
| Ctrl + Enter / Alt + Enter | toggle console (hidden at start) / toggle log |
| Up / Down / Tab (console) | history / auto-complete |

**Console** (optional: everything above has a button, menu or key; only `:q` / `:q!` need it). Its commands:

`:q` quit, `:b [file.png]` background, `:d` debug, `:c` character
(`delete`, `size n`, `maxhealth n`, `maxstamina n`, `stamina n`, `spend n`, `recover n`, `speed n`, `initiative n`, `icon`, `owner <player|none>`, `name <name>`, `party <name>` (GM), `evasion n` / `et n` (Evasion Threshold, default 3), `str / agi / cog / spi n` (attributes; they set max HP, max stamina, speed, initiative; GM only on a selection),
`hp n`, `damage n`, `heal n`; the HUD at the bottom shows the selected (your own, or a party member's) character's HP and stamina),
`:w [delete]` wall, `:e delete`, `:r 2d6+3` roll, `tp <waypoint | row col>` teleport, `:g` grid orientation, `:gm` gamemaster,
`:i [add|remove|clear|show|next]` initiative (a round: everyone declares in order, `next` ends a declaring turn; then the GM resolves everyone in order with `next`), `:tm [on|off]` test mode (GM: move and recover actions, attacks, blocks and dodges without turn, action or stamina requirements, for the whole table; nothing is declared during the resolution phase), `:lv [n | view | tint]` levels (the selected tiles' level; GM: set it; the numbers; the height tint), `:cd [list | add | set | remove]` conditions (the selected character's; players: their own), `:cl` clear, `:t [name]` theme (remembered in `settings.txt`), `:h [command]` help, `:hud [on|off]` HUD on/off,
`:save [file]` / `:load[!] [file]` save files (see below), `:q!` quit without saving,
`:host`, `:join`, `:leave`, `:unhost`, `:players`, `:kick`, `:ban`, `:unban`, `:claim`, `:party` multiplayer (see below).

## Playing together

The GM hosts the table on their own computer. By default the game connects through a relay (`toh-relay` on a
home server, see `deploy/relay/README.md`), so the GM needs no router setup; the relay only passes encrypted bytes
along and cannot read the game. The start screen's Host a table… and Join a table… (also ☰ → Session) do the same
as `:host` and `:join` without typing. ☰ → Session → Players… lists the table; the GM can give the selected
characters to a player, kick and ban from there.

1. GM: **Host a table…** (start screen or ☰ → Session; or `:host [name]`), name defaults to `GM`. The game
   connects to the relay and copies a join code (`toh1-…`) to the clipboard. **Direct** in the dialog
   (`:host --direct [name]`) skips the relay: the game listens on TCP port 41234 (`./toh --port N` for another), tries to open that port on the router (UPnP, then NAT-PMP) and puts this
   computer's addresses into the join code. The log says whether the router opened the port. If it didn't,
   forward the port by hand or use a VPN such as Tailscale; a router behind carrier-grade NAT (100.64.x.x) always
   needs a VPN.
2. Players: **Join a table…** (start screen or ☰ → Session; or `:join <code> <name>`). Their table is replaced by
   the GM's; camera, zoom and theme stay their own.
3. The GM gives characters to players with **Give selected** in ☰ → Session → Players… or the character sheet's
   Owner (`:c owner <name>`), or a player asks for an unowned character with Claim (ask the GM) in its tile menu
   or `:claim` (the GM answers on a question card). A player without a character can also create one of their own
   through the bar's **+ Create character**, or with `:c [stats]` on an empty tile and a picture; the GM sees the
   stats and attributes and a faint preview and answers yes or no.

Players can move their own characters (Shift + click inside the green range; while initiative runs only on their
turn), change the HP, stamina and name of their own characters, see the HP of characters in a party with one of
theirs (the GM sets parties in the character sheet or with `:c party <name>`; ☰ → View → Parties… (`:party`) lists
them), end their declaring turn with **End my turn** in the initiative strip (`:i next`; the GM steps the
resolution), roll dice (the dice tray or `:r`, rolled by the host and shown to everyone) and save a copy of the
table. Everything else is the GM's. ☰ → Session → Players… (`:players`) lists who is at the table, **Kick…** there
(`:kick <name>`) removes someone, **Leave the table…** / **Stop hosting…** (`:leave` / `:unhost`) end it; players
keep the last table as an unsaved offline table.
A kicked player can rejoin with the same code; **Ban…** (`:ban <name>`) removes them and turns away both that name
and their address (IPv4 address or IPv6 /64) until **Unban** in the panel's **Bans…** (`:unban <name>`) or the end
of the session (`:ban` lists the bans). Players behind the same router share its address, so at school a ban can also keep out classmates: `:unban` them if so.
During a session every owned character has a ring in its owner's color. A player can have at most 3 requests
(claims and new characters) waiting for the GM and roll at most 10 times in 10 seconds.

Everyone sees what the others are pointing at, in their color (the GM is gold, players get blue, red, green,
...; ☰ → Session → Players… lists the colors): selected tiles and characters with a name label, the movement
preview while Shift is held or while they choose a move action's tile, and measurements and line / area / cone attacks. Your own selection and tools look as before.

The connection is encrypted (libsodium) with a key from the join code; each `:host` makes a new code, so old codes
stop working. The relay address is built in (`make RELAY=host:port`); `TOH_RELAY=host:port` overrides it and
`TOH_RELAY=` turns it off. `TOH_NO_PORTMAP=1` skips the router with `--direct` (LAN-only use, tests).

## Saving

☰ → File has Save, Save as… and Load…; its first line shows the current file and whether it has unsaved changes.
Typed: `:save file` writes the table to `file.tuhh` (the extension is added if missing) and remembers it as the
current file; a later `:save` without a name writes there again, or opens a save dialog if there is no current file.
`:load file` loads a save, `:load` opens a dialog. Paths may contain spaces, and `~/` means the home directory.

Like nvim, `:q` and `:load` refuse to throw away unsaved changes: `No write since last change (add ! to override)`.
Use `:q!` / `:load!` to discard them. Camera, zoom and theme are saved but don't count as changes. The window's
close button doesn't quit ("Type :q to quit").

A save contains the background, characters (image, stats, attributes, current HP and stamina, name, owner and party), walls, the initiative order (and the round's phase; not the declarations), waypoints, levels, grid
orientation, camera and theme (loading shows it, but the theme remembered for the next start stays the one chosen in
the Settings dialog or with `:t`); not the console, selections, clipboard or measurements. The character sheet's Owner
(`:c owner <player>`) gives characters to a player; pasted copies have no owner (but keep their party).

The format (`src/savefmt.h`, version 13; files from older versions still load) is binary and compact: the game state is packed with varints and zstd-compressed, and
every image is stored once as WebP (lossless for characters and walls, quality 90 for the background; images over
16383 px are scaled down; character and wall pictures are shrunk to 1024 px when they are added). New images are
encoded on background threads (`src/texenc.c`); a save waits only for the ones that aren't ready. Saves are written to `file.tmp` first and then renamed, and a load only replaces the
table once the whole file has been checked.

Every file ends with a keyed BLAKE2b tag, so damaged or edited files are rejected ("Save file is damaged or was
modified"). The key is part of the program, so the tag is no proof of who made a file; that needs a signature from
a server, for which the format reserves a flag. Because of that, the loader treats every file as untrusted: all
sizes, counts and references are checked against fixed limits before use.

## Source layout

| File | Java origin |
|---|---|
| `src/main.c` | `main/Main` – startup, main loop, 16 ms game tick |
| `src/graphics.c` | `main/GraphicsHandler` – state, zoom/pan, dialogs, scene rendering |
| `src/game.c` | `main/GameHandler` – camera tick, movement, initiative |
| `src/ops.c` | – (new) every change to the table as a checked operation; GM / player rules |
| `src/netmsg.c` | – (new) multiplayer wire format: messages, ops and join codes |
| `src/net.c` | – (new) network thread: sockets, handshake, encryption, send queues |
| `src/session.c` | – (new) `:host` / `:join` and the other session commands; host and client message handling |
| `src/presence.c` | – (new) what each person points at: collected from the local state, drawn for the others |
| `src/portmap.c` | – (new) router port mapping (UPnP / NAT-PMP) and the addresses in the join code |
| `src/texenc.c` | – (new) encodes new pictures as WebP on background threads |
| `src/wire.h` | – (new) varint / string reader and writer shared by the save format and `netmsg.c` |
| `src/input.c` | `main/IOHandler` – mouse and keyboard |
| `src/console.c` | `main/Consol`, `ConsolPanel`, `CommandCompleter` |
| `src/tools.c` | `main/Toolbox`, `tools/*` (measure, line, area, cone) |
| `src/entity.c` | `entities/*`, `fx/Marker` |
| `src/hex.c`, `src/astar.c` | `fx/Hexagon`, `calc/Calc`, `calc/AStar`, `calc/TwoKeyMap` |
| `src/dice.c`, `src/image.c` | `calc/Dice`, image cropping from `calc/Calc` |
| `src/vk_renderer.c` | Vulkan backend: swapchain, 4× MSAA, one textured-triangle pipeline |
| `src/draw.c`, `src/font.c` | Graphics2D-style primitives (miter-joined strokes, arcs, text), FreeType glyph atlas |

The Swing panel stack is drawn in the same order: background, entities, grid at 50% alpha,
effects/markers, then toolbox and console. Shapes and text share the glyph atlas texture, so a
typical frame is only a few draw calls.

### Test hook

`--exec` runs console commands or scripted input actions one per frame. `@shot` saves a
screenshot, which makes headless-ish regression checks possible. A script starts on the map, without the start
screen, unless `--start-screen` is given:

```sh
./toh --auto-file hero.png --exec "@move 300 250" --exec ":c speed 3" \
             --exec "@click 300 250" --exec "@shot out.png" --exec "@quit"
```

See the comment at the top of `src/main.c` for the full action list (including `@waitnet`, `@waitfile`,
`@waitbars` (waits until the HUD bars stop moving), `@hudrect` / `@clickhud` (HUD part positions), `@radialpoint` / `@clickradial` (radial menu parts), `@panelrect` / `@clickpanel` (parts of open panels), `@clicklogbutton` and `@toastfile` (the log button and the toasts on screen), `@closewindow` (the window's close button), `@rdown` / `@rdrag` / `@rup` (a right drag) and `@touch`, which `tests/e2e_net.sh` uses to synchronize a host and a client).

## Differences from the Java version

The port follows the Java code closely, including its quirks (for example `:c delete` and
`:e delete` remove *all* characters or walls, Huge characters are drawn offset to the right,
and finished measurements use the straight-line distance between grid coordinates).
The changes below are deliberate:

- **File dialogs are non-blocking** (SDL portal/zenity dialog). `:b` also accepts a file path.
- **Confirmation prompts** (spawning on several tiles) no longer use a waiting thread; the answer
  comes from the question card or the console and is handled directly. The console no longer opens for it.
- **Help text is complete.** The Java `help` command had lost most of its text.
- **Dice accept `+K` / `-K`** as the README already promised. Bad syntax prints a message
  instead of throwing.
- **The area attack label** uses the same pixel-to-tile conversion as the cone. The Java formula had
  an operator-precedence bug and showed a pixel count.
- **Crashes fixed:** using tools or measuring with no tile under the cursor, `:c delete` with
  nothing selected (Java then also spawned a character), Tab completion after commands
  without arguments, and selecting a wall while in gamemaster mode.
- **Known issues fixed:**
  - WASD key releases are always seen and modifiers reset when focus is lost, so panning no longer "freezes".
  - The total-length marker is no longer added to the marker list on every repaint (a leak in Java).
  - Tile selections no longer get lost after they scroll off screen.
- **Keyboard cursor:** moving it past the window edge scrolls the view.
- **`:c icon`** applies the new image cropped to a circle, as with newly created characters. It no
  longer swallows the arguments that follow it.
- **Sizes** follow Tales of Honor (-2 Wee to 4 Gigantic, Normal = 1) instead of the Java version's D&D sizes, and
  characters may share a tile while their bulk fits (5 per tile). Selection follows characters, not tiles.
- **Deleting entities** also removes them from initiative and clears stale selection highlights.
- **Initiative order:** the first `:i next` starts with the highest roller (Java skipped them), removing
  the current character passes the turn to the next one in order (Java skipped that one too), and
  adding characters mid-round keeps the turn with the same character.
- **`:` shortcut** only fires while the console is hidden, so typing `:` inside a command no
  longer wipes the line.
- **Tool icons:** `move.png`, `length.png` and `line.png` in the Java project are actually JPEG files
  with a `.png` extension (Java's ImageIO accepted them). The copies in `resources/` were converted to real PNGs.
  User-selected images must be real PNG files.
