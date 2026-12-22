# GM controls

The complete guide to every control and command in Tales of Honor. Players only need
[playercontrols.md](playercontrols.md).

Contents:
1. [Getting started](#1-getting-started)
2. [Hosting a session](#2-hosting-a-session)
3. [Camera and view](#3-camera-and-view)
4. [Selecting](#4-selecting)
5. [Copy and paste](#5-copy-and-paste)
6. [The tile menu and the action menu](#6-the-tile-menu-and-the-action-menu)
7. [Tools: measure, line, area, cone, drag, walls, delete, levels](#7-tools-measure-line-area-cone-drag-walls-delete-levels)
8. [Background and grid](#8-background-and-grid)
9. [Walls and levels](#9-walls-and-levels)
10. [Waypoints and going to a tile](#10-waypoints-and-going-to-a-tile)
11. [Characters](#11-characters)
12. [Moving characters and actions](#12-moving-characters-and-actions)
13. [Initiative](#13-initiative)
14. [Dice](#14-dice)
15. [Managing players](#15-managing-players)
16. [Saving and loading](#16-saving-and-loading)
17. [Display and settings](#17-display-and-settings)
18. [Keyboard-only play](#18-keyboard-only-play)
19. [The console](#19-the-console)
20. [Command-line options and environment variables](#20-command-line-options-and-environment-variables)
21. [What players can and cannot do](#21-what-players-can-and-cannot-do)

## 1. Getting started

Everything in this guide can be done with the mouse, and most of it with the keyboard too (section 18). Each part
starts with the buttons, menus and keys. The console command that does the same follows it ("**Or type:**"). You
need the console (section 19) only to quit: `:q`.

### The start screen

The game opens on a start screen: **Play** (or Enter / Esc) goes to the map, **Host a table…**
and **Join a table…** open the dialogs below, **Load a table…** opens the load dialog, **Settings…** the Settings dialog (section 17). There is no Quit button:
type `:q` in the console (`:` opens it). Scripts (`--exec`) start on the map unless `--start-screen` is given.

### The toolbox

The toolbox is the strip on the left: **☰** (the menu, below) at the top, then the tools, and the die
button (section 14) and the log button (below) at the bottom.

### The ☰ menu

The top square of the toolbox (☰) opens the menu; clicking ☰ again closes it. Click a group to see its entries
beside it, then click an entry: it runs and the menu closes. A press outside the menu or a right click closes it
without running anything. Esc closes the open entries, a second Esc the menu. A greyed-out entry says why when
hovered.

| Group | Entry | Does the same as |
|---|---|---|
| File | Save / Save as… / Load… | `:save` / the save dialog / `:load` (section 16) |
| Session | Host a table… / Join a table… | `:host` / `:join` (dialogs, section 2) |
| Session | Players… | the Players panel (section 15) |
| Session | Show the join code / Stop hosting… / Leave the table… | the Host dialog / `:unhost` / `:leave` (they ask first) |
| Table (only for you) | Delete all characters… / Delete all walls… | `:c delete` / `:w delete`, but they ask first (sections 11 and 9) |
| Table (only for you) | Background picture… / Remove the background / Switch to pointy (flat) hexes (unstable) | `:b` / no background for everyone (no command) / `:g` (section 8) |
| Table (only for you) | Turn on / off GM mode (free moves) / Turn on / off test mode | `:gm` (section 12) / `:tm` (section 12, **Test mode**) |
| Table (only for you) | Initiative: add everyone / Initiative: add the selection | `:i` / `:i add` (section 13; then the initiative strip) |
| View | Show / Hide the log | the log button (section 1) |
| View | Dice tray / Close the dice tray | the die button, `:r` (section 14) |
| View | Hide / Show the HUD | `:hud` |
| View | Show / Hide tile coordinates | `:d` |
| View | Show / Hide levels | L, `:lv view` (section 9, **Levels**) |
| View | Show / Hide the height tint | `:lv tint` (section 9, **Levels**) |
| View | Parties… | the Parties panel, `:party` (section 11, **Parties**) |
| View | Waypoints… | the Waypoints panel with Go to, `tp` (section 10) |
| View | Settings… | the Settings dialog (section 17) |
| Help | Controls… | the Controls help (F1, below) |

### Questions

When the game asks a yes/no question, a **Question** card appears at the top right of the window (under the session
chip while you host, section 2) with **No** and
**Yes** (the question without its "(y/n)"). Click one, or press **Y** or **N** (console closed, no text field
focused). The card has no ✕ and doesn't block the map.

### The log and pop-up messages

The bottom square of the toolbox (three lines) opens the **log view**: the last five log
lines at the bottom of the window, without the input line. The mouse wheel over it scrolls the log; the keys keep
controlling the map. Click the square again to close it (it has a blue outline while open). Opening the console
shows the console instead.

While the log isn't on screen (log view closed, console closed or its log hidden with Alt + Enter), every new log
line pops up for 4 seconds above the HUD (unless **Pop-up messages** is Off in the Settings dialog, section 17).
At most four are shown, the newest at the bottom. A long one wraps to two
lines and is cut after that. Opening the log view or the console clears them.

### The Controls help

**F1** (console closed, no dialog open) or ☰ → Help → **Controls…** opens a short summary of the controls with the
pages Map, Characters, Actions, Tools and Console. Click a page name to switch. **Close**, Esc, Enter or ✕ close it;
it opens on the page shown last. This guide and playercontrols.md have the full lists.

## 2. Hosting a session

**The Host dialog** (start screen, or ☰ → Session → Host a table…): your name (default `GM`), **Players join**:
**Relay** (through the relay server, no router setup) or **Direct** (`--direct`: straight to this computer), then
**Host** (Enter). While it connects it says "Connecting…", then shows the join code (also copied to the clipboard)
with **Copy code** and **Close**; for direct hosting it also shows the port and router result the log shows. If
hosting fails, the form stays and the messages say why. Host is greyed out without a name; ☰ → Session → Host is
greyed out while you host ("You are already hosting") or are at a table.

**The session chip.** While you host, a small button in the top right corner shows "Hosting · connecting…", then
"Hosting · 3 players" (players: "At the table as Bob · 3 players"; while joining "Joining…"). Click it for **Players…** (section 15), **Show
the join code** (the Host dialog with the code, Copy, and for direct hosting the router result) and **Stop
hosting…**, which asks "Stop hosting? Everyone leaves the table; they keep a copy of it." before `:unhost`. The same
entries are in ☰ → Session (greyed out with "You are not hosting" / "No join code yet" when they can't be used).
A question card opens under the chip.

**The Join dialog** (start screen, or ☰ → Session → Join a table…) is the players' `:join`: the join code and their
name, then **Join**. It closes once they have joined; if joining fails it says why ("Could not join: …", the same
text as the log). Cancel while joining stops it. A player leaves with the chip's **Leave the table…** (or ☰ →
Session), which asks "Leave the table? Your table becomes an unsaved copy of the GM's." before `:leave`. ☰ → Session → Join is greyed out
while you host ("Stop hosting first (:unhost)") or are at a table ("You are already at a table").

Each time you host (the dialog or `:host`) there is a new code, so old codes stop working. Players need the same
version of the game as you; otherwise they get "The host runs a different version of ToH". Up to 32 players can
join. A joining player's table is replaced by yours. Your table changes are sent to everyone right away, and loading a
table (☰ → File → Load… or `:load`) sends the new table to all players.

**Or type:**

| Command | Action |
|---|---|
| `:host [name]` | Host this table through the relay. The join code is copied to the clipboard and shown in the log. Your name defaults to `GM`. |
| `:host --direct [name]` | Host without the relay: players connect straight to this computer (TCP port 41234). The game tries to open the router port; the log says if that failed (then forward the port by hand or use a VPN such as Tailscale). |
| `:unhost` | End the session. Players keep a copy of the table. |

## 3. Camera and view

| Input | Action |
|---|---|
| Mouse wheel | Zoom at the mouse position |
| W A S D | Move the view; hold Shift = fast, Ctrl = medium, Alt = stop |
| Drag tool (Alt + X), hold the right mouse button and drag | Move the view with the mouse |
| `tp <row> <col>` | Centre the view on a tile (see [section 10](#10-waypoints-and-going-to-a-tile)) |
| `:d` | Debug mode: shows the tile coordinates `[row|col]` at the mouse |
| L | Show / hide the level of every area (section 9, **Levels**) |

Camera, zoom and theme are stored in save files but don't count as unsaved changes.

## 4. Selecting

| Input | Action |
|---|---|
| Left click | Select a tile and the entity on it (click again to deselect). On a tile several characters share, click the picture you mean |
| Ctrl + left click | Add tiles / entities to the selection |
| Ctrl + left drag | Select every tile the mouse passes over |
| Ctrl + A | Select all entities |

Many commands act on the selection: `:c` (edit characters), `:w` (walls on the selected tiles), `:i add`,
`:i remove`, Ctrl + C.

## 5. Copy and paste

| Input | Action |
|---|---|
| Ctrl + C | Copy the selected entities |
| Ctrl + V | Paste them at the tile under the mouse, in the same arrangement. Each paste is relative to the previous one, so pasting repeatedly makes a row. |

Pasted characters keep their name, HP, attributes and party but have no owner.

## 6. The tile menu and the action menu

### The tile menu

With the Drag tool (the tool selected at start), **right click** a tile without moving the mouse (moving more than
a few pixels is a drag): a ring menu opens around that tile. It stays on the tile when the view moves, and moves
inside the window near the edges.

| Input | Action |
|---|---|
| Left click an entry | Use it. The menu closes. |
| Left click an entry with a small triangle | Open its submenu: the ring shrinks into an inner ring, the submenu's ring opens around it, and the entry that opened it stays highlighted. A submenu with only one entry never opens: its place shows that entry and does it |
| Left click a switch (a block's directions) | Switch it on (filled) or off; the menu stays open |
| Left click the centre | On the first ring: the menu's main action. In a submenu: back one level |
| Left click the highlighted entry in the inner ring | Back one level |
| Left click another triangle entry in the inner ring | Switch the outer ring to that submenu |
| Hover an entry | Its name; a greyed-out entry can't be used right now and says why |
| Esc, a left click outside, or a right click on the menu or its tile | Close the menu |
| Right click another tile | Close the menu and open it on that tile |

On a character you control (you: every character; players: their own) the menu is the character's action menu
(below). The menu of a tile without a character (an empty tile or a wall), clockwise from the top, has **Centre
the view here**, **Roll dice…** (opens the dice tray, section 14), **Create character** (greyed out on a wall:
"Needs an empty tile"; it starts the creation steps with that tile, section 11), **Delete the wall…** (greyed out
without a wall: "No wall here"; it deletes the wall on that tile after asking, section 9) and **Make a waypoint
here…** (names a waypoint on that tile, section 10). Players see only the first two. On a character they don't
control, players get **Character sheet** (greyed out unless they share a party with it: "Not in a party with your
characters"), **Claim (ask the GM)** (greyed out when it has an owner: "It already has an owner") and **Centre the
view here**; you control every character, so you get its action menu instead. These two menus have no centre
button. While the menu is open, a left click never reaches the map (outside
the menu it only closes it), and the mouse wheel and the pointer over the menu don't either. Keyboard: Right Shift +
Enter opens it on the cursor's tile (section 18).

### The action menu

Right click a character you control. If several share the tile, the menu is for the selected one, else the one
whose turn it is, else the first. While a declared move waits, it opens both on the token and on the faded copy.
Its four entries, clockwise from the top (Minor action at the top, Take back on the right, Mental action at the
bottom, Major action on the left):

| Entry | Color | What it holds |
|---|---|---|
| Minor action | gold (#84672B) | **Move** (Step, Sprint), **Interact** (Recover), **Instant** |
| Take back | grey (#5E5E5E) | takes back the character's last declaration (see **Rounds** in section 13) |
| Mental action | violet (#80537E) | **Attack**, **Interact**, **Instant** |
| Major action | blue (#355C85) | **Move** (Walk, Run, Crawl), **Attack** (Test attack), **Block** (Test block, Test block range 1), **Dodge** (Dodge), **Interact** (Full Recover) |

Major, Minor and Mental action hold their actions by the rulebook's type, one submenu per type the rulebook has for
them, clockwise from the top in the order above. A type without an action yet is greyed out ("Nothing to choose
here"), so for now every type in Mental action is. A type with only one action never opens: its place shows that
action and starts it (Major's Attack is Test attack, its Dodge is Dodge, its Interact is Full Recover; Minor's
Interact is Recover).

The move and recover actions, attacks, blocks and their rules are in section 12. The centre button closes the menu.
The character sheet opens from the HUD's tab (section 11); you delete a character with the Delete tool (section 7).

## 7. Tools: measure, line, area, cone, drag, walls, delete, levels

Choose a tool by clicking it in the toolbox on the left, or with these shortcuts. Tools use the **right** mouse
button.

| Shortcut | Tool | Use |
|---|---|---|
| Alt + X | Drag | Hold the right mouse button and drag to move the view; a right click without moving opens the tile menu, on a character the action menu (section 6) |
| Alt + S | Measure | Right click to start, right click to finish; several measurements add up (5 ft per tile, total shown at the mouse). Finishing on the start point clears all measurements. |
| Alt + V | Line attack | Right click the start; the line follows the mouse and highlights the tiles it hits |
| Alt + A | Area attack | Right click the centre; the radius follows the mouse |
| Alt + C | Cone attack | Right click the tip; the cone points to the mouse. Shift + mouse wheel changes its angle. |
| Alt + D | Delete (only you) | Right click a character or a wall: asks "Delete Mao?" or "Delete the wall on [3\|4]?" (**Delete** / **Cancel**) first. On a tile several characters share, right click the picture you mean. On an empty tile the log says "Nothing to delete here". Players don't have this tool. |
| Alt + W | Walls (only you) | Right click or right drag paints walls with the wall picture on every tile the mouse crosses (one change when you let go; tiles with a wall are skipped). Shift + right click / drag erases the walls instead. The faded picture (green outline) or a red outline shows the stroke. Esc or a left click cancels it; Esc without a stroke goes back to the Drag tool. A strip beside the toolbox shows the picture and **Change picture…** (a PNG, cut to a hexagon like `:w`). Without a picture the first right click asks for one. Players don't have this tool. |
| Alt + L | Levels (only you) | Right click or right drag sets every tile the mouse crosses to the strip's level (**Set**) or raises it by one (**Raise / lower**); Shift + right drag sets it back to 0 / lowers it by one. Ctrl + right click picks up a tile's level. While the tool is selected, every area that shares a level shows its number. The strip beside the toolbox has the mode, the level (**−** / **+**, or Shift + mouse wheel) and a short help. Esc or a left click cancels a stroke; Esc without one goes back to the Drag tool. Section 9, **Levels**. Players don't have this tool. |

Hold Ctrl while aiming to aim at the exact mouse position instead of a tile's middle. Switching tools removes the
current attack and any unfinished measurement. In a session everyone sees your selection, measurements and attacks
in your color (the GM is gold), and where you plan to move: the dashed way and the footprint while you hold Shift
(section 12) or choose a move action's tile.

## 8. Background and grid

☰ → **Table** → **Background picture…** (as `:b`), **Remove the background** (for everyone; greyed out without one:
"No background"), and **Switch to pointy hexes (unstable)** / **Switch to flat hexes (unstable)** (as `:g`).

**Or type:**

| Command | Action |
|---|---|
| `:b` | Choose a background image (file dialog) |
| `:b <file.png>` | Only in the console: use that file as the background |
| `:g` | Switch between flat and pointy hexagons (unstable) |

While you host, a big picture takes a few seconds to prepare ("Preparing the background for the players..."). You can
go on meanwhile; it then appears for everyone at once. New character and wall pictures wait the same way, but only
briefly.

## 9. Walls and levels

### Walls

Paint them with the Walls tool (Alt + W, section 7). The picture you last gave `:w` or **Change picture…** is the
one it paints with; it isn't saved. Pictures over 1024×1024 pixels are shrunk to fit.

**One wall:** right click it with the Delete tool (Alt + D, section 7), or right click it with the Drag tool and
choose **Delete the wall…**; both ask "Delete the wall on [3|4]?" (the menu entry is greyed out without a wall: "No
wall here"). **All of them:** ☰ → **Table** → **Delete all walls…** ("Delete all 40 walls?";
greyed out without walls: "No walls").

**Or type:**

1. Select the tiles (Ctrl + click / Ctrl + drag).
2. `:w` and choose an image in the file dialog.

`:w delete` (also `:e delete`) deletes **every wall on the table**. Unlike **Delete all walls…**, `:w delete` doesn't
ask.

### Levels

A level is the height of the ground on a tile (the rulebook's level indicators: about 1–2 m per level). Every tile
starts on level 0. Levels go from −99 to 99. They are saved with the table, everyone at the table sees them, and
changing them counts as an unsaved change.

**The lines:** where a tile is lower than its neighbour, the lower tile gets one line per level along their shared
edge (at most six), each one further in. A one-level step shows one line, a cliff of three levels three lines close
together. The lines are always on the lower side. Everyone sees them.

**The Level tool** (Alt + L, only you, section 7):
- **Set:** right click or right drag puts every tile the mouse crosses on the level in the strip (**−** / **+**, or
  Shift + mouse wheel). Shift + right drag puts them back on level 0. Ctrl + right click a tile takes its level
  (the log says "Level brush: 2") and switches to **Set**.
- **Raise / lower:** right drag raises each tile it crosses by one level, Shift + right drag lowers it by one.
- While you drag, the lines and numbers already show the new levels. When you let go, they change for everyone at
  once.
- While the tool is selected, every area of tiles sharing a level shows that level once, in a dark box.

**Without the tool** (also for players):
- **L**, or ☰ → View → **Show levels** / **Hide levels**: the same numbers, one per area.
- ☰ → View → **Show the height tint** / **Hide the height tint**: higher tiles lighter, lower tiles darker.

Levels mark the map; they don't change moving, ranges or attacks.

**Or type:**

| Command | Action |
|---|---|
| `:lv` | The level of the selected tile ("Level of [3\|4]: 2") or tiles ("The 5 selected tiles are on levels 0 to 2"); without a selection: "Select tiles first" |
| `:lv <n>` | Only you: put the selected tiles on level n ("5 tiles are now on level 2"); −99 to 99, 0 = the ground. Outside that: "Levels go from -99 to 99" |
| `:lv view [on\|off]` | Show / hide the level numbers (as L); no argument switches |
| `:lv tint [on\|off]` | Show / hide the height tint; no argument switches |

## 10. Waypoints and going to a tile

☰ → View → **Waypoints…** lists them (`Camp [3|7]`, 8 per page, `<` / `>`). Click one to centre the view on it;
**Delete** beside it asks "Delete the waypoint Camp?". **Go to** takes a row and a column (Enter = Go). To make one,
right click a tile without a character and choose **Make a waypoint here…**: type a name and **Create**; an
existing name says **Move** and moves that waypoint there. "waypoint" and "wp" can't be names.

Players can jump to waypoints (with the Waypoints panel, Go to or `tp`) but not create or delete them.

**Or type:**

| Command | Action |
|---|---|
| `tp <row> <col>` | Centre the view on a tile. Also accepts `row,col`, `row|col` and `[row|col]` (as debug mode shows). |
| `tp <name>` | Centre the view on a waypoint |
| `tp waypoint` | List the waypoints (`wp` works instead of `waypoint`) |
| `tp waypoint create <name> [row col]` | Create a waypoint, or move an existing one. Without coordinates it uses the last selected tile, else the middle of the screen. |
| `tp waypoint delete <name>` | Delete a waypoint |

## 11. Characters

### Create

**In the bar.** With no character on the board, the bar at the bottom shows **+ Create character**. The small
**+** box at the bottom left of the bar starts the same steps; it is always there for you (players never see it)
and hides while you create. In the tile menu of an empty tile (right click, Drag tool) **Create character** starts
them with that tile already chosen (while you are creating one, that starts over: the draft is dropped). The
steps are shown inside the bar; the tab says `New character · 2/5`.

| Step | What you do |
|---|---|
| 1 Name | Type it (1 to 32 bytes; typing past 32 does nothing). Enter = Next, Ctrl + V pastes (line breaks become spaces). The field gets the focus when the step opens; while it has it, keys go to it, not to the map (W A S D don't move the view, `:` doesn't open the console; Ctrl + Enter and Alt + Enter still work). Esc, a click elsewhere or any right click takes the focus away. |
| 2 Size | Wee to Gigantic; Normal is chosen. Hover a size for its tiles and bulk, e.g. "Huge: 3 tiles in a triangle, bulk 3", "Gigantic: 7 tiles, bulk 5 centre, 3 around". |
| 3 Attributes | STR, AGI, COG, SPI with − / +, −2 to 3; the line below shows Max HP, Stamina, Speed, Initiative and ET (the Evasion Threshold, always 3 for a new character; see **Attributes**) |
| 4 Picture | **Choose picture…** opens the PNG dialog; the preview shows the round cut |
| 5 Summary | The picture with `name · size` beside it and the stats below, e.g. `STR 1 AGI -1 COG 0 SPI 0 · HP 15 · Stamina 7 · Speed 2 · Initiative 0 · ET 3`. **Place** (see below); started from the tile menu the button is **Create** and puts the character on that tile at once (no room check). |

**Cancel** is on every step ("Character creation cancelled"); **< Back** (from step 2 on) keeps what was entered.
**Next** is greyed out until there is a name and a picture; hovering it says "Give the character a name" or
"Choose a picture first".

**Placing.** After **Place** the log says `Click a tile to place Mao (Esc: back)` and the bar shows its normal
content again. The picture follows the mouse, its tiles green where it fits (see **Sharing tiles**) and red where
not. Left click a green tile to place it; on a red one the log says "No room on that tile". Esc, or a right click
without moving, goes back to the summary (from there **Cancel** stops). The camera still works (W A S D, the mouse
wheel, and a right drag with the Drag tool), the arrow keys move the keyboard cursor and the picture with it (Enter
places it there, see section 18), and clicks on the toolbox still choose tools.

Your new character has full HP and stamina and no owner; give it away with the character sheet's **Owner** (or
`:c owner`), put it into a party with its **Party** (or `:c party`). A player's character made this way comes to you
as a yes/no question (see section 15).

Character pictures over 1024×1024 pixels are shrunk to fit (players' to 512×512).

**Or type:** `:c [stats]` with no character selected creates one, then opens a file dialog for its image (PNG). It
is placed on:
- the selected tile, if exactly one is selected;
- every selected tile, if several are selected (a question card asks first: "Create 3 characters, one on each selected tile?");
- otherwise the tile under the mouse.

Stats can be given right away, e.g. `:c name Mao size 3 str 1 agi 2` or
`:c name Mao maxhealth 30 maxstamina 9 speed 6 initiative 2`. Attributes fill in the stats they give unless you give
those too. Without `size` a character is Normal (1).
**Set a speed:** a new character without `agi` or `speed` has speed 0 and cannot move.

### The character sheet

Click the HUD's tab (the character's name; its hover text ends in "Click: character sheet"), or choose **Character
sheet** in the tile menu of a character you don't control (players). A card
opens at the right edge of the map (it doesn't block it) with the picture, `Mao · Normal`,
`Owner: anna · Party: Heroes` (or `· No party`) and `HP 14/20 (Injured) · Stamina 6/9`, and:

| Field | Same as |
|---|---|
| Name | `:c name` |
| Size (hover: tiles and bulk) | `:c size` |
| STR, AGI, COG, SPI (− / +, −10 to 10) | `:c str` … |
| Max HP, Max stamina | `:c maxhealth`, `:c maxstamina` |
| Speed, Initiative, ET | `:c speed`, `:c initiative`, `:c evasion` |
| **Change picture…** (at once) | `:c icon` |
| **Delete…** (asks first) | deleting one character (**Delete**, below) |
| **Change HP…**, **Change stamina…** (at once) | the HP / stamina popup (see **Names, current HP and stamina**) |
| **Conditions (n)…** (at once) | the Conditions card (see **Conditions**) |
| Owner (**Players…**: a list of the players and **Nobody (GM)**; empty = nobody) | `:c owner` |
| Party (**Parties…**: the existing parties and **No party**; empty = no party) | `:c party` |

**Players…** lists up to 11 players at the table (`anna · blue`) and **Nobody (GM)**; choosing one fills the
Owner field, which waits for Apply like the others (offline the list says "Nobody else is at the table"). Apply
checks a typed owner first: "Player names are 1 to 24 bytes long, without spaces".

Changes wait for **Apply** (or Enter in a field); **Revert** drops them, and the line above the buttons says
"Changes not applied yet". Fields you didn't change keep showing the character's current values; a changed
attribute also changes the stats it gives there (STR → Max HP, AGI → Max stamina and Speed, COG → Initiative),
unless you typed those too, the same rule as `:c`. Apply checks the numbers first ("Speed is a whole number from 0
to 1000", "ET is a whole number from 0 to 99", …) and then sends one change; the log shows the usual lines. Closing
the sheet (✕, Esc) or opening another character's with unapplied changes asks "Discard the changes to Mao?" (**Keep
editing** / **Discard**). The sheet edits one character; for several at once use `:c`. It closes when its
character is deleted.

Players get the sheet of their own characters (no Owner row) with only the **Name** field, **Change HP…** / **Change stamina…**
/ **Conditions…** (and **Revert** / **Apply**) and the stats as text, and the sheet of their party members' characters read-only
(**Conditions…**, which only lists them, and **Close**). In the tile menu of a
character they can't see, **Character sheet** is greyed out: "Not in a party with your characters".

### Edit

**Or type:** select one or more characters (only in the console: several at once), then:

| Command | Short | Action |
|---|---|---|
| `:c size <n>` | `sz` | Size class of Tales of Honor, see the table below |
| `:c maxhealth <n>` | `h` | Maximum health |
| `:c maxstamina <n>` | `ms` | Maximum stamina; 0 (the default) means the character has no stamina |
| `:c speed <n>` | `s` | Movement range in tiles (5 ft each), at most 1000 |
| `:c initiative <n>` | `in` | Initiative stat |
| `:c evasion <n>` | `et` | Evasion Threshold for dodges, 0 to 99 ("Evasion Threshold goes from 0 to 99"); new characters have 3. Only on selected characters: with nothing selected it says "Select the characters first (new characters start with ET 3)" |
| `:c icon` | `ic` | Choose a new image |
| `:c owner <player>` | `ow` | Give the characters to a player (by their name) |
| `:c owner none` | | Take them back: only the GM controls them |
| `:c str <n>` | | STR; sets max HP to 12 + 3 × STR |
| `:c agi <n>` | | AGI; sets max stamina to 8 + AGI and speed to AGI + 3 (at least 2) |
| `:c cog <n>` | | COG; sets initiative to COG |
| `:c spi <n>` | | SPI (sets nothing yet) |

Several can be combined: `:c speed 6 owner Bob`.

**Attributes.** Characters have the four attributes of Tales of Honor, −10 to 10 with `:c` ("Attributes go from
-10 to 10"); in the creation steps and in a player's request for a new character −2 to 3. Changing one
recalculates the stats it gives; a stat given by hand in the same command wins (`:c str 1 maxhealth 40` = STR 1,
max HP 40) and holds until that attribute changes again. Full HP and stamina stay full. The log shows e.g.
`Mao: STR 1 -> 2, max HP 15 -> 18` or `Mao: AGI 0 -> 1, max stamina 8 -> 9, speed 3 -> 4`. Older saves load with
all attributes at 0. Only you change the attributes of existing characters; a player's `:c str` on a selection says
"Only the GM can do that". Hover the HUD's tab to see a character's COG and SPI.

Sizes:

| Size | Name | Tiles | Bulk per tile |
|---|---|---|---|
| -2 | Wee | 1 | 0 |
| -1 | Tiny | 1 | 1 |
| 0 | Small | 1 | 2 |
| 1 | Normal (the default) | 1 | 3 |
| 2 | Big | 1 | 4 |
| 3 | Huge | 3, a triangle | 3 |
| 4 | Gigantic | 7, a tile and its six neighbours | 5 in the centre, 3 on the edges |

**Sharing tiles:** as in Tales of Honor, a tile holds 5 bulk, so characters can share one while their bulk adds up
to 5 or less (a Normal and a Small, two Smalls and a Tiny, any number of Wee). Walls fill their tile. Characters on
a shared tile are drawn side by side inside it; the selected one gets a blue circle.

Saves from older versions used other sizes; they are converted when loaded so every character keeps its
footprint (old large → Huge, old huge and gargantuan → Gigantic).

### Names, current HP and stamina

Click the HUD's HP bar ("Click: change HP") or stamina bar ("Click: change stamina"), or **Change HP…** /
**Change stamina…** in the character sheet (Change stamina… is greyed out without a stamina stat:
"No stamina"). A popup asks for a number, e.g. `Mao: HP 14/20` (Enter = Damage / Spend):

| Button | HP | Stamina |
|---|---|---|
| red | **Damage**: `:c damage` | **Spend**: `:c spend` |
| green | **Heal**: `:c heal` | **Recover**: `:c recover` |
| grey | **Set**: `:c hp` | **Set**: `:c stamina` |

The buttons are greyed out until the field holds a whole number ("Type a whole number"); Damage, Heal, Spend and
Recover need 0 or more ("Damage and heal take 0 or more"). A button applies the change to that one character and
closes the popup; a press outside it closes it without a change, and so does Esc (the field has the focus when the
popup opens: the first Esc takes it away, the second closes the popup). Players can use it for their own
characters; on a party member's bar the buttons are greyed out ("Not your character").

- You can change the name, HP and stamina of any character. Players can change them for their own characters.
- HP goes from max HP down to −max HP, as in Tales of Honor:
  - Healthy at ½ max HP or more;
  - Injured at 1 or more;
  - Dying at 0 or below;
  - Critical below −½ max HP;
  - dead at −max HP.
- After each change your log shows the result, e.g. `Mao: 14/20 -> 10/20 (Injured)`.
- `damage` and `heal` add to the current HP, so changes from several people at once add up. HP and stamina values
  go from -1,000,000 to 1,000,000 (max stamina from 0), and one command takes at most 8 HP or stamina changes.
- A character at full HP stays at full HP when you change its max HP.
- **Stamina:** a character with max stamina above 0 has a stamina stat, as in Tales of Honor.
  - `spend` is refused with "Not enough stamina" if the result would be below 0. If several characters are selected
    and any of them can't pay, nothing is spent. The host checks it, so two people spending at once can't get past 0.
  - `recover` stops at the maximum.
  - Only `:c stamina <n>` can set it below 0.
  - At 0 or below the character is exhausted: its name shows "(exhausted)" and the log line ends with " (exhausted)".
  - The log shows e.g. `Mao: stamina 9/9 -> 6/9`.
  - A character at full stamina stays full when you change its max stamina.
  - Players can also give `maxstamina` in a request for a new character; the GM's question shows " ST n".
- **HUD** at the bottom centre of the window (see [section 17](#17-display-and-settings)). It shows one character:
  - the selected one; if several are selected, the oldest, and the tab says `+N` for the others;
  - with nothing selected, a player sees their own oldest character; you see none (the bars stay empty).
  - A player's HUD shows characters they own and characters in a party with one of theirs (see **Parties**); if
    they select anyone else's, it still shows their own.
  - The tab above the panel shows the name, with "(dead)" at −max HP or "(exhausted)" at 0 stamina or below.
    Its ✕ clears the selection.
  - A red HP bar with `current/max` and a line in the middle where the character becomes injured. Left of its
    frame is the zone below 0 HP: while the character is dying the red fill grows into it from the frame's left
    edge, and a tick in its middle shows where the character becomes critical. Click it to change the HP (see
    above).
  - Beside the HP bar the character's STR (left) and AGI (right); hovering the tab shows its COG and SPI
    (`COG 0 · SPI 0 · Click: character sheet`), and clicking it (not its ✕) opens the character sheet (see **The
    character sheet**).
  - Under it a green stamina bar with `current/max`, if the character has max stamina (below 0 it grows to the
    left in the same way). Click it to change the stamina.
  - Under the bars, up to four of the character's conditions (see **Conditions**), oldest first: red for harmful
    ones, green for beneficial ones, grey for the others, e.g. `Hungry 2` or `Mad →` (long names are cut: `Stable
    Foote… 2`); `+2` stands for the rest. Hovering one shows all of it (`Mad → Bob · Click: conditions`); clicking
    any of them opens the Conditions card.
  - With no character to show at all (you: none on the board; a player: none of their own) the tab says "No
    character" and the panel shows **+ Create character** instead (see **Create**); a player's waiting requests
    for new characters show under it as `Waiting for the GM: Mao`.
  - When HP or stamina changes, the bar slides to the new value; a loss leaves a lighter part for a moment that
    shows how much was lost.

**Or type:**

| Command | Short | Action |
|---|---|---|
| `:c name <name>` | `nm` | Name the selected characters, or the new one when creating. Use quotes for spaces: `:c name "Mao Clausewitz"`. 1 to 32 bytes. |
| `:c hp <n>` | | Set current HP |
| `:c damage <n>` | `dmg` | Lower current HP by n |
| `:c heal <n>` | | Raise current HP by n |
| `:c stamina <n>` | `st` | Set current stamina (can go below 0, down to −max) |
| `:c spend <n>` | | Lower current stamina by n; refused if it would go below 0 |
| `:c recover <n>` | | Raise current stamina by n, up to the maximum |

- `hp`, `damage`, `heal`, `stamina`, `spend`, `recover`, `name` and `party` on a selection without characters say "Select the characters first".
- `stamina`, `spend` and `recover` on a character without max stamina say "<name> has no stamina; give it some with
  :c maxstamina <n>".

### Conditions

Conditions are Tales of Honor's states such as Hungry 2 or Prone. A condition has a value (Hungry 2) or is just
there (Prone), and some point at another character (Mad → Bob). They are a record for the table: the game doesn't
apply their effects. The game has the rulebook's conditions (the ones not marked WIP):

| Kind | Conditions |
|---|---|
| a value | Bleeding, Burning, Confused, Drunk (the value is the stage), Falling, Fatigued, Focused, Grappled, Hungry, Off Balance, Resilient, Slowed, Stable Footed, Stumbling, Stunned, Weakened |
| just there | Dying, Emaciated, Exhausted, Fed, Prone, Sinking, Starving, Surprised |
| points at a character | Fortified and Frightened (a value), Mad (just there) |

Opposing conditions (they cancel each other): Confused – Focused, Focused – Frightened, Frightened – Mad, Fed –
Hungry, Fed – Emaciated, Off Balance – Stable Footed, Prone – Stable Footed, Fortified – Slowed, Fortified – Weakened.
The HUD colours them by effect: Falling, Prone and Sinking are neutral (grey), Fed, Focused, Fortified, Resilient
and Stable Footed beneficial (green), the others harmful (red).

**Conditions (n)…** in the character sheet, or a click on a condition on the HUD, opens the **Conditions** card of
that character: `Mao: Hungry 2, Mad → Bob` (or `Mao: no conditions`) and a row per condition, oldest first, with
− / + for its value (1 to 99) and **Remove**. You can change every character's conditions there, a player their own
characters'; a party member's character shows the list only. **Close**, Esc or the ✕ closes the card.

- **Add…** (greyed out at 10 conditions: "A character can have at most 10 conditions") lists the conditions; choose
  one. A popup `Mao gains Hungry` shows − / + for the value (not for a condition that is just there) and **Add**
  (Enter). For a condition that points at a character it lists up to 24 other characters by name instead of
  **Add**: click the one it points at (for the others type `:cd add <condition> to <name>`). **Cancel**, Esc or a
  click outside closes it.
- Gaining a condition follows the rulebook:
  - the same condition again adds its value (up to 99); one that is just there stays once;
  - an opposing condition cancels: the lower value is taken off the higher one, and equal values both go;
  - a condition that is just there cancels one opposing condition completely and is used up; when the character
    already has one that is just there, a gained opposing condition is used up and the other one stays;
  - conditions that point at different characters never cancel each other.
- When a gained condition opposes more than one condition the character has, a question (the card at the top right,
  or `y` / `n` in the console) asks which to cancel first, oldest first: `Mao gains Focused 1: cancel Frightened 1 →
  Bob first? (y/n)`. **No** asks about the next one; the last one needs no question. It asks again while some of the
  gained value is left and more than one condition could take it. While another question is open, nothing happens
  and the log says "Answer the open question first".
- − / + and **Remove** set the value directly and cancel nothing.
- Deleting a character removes every condition that points at it. Conditions are saved with the table; copies
  (Ctrl + C / Ctrl + V) start without any. A save with a condition this version doesn't know loads without it:
  "Left out 1 condition this version doesn't know".

**Or type** (on the one selected character, else "Select one character first" / "Select only one character"):

| Command | Short | Action |
|---|---|---|
| `:cd` | | The selected character's conditions: `Mao: Hungry 2, Mad → Bob` |
| `:cd list` | `l` | Every condition, one line each: the word to type, the name, and what kind it is (`hungry: Hungry (a value)`, `mad: Mad (just there, points at a character)`); the word is the name in lower case with `-` for spaces (`stable-footed`, `off-balance`) |
| `:cd add <condition> [n] [to <character>]` | `a` | Give it, with value n (1 if left out), cancelling and asking as above; `to` and the character's name (spaces allowed) for one that points at a character |
| `:cd set <condition> <n> [to <character>]` | `s` | Set its value without cancelling anything; 0 removes it |
| `:cd remove <condition> [to <character>]` | `r` | Take it away |

Tab completes `list`, `add`, `set`, `remove`, the conditions' words and `to`. The log says:
- `No condition "x" (:cd list shows them)`;
- `Mad points at a character: add to <character>`, `No character named "x"`, `More than one character is named "x"`,
  `Hungry doesn't point at a character`;
- `Fed has no value: leave the number out` (add), `Fed is there (1) or not (0)` (set);
- `The value is a whole number from 1 to 99` (add), `… from 0 to 99` (set);
- after a change, the character's conditions as with `:cd`.

### Parties

The character sheet's **Party** field (empty = no party) and **Parties…**, which lists the existing parties (up to
11, `Heroes (2)`) and **No party** (with none yet: "No parties yet: type a name"); like the other fields it waits for
**Apply**, which checks the name first ("Names are 1 to 32 bytes long"). ☰ → View → **Parties…** (everyone) shows
what `:party` lists, 5 parties per page (`<` / `>`); it follows changes while it is open and closes with ✕, Esc or
**Close**.

- A party is a name on characters; NPCs (characters without an owner) can be in one. A character is in at most
  one party. Names ignore case: "Heroes" and "heroes" are the same party.
- Only you set parties. A player's `:c party` says "Only the GM can do that".
- Your log shows each change, e.g. `Mao: party Heroes` or `Mao: no party`.
- Players see the HUD (HP and stamina) of every character that shares a party with one of their own, when they
  select it. Party members still can't change each other's characters.
- `:party` lists parties in creation order. Players see only the parties their own characters are in. With
  nothing to list it says "No parties" (players: "None of your characters is in a party").
- This only decides what the HUD shows: every player's game receives all HP values.

**Or type:**

| Command | Short | Action |
|---|---|---|
| `:c party <name>` | `pt` | Put the selected characters into a party, or the new one when creating (`:c name Mao party Heroes`). Quotes for spaces: `:c party "Silver Hand"`. 1 to 32 bytes. |
| `:c party` | `pt` | As the last option, with no name after it: take the selected characters out of their party |
| `:party` | | List the parties: `Heroes: Mao (anna), Kiri (ben), Brann (NPC)` |

- The word after `party` is always the name: `:c party size 3` makes a party called "size". Only `party` at the end
  of the line leaves the party; with nothing selected it says "Select the characters first".

### Delete

**One character:** right click it with the Delete tool (Alt + D, section 7), or **Delete…** in its character
sheet: both ask "Delete Mao?" (**Delete** / **Cancel**); the sheet then closes. **All of them:** ☰ → **Table** → **Delete all characters…** ("Delete all 12
characters?"; greyed out without characters: "No characters"). Deleting changes the selection, initiative and
declarations the same way `:c delete` does; `:c delete` itself still doesn't ask.

**Or type:** `:c delete` (or `:c d`) deletes **every character on the table**, not just the selected ones.

## 12. Moving characters and actions

| Input | Action |
|---|---|
| Left click | Select the character; its movement range is shown in green |
| Hold Left Shift | Preview where it would stand and the path |
| Shift + left click inside the green range | Move it there |

**GM mode:** ☰ → **Table** → **Turn on GM mode (free moves)** (**Turn off GM mode (free moves)** while it is on):
a plain left click on any tile moves the selected character there, without range limits. While it is on, a grey
**GM MODE** label shows at the top of the map (only for you).

The green range and the path only use tiles the character fits on (see **Sharing tiles** in section 11), so it can
walk through and stop on tiles other characters leave room on. You can still put characters anywhere: with GM mode,
or by creating them on a tile with `:c` or the tile menu's **Create character**, no bulk is checked.

GM mode only works for the GM (not for joined players). These free moves stay yours during initiative too; players
then move with move actions (below).

**Or type:** `:gm`: Gamemaster mode on / off.

### Move actions (during initiative)

While initiative runs, a character moves with the move actions of Tales of Honor, declared on its turn and carried
out in the resolution phase (see **Rounds** in section 13). **Right click** the
character with the Drag tool: its action menu opens (see **The action menu** in section 6). Choose Major action
or Minor action, then **Move**, then the move:

| Action | Type | Moves | Stamina | Needs |
|---|---|---|---|---|
| Walk | Major | half its speed, rounded up | 0 | |
| Run | Major | its speed | 2 | |
| Crawl | Major | half its speed, rounded up | 2 | |
| Step | Minor | 1 tile | 1 | |
| Sprint | Minor | its speed | 3 | another move action earlier this turn |

The tiles the action can reach light up in its color (Major blue, Minor gold) and the way to the tile under the
mouse is drawn in white. Left click a lit tile to declare the move there; Esc, a right click or a left click
elsewhere cancels ("Move cancelled"). Starting to create a character, or placing one, also ends it (without a log
line). The log shows e.g. `Mao: Walk up to 3 tiles; click where to go (Esc cancels)`, then `Mao declares Run to
[3|7], stamina 6/8` and, when it resolves, `Mao: Run to [3|7]`. In a session the others see the way to the tile under
the mouse dashed in your color, with the footprint at its end, as with the Shift preview.

- Each round a character has one Major and one Minor action; both are free again when its declaring turn starts.
  When the Minor one is used, a Minor action uses the Major one instead.
- A declared move doesn't move the token yet: it stays where it stood, and a faded copy with the way drawn in white
  shows where the move ends (the planned tile). The character's later declarations start from the planned tile, and
  other characters' moves count it there. Its action menu opens on both tiles. The token goes there when the move
  resolves.
- The move goes from tile to adjacent tile, only over tiles the character fits on, like the green range.
- The stamina cost is paid when the move is declared. It needs that much stamina ("Not enough stamina"). At 0 it is
  exhausted, the log says `Mao is exhausted; the turn ends` and the next character in the order declares. A
  character without max stamina pays nothing.
- Speed 0: Walk, Run, Crawl and Sprint are greyed out ("This character can't move (speed 0)"); Step still moves 1 tile.
- Outside initiative the move actions are greyed out ("Only during initiative"); characters move freely then.
  Test mode (below) lifts this and the other requirements.
- Greyed-out actions say why when hovered: "Not this character's turn", "No action of that kind left this turn",
  "Needs another move action first this turn", "Not enough stamina", "Not during the resolution phase".
- The rules hold for you too when you use a move action. Your Shift + click and `:gm` moves stay free and use no
  action.
- Players' Shift + click moves are refused during initiative with "During initiative, move with a move action:
  right click your character".
- Levels, terrain and conditions are not part of the map yet, so Jump, Long Jump, Climb, Swimming, Glide, Hang and
  Turn Around are not in the menu, and nothing checks whether a character is prone or falling.

### Recovering stamina (during initiative)

The **Interact** entries of Minor and Major action are the two personal actions of Tales of Honor that only recover
stamina: Minor action → Interact is Recover, Major action → Interact is Full Recover. Choosing one declares it
(there is no tile to pick); the die is rolled and the stamina recovered when it resolves.

| Action | Type | Effect | Stamina |
|---|---|---|---|
| Recover | Minor | recovers the Stamina Recovery Die, 1d4 | 0 |
| Full Recover | Major | stamina back to its maximum | 0 |

The log shows e.g. `Mao declares Recover` and, when it resolves, `Mao: Recover 1d4 = 3, stamina 5/8` or
`Mao: Full Recover, stamina 8/8`.

- They follow the turn rules of the move actions: only during initiative, on the character's turn, one Major and
  one Minor action per turn, and a second Recover can use the Major action. Recover doesn't count as a move action
  for Sprint.
- Greyed out with "Stamina is already full" at full stamina (when declaring), and with "This character has no
  stamina" for a character without max stamina.
- Stamina never goes above the maximum. From below 0, Recover adds the roll and Full Recover goes straight to the
  maximum.
- In a session your game (the host) rolls the die and everyone sees the roll in the log.

### Attacks (during initiative)

In Tales of Honor an attack hits a **tile**, not a character, in one of four directions. The menu has the framework
for attacks; the only attack in it so far is a placeholder:

| Action | Type | Range | Damage (success / scrape / miss) | Stamina |
|---|---|---|---|---|
| Test attack (placeholder) | Major | 1 | 1d4 / 1 / 0 | 0 |

Choose Major action, then **Attack** (with only Test attack in it, that starts it). The tiles in range light up in the action's color (Major blue,
Minor gold), and the tile under the mouse is drawn stronger. Left click a lit tile: a ring of four directions opens
on it, clockwise from the top:

| Direction | Points at, as seen from the attacker |
|---|---|
| Up | the tiles behind the target, away from the attacker |
| Right | the target's neighbour on the attacker's right, at the same distance (next to an attacker: the one that also borders it) |
| Neutral | the target tile itself |
| Left | the same on the left |

Choosing a direction declares the attack; it hits when it resolves. Esc, a click outside the ring or a right click
closes the ring and goes back to choosing a tile; then Esc, a right click or a left click outside the range cancels
("Attack cancelled"). The log shows e.g. `Mao: Test attack, range 1; click the tile to attack (Esc cancels)`, then
`Mao declares Test attack on [4|7] up` and, when it resolves, `Mao: Test attack on [4|7] up` and one line per
character hit: `  Bob: success, 3 damage, HP 7/10 (Injured)`.

- Every character on the tile at some point of the round is hit, allies too (see **Rounds** in section 13; one that
  only passes the tile in the middle of a move gets at least a scrape). An empty tile gives `..., nobody there`. A
  character without max HP takes no damage (`3 damage (no HP)`). HP can go below 0, down to −max HP, as with
  `:c damage`.
- Each attack succeeds, scrapes or misses for each character: against a block on the tile or a dodge (below) it can
  scrape or miss, otherwise it succeeds. The log then says e.g.
  `Mao: Test attack on [4|7] up, AV 0 against a block of BV 2` and `  Bob: miss, 0 damage, HP 10/10 (Healthy)`; an
  attack in a direction the block doesn't cover adds ` in other directions` and succeeds.
- The range counts tiles in a straight line from the attacker's nearest tile (big characters attack from the tile
  closest to the target), where the attacker is at that point of its declarations. Walls don't block it yet, and a
  character can't attack its own tiles.
- The attack uses its Major or Minor action and its stamina when it is declared, like the move actions (same turn
  rules; a Minor attack can use the Major action). Using up the last stamina ends the declaring turn.
- The attacked tile gets a red mark for everyone: an arrow in the attack's direction, a ring for neutral. It is
  hollow (an outlined arrow, a thin double ring) while the attack waits for the resolution, and solid once it
  resolved. The marks stay until the next round's declaration starts, and all go when the initiative ends or a table
  is loaded. They are not saved, and players who join in the middle of a round don't see the marks made before they
  joined.
- In a session your game (the host) rolls the damage and decides each character's result, so everyone sees the same
  result.

### Blocks (during initiative)

A block covers up, left and/or right on a tile; neutral is always covered. The menu has the framework for blocks;
the blocks in it so far are placeholders:

| Action | Type | Tiles | Block Value (BV) | Stamina |
|---|---|---|---|---|
| Test block (placeholder) | Major | the character's own tiles | 2 | 0 |
| Test block (placeholder), range 1 | Major | one tile within 1 (its own included) | 2 | 0 |

Choose Major action, then **Block**, then the block. A block of the own tiles opens its ring on the character at
once; one with a range first lights up the tiles in range: left click one. The ring has three switches, clockwise
from the top: **Up**, **Right**, **Left** (as an attacker sees it). Click them on or off (an entry that is on is
filled blue), then click the centre button **Block**; it is greyed out ("Choose at least one direction") until one
is on. Esc, a click outside the ring or a right click closes the ring: for a range block back to choosing a tile
(then Esc, a right click or a click outside the range cancels), for an own-tile block it cancels ("Block
cancelled"). The log shows e.g. `Mao: Test block on [4|7]: up, left and neutral, BV 2` (a big character: `on its 7
tiles`).

- An attack in a covered direction misses when its Attack Value is at most the BV, else it scrapes. An attack in
  another direction succeeds.
- The block belongs to the tile: every character on it is protected, and it stays there when the blocker moves
  away. With several blocks on a tile their directions combine and the highest BV counts.
- A blocked tile shows a blue hexagon with the directions and the BV, e.g. `UL 2`.
- A block takes effect as soon as it is declared and counts against every attack of the round, also those resolved
  before the blocker's turn. It stays until the next round's declaration starts, and all go when the initiative ends
  or a table is loaded. Blocks are not saved, and players who join in the middle of a round don't see earlier
  blocks (the results stay right: your game decides them).
- **A failed block:** when an attack succeeds against a tile a character blocked without standing on it (wrong
  direction), that character can't block that tile in the next round, unless it stands on it then: "Can't block
  this tile this turn: its last block there failed".
- The turn rules are those of the other actions (Major / Minor action, stamina, exhaustion).

### Dodges (during initiative)

| Action | Type | Movement | Dodge Value (DV) | Stamina |
|---|---|---|---|---|
| Dodge | Major | to an adjacent tile | 1d8 + AGI | 2 |

Choose Major action, then **Dodge** (its only action, so it starts at once). The adjacent tiles the character fits on light up; left click one to declare
the dodge there. Esc, a right click or a click outside them cancels ("Dodge cancelled"). Your game (the host) rolls
the die when it is declared; the log shows e.g. `Mao: Dodge from [4|7] to [3|7], DV 6 (1d8: 4, AGI 2), stamina 6/8`.
The dodge counts from then on, for the whole round; the token moves like a declared move (a faded copy first) and
goes to the new tile when the dodge resolves (`Mao: Dodge to [3|7]`).

- The character dodges on the tile it left: until the next round's declaration starts, an attack on that tile still
  hits it, with the dodge contest. It wins when its DV is at least the attack's Attack Value plus its Evasion Threshold
  (`:c et`, 3 by default).
- The dodge's direction is its step, as the attacker sees it: away from the attacker is up, to the attacker's left or
  right is left or right. A step toward the attacker matches no direction.
- Won and the attack comes from another direction: miss. Won in the same direction, or lost in another direction:
  scrape. Lost in the same direction: success. The log adds the dodge to the character's line, e.g.
  `  Mao (dodged up, DV 6 against AV 0 + ET 3): miss, 0 damage, HP 10/10 (Healthy)`.
- Attacks on the tile it moved to hit it as usual.
- With a block on the attacked tile as well, the better result for the character counts. A failed block there locks
  the tile only if the attack got through to someone (not when a dodge saved everyone hit).
- Each tile the character left shows a green hexagon with an arrow toward its step and its DV, e.g. `DV 6`. Dodges
  stay until the next round's declaration starts, and all go when the initiative ends or a table is loaded. They are not
  saved, and players who join in the middle of a round don't see earlier dodges (the results stay right: your game
  decides them).
- A dodge counts as a move (Sprint can follow it) and follows the turn rules of the other actions.

### The hotbar

**The hotbar** holds your favourite actions for the character the HUD shows: by default 1 Walk, 2 Run, 3 Step,
4 Rec (Recover), 5 Full (Full Recover), 6 Atk (Test attack), 7 Dodge, 8–0 empty. The border has the action's
colour (Minor gold, Major blue). Press the slot's key or click it to start the action, as from the action menu: pick
the tile or the target, or Recover at once. A greyed-out slot says why on hover ("Not your turn", "No character",
"Finish or cancel the current action first (Esc)"); an available one gives the action's full name. Right-click a
slot to choose its action, or **Empty slot**; Esc or a click outside closes the list without a change. The hotbar
is saved in `settings.txt` (`hotbar = …`), for you, not per character.

### Test mode

☰ → **Table** → **Turn on test mode** / **Turn off test mode** switches it for the whole table.

Test mode is for trying things out without setting up turns and stamina first. While it is on, move actions, the
recover actions (Recover, Full Recover), attacks, blocks and dodges work for everyone at the table:
- outside initiative, where they happen at once (nothing is declared);
- during the declaration phase for any character at any time, not only the one whose turn it is (and any
  character can take back its last declaration then);
- when the Major or Minor action is already used this turn;
- for Sprint without another move action before it;
- with too little stamina (move actions, attacks, blocks and dodges).

The actions still have their effects: they use up their Major or Minor action, and they spend stamina, but never
below 0. A character whose stamina an action brings to 0 is exhausted and its declaring turn ends, as usual; actions
at 0 stamina don't end the turn again. During the resolution phase nothing can be declared or taken back, not even
in test mode ("Not during the resolution phase").

Still checked in test mode: players only act with their own characters, the move, attack or block stays within the
action's range, a dodge goes to an adjacent tile the character fits on, a character with speed 0 can only Step, the recover actions need a character with max stamina
whose stamina isn't full, and a failed block's tile stays locked for the blocker in the next round. Players' Shift + click moves keep their rules (refused during initiative). Roll and claim
limits stay too.

Outside initiative an attack's marks stay until the same character attacks again (its new mark replaces them), and
a character's blocks until it blocks again (its new block replaces them and ends its failed-block locks), and its
dodge until it dodges again.

- Only the GM can switch it. Everyone gets `Test mode on: actions ignore turns, used actions and stamina` or
  `Test mode off` in the log, and a gold **TEST MODE** label shows at the top of the map while it is on, below
  **GM MODE** if that is on too.
- Players who join while it is on get it too. It is not saved, and it is off at every start.

**Or type:**

| Command | Short | Action |
|---|---|---|
| `testmode [on\|off]` | `:tm` | Test mode on / off for the whole table (without an argument it toggles; Tab completes `on` / `off`) |

`:tm off` when it is already off says `Test mode is already off`.

## 13. Initiative

**The initiative strip** at the top of the map (right of the toolbox, below the top labels) shows the order: a
portrait and `1 Mao` per entry, the current turn green, the next gold (before **Start round**, the first entry),
8 at a time with `<` / `>` (the page follows the current turn). Click a name to select that character and centre
the view on it. Your buttons:

| Button | Same as |
|---|---|
| **Start round** / **Next** / **Resolve** / **Next round** (hover: what it does) | `:i next` |
| **Add all** (characters, not walls) | `:i` |
| **Add selected** (greyed out without a selection) | `:i add` |
| **Remove selected** (greyed out when none of the selection is in the order) | `:i remove` |
| **Markers** | `:i show` |
| **End initiative…** (asks first) | `:i clear` |

Players get only **End my turn** (`:i next`): it ends their character's declaring turn and is greyed out on other
turns ("Not your turn") and during the resolution ("Only the GM steps the resolution").

Without an order there is no strip: start one with ☰ → **Table** → **Initiative: add everyone** (`:i`) or
**Initiative: add the selection** (`:i add`). The strip doesn't take keys: Esc still closes the tile menu or cancels
a move.

The order is random; the characters' initiative stat doesn't change it. A marker above each entity shows its
place in the order (counting from 0): green = current turn, yellow = next, red = later.

While initiative runs, players move their characters only with move actions on their own turn (section 12).

**Or type:**

| Command | Short | Action |
|---|---|---|
| `:i` | | Add every character to the initiative order (no walls) |
| `:i add` | `:i a` | Add the selected characters and walls. A wall, e.g. a trap, shows as `Wall #3` |
| `:i remove` | `:i r` | Remove the selected entities |
| `:i next` | `:i n` | Next turn. The first `:i next` starts the round. In the declaration phase it ends the current character's declaring turn; in the resolution phase it resolves the current character (see **Rounds** below). |
| `:i show` | `:i s` | Show / hide the turn markers |
| `:i clear` | `:i c` | End initiative |

### Rounds: declaration and resolution

A round of Tales of Honor has two phases, both in initiative order. A label at the top of the map shows the phase
and whose turn it is: `DECLARATION · Mao`, `RESOLUTION · Mao`, or `RESOLUTION · done` when everyone resolved.

1. **Declaration.** On its turn each character declares its actions through its action menu (section 6): moves,
   Recover, attacks, blocks and dodges. Their requirements are checked now, and their slot (Major / Minor) and
   stamina are spent now; running out of stamina ends the declaring turn. Everything declared is public. `:i next`
   ends the turn; the owner of the current character can use it too. After the last character, `:i next` starts the
   resolution at the top of the order.
2. **Resolution.** Each `:i next` resolves the current character's declarations in the order they were made: moves
   and dodges move the token, attacks hit, Recover rolls. Only you step the resolution (players get "Only the GM can
   do that"), and nothing can be declared meanwhile ("Not during the resolution phase"). After the last character,
   `:i next` starts the next round's declaration, which clears the round's attack marks, blocks, dodges and
   declarations, and frees everyone's Major and Minor actions.

- **Planned tiles.** A declared move or dodge puts the character on the tile where it ends for the rest of the
  declaration (its later declarations, the range of its moves and attacks and other characters' room checks start
  there), while its token stays where it stood until the move resolves; a faded copy and the way show the plan.
- **The whole round counts.** Blocks and dodges count against every attack of the round, also those resolved before
  the blocker's or dodger's own turn. An attack on a tile hits every character that is on it at some point of the
  round: on a tile where one of its moves starts or ends (or where it stays), with the normal result; on a tile it
  only passes in the middle of a move, with at least a scrape (a block or dodge can still make it a miss); on the
  tile it dodged from, with the dodge contest. An attack's direction is worked out from where the attacker is at
  that point of its declarations. Damage, HP and rolls happen in resolution order.
- **Taking back.** During its declaring turn a character can take back its last declaration with **Take back** in
  its action menu (repeatedly, newest first): the action, its stamina and its tile come back, and its block, dodge
  or attack mark goes. The log says `Mao takes back Run`. Greyed out with "Nothing declared this round" or outside
  its declaring turn.
- Removing the current character from the initiative passes the turn on in the same phase (after the last
  declarer, the resolution starts). A character added during a round joins the order where its value puts it.
- The phase is saved with the initiative; the declarations are not (a table loaded during a resolution resolves
  nothing more for that round).

## 14. Dice

The die button (above the log button, at the bottom of the toolbox) or ☰ → View → **Dice tray** opens the dice
tray; Esc or ✕ closes it.
- Set **Count** (1–20) and **Modifier** (−20 to +20), then click a die (**d4** … **d100**). With Count 2 and
  Modifier +1, **d6** rolls `2d6+1`.
- Or type any spec (`3d6+2`) in the field and press **Roll** or Enter. A wrong spec shows "Wrong dice syntax - use
  e.g. 2d6 or 1d20+3" and rolls nothing.
- **Recent** lists the last five rolls at the table, newest first.

The dice are shown on screen; long rolls only show the total in the log. In a session your game rolls for
everyone, and everyone sees each roll. Offline the log line says "You rolled …".

**Or type:** `:r <dice>`, e.g. `:r 1d20+3`, `:r 2d6`, `:r 4d8-2`. Up to 1000 dice. It rolls like the tray: the same
markers, log line and limit.

## 15. Managing players

**The Players panel.** ☰ → Session → **Players…** (or the session chip's **Players…**) lists everyone at the table,
you first: `anna (GM, you) · gold`, `bob · blue`. It doesn't block the map. Each player has:
- **Give selected**: the selected characters become theirs, like `:c owner <name>` (greyed out: "Select characters
  first");
- **Kick…**: asks "Remove bob from the table? They can join again with the same code." (`:kick`);
- **Ban…**: asks "Ban bob? Their name and address are turned away until you unban them or stop hosting." (`:ban`).

With more than six people, < / > page through them. **Bans…** opens the list of bans (`bob · name and address` or
`max · name only`) with **Unban** (`:unban`); with none it says "Nobody is banned."

Bans last until `:unban` or the end of the session. Players behind the same router share its address, so at
school a ban can also keep out classmates. The log then says "Turned away ... (same address)"; `:unban` them if
needed.

**Or type:**

| Command | Action |
|---|---|
| `:players` | Who is at the table, with their colors |
| `:c owner <name>` | Give the selected characters to a player |
| `:kick <name>` | Remove a player; they can rejoin with the same code |
| `:ban <name>` | Remove a player and keep them out: both their name and their address (IPv4 address or IPv6 /64) are turned away |
| `:ban` | List the bans |
| `:unban <name>` | Lift a ban |

**Claims:** a player can choose **Claim (ask the GM)** in an unowned character's tile menu, or select it and type
`:claim`. A question card asks you
"<player> wants to claim character #... Allow?": click **Yes** or **No**, press Y or N, or type y / n in the console
(Enter alone is yes). While more requests wait, the card says "+2 more waiting". Several requests wait in line; each player can have at most 3 waiting.

**Player-created characters:**
- Players can create their own character through the bar's **+ Create character** (while they have none of their
  own; the same steps as yours, see section 11) or with `:c [stats]` on an empty tile, and a picture (at most
  512×512). Their attributes go from −2 to 3 ("Attributes go from -2 to 3").
- Your log says "<player> asks for a new character.", and a question card asks, for example,
  `Bob: new character Mao [2|7] size 1 HP 15 speed 5 init 0 ST 10 STR 1 AGI 2 COG 0 SPI 0. Allow?` (the name
  only if they gave one). Until you answer, the player's bar shows `Waiting for the GM: Mao`.
- If a player's request can't be sent (their log says why, e.g. "The picture is too large" or "Could not send that
  to the host"), their draft is kept: they are still placing it (or on the summary) and can try again.
- While the question is open, only your screen shows the picture faintly on that tile, so you can check it.
- On yes the character is created for everyone with full HP and stamina and belongs to that player ("The GM
  accepted your character."); on no the player is told "The GM declined your character."
- If the character no longer fits there (see **Sharing tiles**), nothing is created and the log says so.
- Change its stats afterwards with `:c` like any other character.
- These requests share the limit of 3 waiting requests per player with claims. With 3 new characters waiting, the
  player's **+ Create character** is greyed out ("Wait for the GM to answer your requests"); a request over the
  limit (claims counted too) is refused with "Wait for the GM to answer your earlier requests".

**Ownership rings:**
- During a session every owned character has a ring in its owner's color: blue, red, …, or grey if the owner isn't
  at the table.
- Each player sees the rings of their own characters thicker.
- Characters without a ring are yours.

## 16. Saving and loading

☰ → **File**: the first line shows the current file (or "Unsaved table") and "· unsaved changes" when there are
any. **Save** is `:save`, **Save as…** always opens the save dialog, **Load…** is `:load`; with unsaved
changes it asks first ("Load another table? Your unsaved changes are lost.": **Cancel** / **Load anyway**, which is
`:load!`). Players see Load greyed out: "Only the GM can load a table". There is no Quit entry: quit with `:q`.

A save holds the background, characters (image, stats, attributes, current HP and stamina, name, owner, party and
the actions used this turn), walls, initiative (with the round's phase, but not the declarations), waypoints, levels, grid
orientation, camera and theme. It does not hold the console, selections, clipboard or measurements. Saves from
older versions still load; an armor class stored in them is ignored. Loading a save shows its theme, but the game
keeps remembering the theme you chose (Settings dialog or `:t`) for the next start.

**Or type:**

| Command | Action |
|---|---|
| `:save <file>` | Save as `<file>.tuhh` and remember it as the current file |
| `:save` | Save to the current file, or choose one in a dialog |
| `:load <file>` | Load a saved table |
| `:load` | Choose a file to load in a dialog |
| `:load! [file]` | Load and throw away unsaved changes |
| `:q` | Quit (refused if there are unsaved changes) |
| `:q!` | Quit without saving |

Paths may contain spaces, with or without quotes around them; `~/` means your home folder. The window's close
button doesn't quit, as in the Java version: the log says "Type :q to quit". Only `:q` and `:q!` end the game (Ctrl + C in the terminal that
started it, logging out or shutting down still end it).

New pictures are prepared for saving in the background. Saving right after adding a big one can still take a few
seconds, until it is ready.

## 17. Display and settings

| Input | Action |
|---|---|
| Ctrl + `+` / Ctrl + `-` | Bigger / smaller console text, toolbox, HUD and radial menu (remembered for the next start) |
| 1 … 9, 0 (console closed; also on the keypad) | the hotbar slot's action (right-click a slot to change it, see section 12; once per key press, holding does not repeat) |
| Log button (bottom of the toolbox) | Open / close the log view (see section 1) |
| Die button (above the log button) | Open / close the dice tray (see section 14) |
| ☰ (top of the toolbox) | Open / close the menu (see section 1) |
| F1 | The Controls help (see section 1) |
| `:t` | List the color themes |
| `:t <name>` | Choose a theme: purple, red, green, yellow, light, dark, black; the colours fade over a quarter second (the HUD outline follows the theme). The game remembers it for the next start (see below) |
| `:hud [on\|off]` | Show / hide the HUD (without an argument it toggles; Tab completes `on` / `off`) |
| `:cl` | Clear the log and command history |
| `:d` | Debug mode on / off (tile coordinates at the mouse) |

The HUD at the bottom centre holds the character's tab, its HP and stamina bars, its STR and AGI beside the HP bar
(they show "—" while no character is shown) and a hotbar of ten slots (keys 1–9 and 0). While you create a
character the steps replace this content (section 11). The HUD is shown at every start; hiding it (Settings
dialog, ☰ → View or `:hud off`) lasts until the next start. The map does not react to the pointer over the HUD: no tile is highlighted under it,
and clicks, the mouse wheel and the right button there don't reach the map (a camera drag can cross it). The keyboard
cursor scrolls the view when it would move under the HUD.

### The Settings dialog

☰ → View → **Settings…** (or **Settings…** on the start screen) opens it. Every change applies at once:

| Row | Choices | Same as |
|---|---|---|
| Theme | Purple, Red, Green, Yellow, Light, Dark, Black | `:t <name>` (saved) |
| UI size | − / + (0 = normal, −24 to 64) | Ctrl + / Ctrl − (saved) |
| HUD | Shown / Hidden | `:hud` (until the next start) |
| Pop-up messages | On / Off | only here (saved as `toasts`); Off: log lines no longer pop up above the HUD |
| Tile coordinates | Off / On | `:d` |

**Clear log** clears the log and the command history like `:cl`. **Close**, Esc, Enter or ✕ close the dialog.

### Settings file

The game remembers your settings in `settings.txt` in the game's folder (next to the program):

| Key | Setting |
|---|---|
| `theme` | The theme chosen with `:t` or the Settings dialog, e.g. `theme = dark` |
| `hotbar` | The hotbar's actions, slot 1 to 0, e.g. `hotbar = move.walk,move.run,,dodge` (empty = an empty slot; missing = the defaults) |
| `ui_scale` | The UI size from Ctrl + / Ctrl − or the Settings dialog: steps from the normal size, e.g. `ui_scale = 3` (0 = normal, −24 to 64) |
| `toasts` | Pop-up messages from the Settings dialog: `toasts = off` turns them off (anything else: on) |

It is a plain text file with one `key = value` per line; the game
rewrites it when a setting changes and keeps any other lines (comments starting with `#`, keys it doesn't know). You
can edit it while the game is closed. A missing file or an unknown theme in it means the default theme, Light; a
`ui_scale` that isn't a whole number from −24 to 64 means the normal size. The
file is in `.gitignore`, so it never ends up in the repository.

## 18. Keyboard-only play

| Input | Action |
|---|---|
| Arrow keys | Move a cursor from tile to tile (the view follows) |
| Right Shift + Left / Right | Move the cursor along the other diagonals |
| Enter | Left click on the cursor |
| Right Shift + Enter | Open the cursor tile's menu (Drag tool; with other tools: their right click) |
| Right Shift + Up / Down | Zoom in / out at the cursor |
| In a menu: Right / Down / Tab, Left / Up / Shift + Tab | Highlight the next / previous entry (its name shows) |
| In a menu: Enter | Choose the highlighted entry; with none, the centre (Back in a submenu) |
| In a menu: Esc, or Right Shift + Enter | Close it |
| Tab / Shift + Tab | Focus the next / previous button, field, stepper or choice of the top panel, or of the bar |
| While focused: Up / Down | The previous / next control |
| While focused: Left / Right | Step a stepper, change a choice; otherwise like Up / Down |
| While focused: Enter | Press the focused button |
| While focused: Esc | Drop the focus (the next Esc does what it did before) |

While placing a new character (section 11), Enter places it on the cursor's tile and Right Shift + Enter goes back to
the summary. The creation steps work by keyboard: in the name field Enter is **Next >**, and on the other steps
Shift + Tab focuses **Next >** (Tab focuses the first control). A greyed-out focused button shows why, and Enter on
it does nothing; Enter on a greyed-out menu entry leaves it highlighted. A mouse click drops the keyboard focus. The
Walls and Level tools (section 7) need the mouse: Right Shift + Enter doesn't paint (`:w` places walls and `:lv <n>`
sets levels on the selected tiles).

## 19. The console

The console at the bottom of the window takes all commands. It is hidden when the game starts: press `:` or Ctrl + Enter to open it.

| Input | Action |
|---|---|
| `:` (German keyboard: Shift + `.`) | Open the console with `:` typed |
| Ctrl + Enter | Open / close the console |
| Alt + Enter | Show / hide the log |
| Enter | Run the command |
| Up / Down | Earlier commands |
| Tab | Complete a command or argument, long or short (`:c` offers `:c`, `:cl`, `:claim`; `:c ms` becomes `:c maxstamina`). After a command and a space it lists the arguments. Tab again cycles. |
| Left / Right, Home / End, Backspace / Delete | Edit the line |
| Ctrl + V | Paste text (line breaks become spaces) |
| Mouse wheel over the console | Scroll the log (long lines wrap to the console's width; a new message scrolls back to the newest line) |
| `:h` / `:h <command>` | List the commands / help for one command |

Most commands have a long and a short form (`character` / `:c`). Double quotes keep spaces inside one argument:
`:c name "Mao Clausewitz"`.

The question is also in the console's input line: there you
can type `y` or `n` (or `yes` / `no`) and press Enter; Enter alone also means yes, and anything else is not taken
as an answer (the log says "Please answer y or n" and the question is asked again). The console doesn't open by
itself for a question.

### Every command

`:h` lists them in the game; `:h <command>` explains one. This guide describes each one in its section:

| Command | Long form | Section |
|---|---|---|
| `:b` | `background` | [8](#8-background-and-grid) |
| `:c` | `character` | [11](#11-characters) |
| `:cd` | `condition` | [11](#11-characters) (Conditions) |
| `:cl` | `clear` | [17](#17-display-and-settings) |
| `:claim` | `claim` | [15](#15-managing-players) (Claims) |
| `:d` | `debug` | [17](#17-display-and-settings) |
| `:e` | `entity` | [9](#9-walls-and-levels) |
| `:g` | `grid` | [8](#8-background-and-grid) |
| `:gm` | `gamemaster` | [12](#12-moving-characters-and-actions) |
| `:h` | `help` | this section |
| `:host`, `:unhost` | `host`, `unhost` | [2](#2-hosting-a-session) |
| `:hud` | `hud` | [17](#17-display-and-settings) |
| `:i` | `init` | [13](#13-initiative) |
| `:join`, `:leave` | `join`, `leave` | [2](#2-hosting-a-session) |
| `:load`, `:load!`, `:save` | `load`, `save` | [16](#16-saving-and-loading) |
| `:lv` | `level` | [9](#9-walls-and-levels) (Levels) |
| `:party` | `party` | [11](#11-characters) (Parties) |
| `:players`, `:kick`, `:ban`, `:unban` | `players`, `kick`, `ban`, `unban` | [15](#15-managing-players) |
| `:q`, `:q!` | `quit` | [16](#16-saving-and-loading) |
| `:r` | `roll` | [14](#14-dice) |
| `:t` | `theme` | [17](#17-display-and-settings) |
| `:tm` | `testmode` | [12](#12-moving-characters-and-actions) (Test mode) |
| `:w` | `wall` | [9](#9-walls-and-levels) |
| `tp` | `teleport` | [10](#10-waypoints-and-going-to-a-tile) |

## 20. Command-line options and environment variables

```
./toh [--port N] [--size WxH] [--exec <line>]... [--auto-file <png>] [--start-screen]
```

| Option | Meaning |
|---|---|
| `--port N` | Port for `:host --direct` (default 41234) |
| `--size WxH` | Window size |
| `--exec <line>` | Run a command after start (one per frame; mostly for tests) |
| `--auto-file <png>` | Every file dialog returns this file (for tests) |
| `--start-screen` | Show the start screen also when a script runs (without `--exec` it always shows) |

| Variable | Meaning |
|---|---|
| `TOH_RELAY=host:port` | Use another relay; `TOH_RELAY=` (empty) turns the relay off |
| `TOH_NO_PORTMAP=1` | `:host --direct` doesn't touch the router |
| `TOH_VK_VALIDATION=1` | Vulkan validation layer (debugging) |
| `TOH_SETTINGS=<file>` | Read and write the settings there instead of `settings.txt` next to the program; `TOH_SETTINGS=` (empty) uses no settings file, so nothing is remembered (the tests do that) |

## 21. What players can and cannot do

Players can:
- move their own characters (freely outside initiative; while it runs, with move actions on their turn),
  recover their stamina with Recover and Full Recover, attack, block and dodge with them, declared on their turn;
- take back their last declaration during their declaring turn;
- end their declaring turn with **End my turn** in the initiative strip or `:i next`;
- roll dice with the dice tray or `:r` (at most 10 rolls in 10 seconds);
- ask for existing characters with **Claim (ask the GM)** in the tile menu or `:claim`, or for a new one of their own through the bar's **+ Create
  character** (while they have none) or `:c` (attributes −2 to 3; you answer yes or no);
- jump to waypoints and coordinates (☰ → View → Waypoints… or `tp`);
- see levels: the lines, the numbers (L or ☰ → View → Show levels), the height tint and `:lv`;
- use the measure and attack tools, the tile menu (without the entries only you see) and their own characters' action menu;
- save a copy of the table;
- change the HP, stamina and name of their own characters (a click on the HUD's bars, the character sheet, or `:c hp`,
  `damage`, `heal`, `stamina`, `spend`, `recover`, `name`), and give max stamina in a request for a new character;
- open the character sheet of their own characters (rename them there) and, read-only, of their party members' characters;
- give their own characters conditions and change or remove them (**Conditions…**, the HUD's conditions, `:cd`), and
  see the conditions of their party members' characters;
- change their own camera, zoom, theme and HUD (Settings dialog or `:t`, `:hud`), and see the HP and stamina of their own
  characters and of the members of their parties (select them), and list their parties with ☰ → View → Parties… or
  `:party`.

Everything else is yours, including:
- creating characters directly (also with the bar's + box and the tile menu's Create character), editing
  characters' other stats, changing attributes (`:c str` etc.) after a character exists, deleting characters, and
  walls;
- giving characters to players, and putting characters into parties (`:c party`);
- the initiative order (apart from **End my turn** / `:i next`), and stepping the resolution phase;
- waypoints, levels, the background and the grid;
- GM mode (`:gm`), test mode (`:tm`), loading a table (`:load`), kicking and banning.

If a player tries any of these, they get "Only the GM can do that".
