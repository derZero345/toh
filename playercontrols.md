# Player controls

The basics for playing at someone else's table, most important first. The GM's full guide is
[gmcontrols.md](gmcontrols.md).

Everything here works with the mouse, and with the keyboard too (section 11). **F1** (or ☰ → Help → Controls…)
shows a short summary inside the game. The console is optional (section 12); it is also how you quit: `:q`.

## 1. Join the table

At the start screen click **Join a table…** (later: ☰ → Session → Join a table…). Paste the code the GM gave you
into **Join code** (Ctrl + V; it starts with `toh1-`), type **Your name** (up to 24 characters, no spaces), and click
**Join** (or press Enter). The dialog closes once you have joined. If it can't join, it says so and you can try
again; Cancel stops joining.

If joining fails, the dialog says why (for example "Could not join: The host runs a different version of ToH.").
At the table, the button in the top right corner ("At the table as Bob · 3 players") has **Players…** (who is at
the table) and **Leave the table…**, which asks first; ☰ → Session has it too. After you join, your table is
replaced by the GM's.

## 2. Move your character

You can only move your own characters: the ones with a **thick ring in your color**. Every owned character has
a ring in its owner's color (grey if that player isn't at the table); characters without a ring belong to the GM.

**While initiative is running**, each round has two phases, shown by a label at the top of the map. In the
**declaration** phase everyone, in order, declares what their character does: on your character's turn you choose
its actions (below), and they happen later, in the **resolution** phase, when the GM steps through everyone in the
same order. A declared move leaves your token where it is and shows a faded copy where the move ends; later actions
you declare start from there.

You move with move actions, on your character's turn:

1. **Right click** your character (with the Drag tool, selected at start). Its action menu opens: **Minor action**
   at the top, **Take back** on the right, **Mental action** at the bottom and **Major action** on the left. Each holds its
   actions by type: **Move**, **Attack**, **Block**, **Dodge**, **Interact**, **Instant**. A type with nothing in it
   yet is greyed out (all of Mental action, for now); a type with a single action starts that action directly.
2. Left click Major action or Minor action, then **Move**, then the move:

   | Action | Type | Moves | Stamina |
   |---|---|---|---|
   | Walk | Major | half your speed, rounded up | 0 |
   | Run | Major | your speed | 2 |
   | Crawl | Major | half your speed, rounded up | 2 |
   | Step | Minor | 1 tile | 1 |
   | Sprint | Minor | your speed; only after another move action this turn | 3 |

3. The tiles it can reach light up in the action's color, with the way to the tile under the mouse (the others at
   the table see that way too, dashed in your color). **Left click** one of them to declare the move there. **Esc**,
   a right click or a click outside the lit tiles cancels.

Each round your character has one Major and one Minor action. When the Minor one is used, a Minor action (Step,
Sprint) can take the Major one instead. Stamina is paid when you declare. An action that can't be used right now is
greyed out; hover it to see why. When your character's stamina reaches 0 it is exhausted and its turn ends. A
character without stamina pays nothing. Changed your mind? **Take back** in the action menu undoes your last
declaration (again for the one before), as long as it is still your turn.

**Hotbar:** the keys 1–9 and 0 start the actions in the HUD's slots for your character (by default Walk, Run,
Step, Recover, Full Recover, Test attack, Dodge). Right-click a slot to change its action. Hover a greyed-out slot
to see why.

To get stamina back, choose **Interact** in Minor action (**Recover**: 1d4 stamina) or in Major action (**Full
Recover**: all of it). They are greyed out when your stamina is already full; the stamina comes when they resolve.

To **attack** on your turn, choose Major action, then **Attack** (so far only a placeholder, Test attack: 1 tile, 1d4
damage, so it starts at once). Left click a lit tile in range, then its direction in the ring that opens on it (Up:
away from you, Right, Neutral: the tile itself, Left). An attack hits the tile: **every character on it**, your
friends too, and also anyone who is on it at some point of the round (moving through it in the middle of a move
still gets scraped). The tile gets a red arrow (a ring for neutral), hollow until the attack resolves, and it stays
until the next round. Esc goes back one step.

To **block**, choose Major action, then **Block**, then the block (placeholders so far: Test block on your own tile,
or Test block (range 1) on a tile next to you, which you click first). In the ring, switch **Up**, **Right** and/or
**Left** on, then click the centre **Block**. Neutral is always blocked. Attacks on that tile in a blocked direction
then miss or scrape, for the whole round (also attacks resolved before your turn); the tile shows a blue hexagon. If
you block a tile you don't stand on and an attack gets through, you can't block that tile again in the next round.

To **dodge**, choose Major action, then **Dodge** (2 stamina), and click an adjacent tile: your character moves
there (the token when the dodge resolves). For the whole round, an attack on the tile you left still targets you, against your Dodge Value (1d8 + AGI)
and your Evasion Threshold (ET): it misses or scrapes when you win, and the direction of your step (as the attacker
sees it) counts. The tile you left shows a green hexagon.

While a gold **TEST MODE** label shows at the top, the GM has turned on test mode: you can use move actions,
Recover / Full Recover, attacks, blocks and dodges at any time (outside initiative they happen at once), even when
it isn't your turn or you lack the action or stamina. They still use up the action and stamina, a failed block's
tile stays locked, and nothing can be declared during the resolution phase.

**Outside initiative** you move freely:

1. **Left click** your character to select it. A green area shows how far it can move. If several characters
   share a tile, they stand side by side in it: click the one you mean.
2. **Hold Left Shift** to preview where it would end up and the path it would take.
3. **Shift + left click** a tile inside the green area to move there.

Characters can share a tile when there is room: a tile holds 5 bulk, and a Wee character takes 0, Tiny 1, Small 2,
Normal 3, Big 4. So a Small character can step onto a Normal one's tile, but two Normal ones can't share.

## 3. Your HP and stamina

The HUD at the bottom of the window shows your character: the one of yours you selected, or with nothing selected your oldest
one. The tab above it shows the name; while the character is selected, its ✕ clears the selection. The red HP bar shows `current/max`; the line
in its middle marks where your character becomes injured. Below 0 HP your character is dying: the bar grows to
the left out of its frame, and a tick shows where it becomes critical. When HP changes, the bar slides to the new
value and briefly shows what was lost in a lighter red. Beside the HP bar are your character's **STR** (left) and
**AGI** (right); hover the tab to see its COG and SPI.

If your character has stamina, a green bar under the HP bar shows it (`current/max`). At 0 or below your character
is exhausted.

**Click the HP bar** (or the stamina bar) to change it: type a number, then **Damage** / **Heal** / **Set**
(stamina: **Spend** / **Recover** / **Set**); Enter is Damage / Spend. Spend is refused with "Not enough stamina"
if you don't have enough; Recover stops at the maximum. A click outside closes the popup (Esc twice: the first
leaves the number field).

**Conditions** (such as Hungry 2 or Prone) show under the bars, up to four (`+2` for the rest); click one, or
**Conditions…** in the character sheet, to see them all and to add, change or remove your character's. When a new
one could cancel several of its conditions, a question asks which goes first. The list has the rulebook's
conditions; the game keeps track of them but doesn't apply their effects.

If the GM put your character into a party, select another party member's character to see its HP and stamina
too. ☰ → View → **Parties…** lists your parties and who is in them.

Click the HUD's tab for its **character sheet**: your character's
picture and stats; you can rename it there (type the name, then **Apply**), and its **Change HP…** / **Change
stamina…** open the same popup. A party member's sheet (Character sheet in its tile menu) is read-only.

## 4. End your turn

The **initiative strip** at the top shows the order: the current turn is green, the next gold. When your character
is declaring, press **End my turn** there, so the next one in the initiative order declares. It is greyed out on
other turns ("Not your turn") and during the resolution, which the GM steps. While initiative runs, a marker above
each character shows the order: **green** = whose turn it is, **yellow** = next, **red** = later.

## 5. Roll dice

Click the die button above the log button (bottom left), or ☰ → View → **Dice tray**. Set Count and Modifier and
click a die, or type a spec like `3d6+2` and press Roll. The last five rolls at the table are listed under it. The
GM's game rolls, and everyone sees the result. You can roll at most 10 times in 10 seconds.

## 6. Look around

| Input | Action |
|---|---|
| Mouse wheel | Zoom in / out |
| W A S D | Move the view (hold Shift for fast, Ctrl for medium) |
| Drag tool (Alt + X), then hold the right mouse button and drag | Move the view with the mouse |
| ☰ → View → Waypoints… | The waypoints the GM made: click one to jump there; Go to jumps to a row and column |
| Lines on the map | Levels (heights): the lower tile gets one line per level along the edge, so close lines mean a steep drop |
| L, or ☰ → View → Show levels | The level of every area that shares one |
| ☰ → View → Show the height tint | Higher tiles lighter, lower tiles darker |

## 7. Get a character

**Create one in the bar:** while you have no character of your own, the bar at the bottom shows **+ Create character**. Click
it and go through the steps; **Cancel** stops, **< Back** goes back without losing anything.

1. **Name**: type it (Enter = Next). While the name field has the focus, keys go to it, not to the map; Esc or a
   click elsewhere takes the focus away.
2. **Size**: Normal is chosen; hover a size to see its tiles and bulk.
3. **Attributes**: STR, AGI, COG and SPI with − and +, from −2 to 3. The line below shows what they give:
   Max HP 12 + 3 × STR, Stamina 8 + AGI, Speed AGI + 3 (at least 2), Initiative COG.
4. **Picture**: **Choose picture…** and pick a PNG (large pictures are shrunk to 512×512).
5. **Summary**: check it and click **Place**. The picture follows the mouse: green tiles = it fits, red = no room
   ("No room on that tile"). Left click a green tile. Esc or a right click goes back to the summary. If the
   request can't be sent, the log says why and you can click again.

The GM then accepts or declines; until then the bar shows "Waiting for the GM: <name>". The rest of the table
only sees your character once the GM says yes, so you can surprise the party. It then belongs to you. Only the GM
can change its attributes afterwards.

**Claim one that exists:** right-click a character that has no owner yet and choose **Claim (ask the GM)**. The GM
answers yes or no.

Claims and new characters count together: at most 3 can wait for the GM at once. With 3 new characters waiting,
**+ Create character** is greyed out.

## 8. Measure and aim

Pick a tool in the toolbox on the left, or with these shortcuts:

| Shortcut | Tool | How to use it (right mouse button) |
|---|---|---|
| Alt + S | Measure | Right click to start, right click again to finish. Shows the distance in feet (5 ft per tile). Right clicking the start point again clears all measurements. |
| Alt + V | Line attack | Right click the start point; the line follows the mouse |
| Alt + A | Area attack | Right click the centre; the circle grows with the mouse |
| Alt + C | Cone attack | Right click the tip; Shift + mouse wheel changes the cone angle |
| Alt + X | Drag | Hold the right mouse button to move the view; a right click opens the tile menu (section 9), on your character its action menu (section 2) |

Hold Ctrl while aiming to aim at the exact mouse position instead of the middle of a tile. Everyone at the
table sees your selection, measurements and attacks in your color, and the way you plan to move.

## 9. The tile menu

With the Drag tool (selected at start), **right click** a tile without moving the mouse: a ring menu opens
around it. On your own character it is the character's action menu (section 2).

- **Left click** an entry to use it. An entry with a small triangle opens a second ring around the first; the
  centre button (or the highlighted entry) then goes back. A submenu with only one entry doesn't open: clicking it
  does that entry.
- Hover an entry to see its name. A greyed-out entry can't be used right now; hovering it says why.
- **Esc**, a click outside or another right click closes the menu. A right click on another tile opens it there.

**Right-click** your character for its actions. On someone else's character: **Character sheet** (read-only, and
greyed out unless you share a party with it), **Claim (ask the GM)** (on a character without an owner; it asks the
GM for it, section 7) and **Centre the view here**. On an empty tile: **Centre the view here** and **Roll dice…**
(the dice tray).

**Without a mouse:** the arrow keys move a cursor over the tiles and Enter clicks there. **Right Shift + Enter**
opens the tile's menu; pick with the arrows and Enter, close with Esc. **Tab** moves through the buttons of the bar
or of an open panel, and Enter presses the focused one.

## 10. Menus

Click ☰ at the top of the toolbox, then a group. What you can use there:

| Entry | Action |
|---|---|
| File → Save / Save as… | Save a copy of the table for yourself |
| Session → Join a table… | Join a table (section 1) |
| Session → Players… | Who is at the table, with their colors |
| Session → Leave the table… | Leave the table (you keep a copy as an unsaved table) |
| View → Show / Hide the log | The last messages (like the log button) |
| View → Dice tray | The dice tray (section 5) |
| View → Hide / Show the HUD | The HUD at the bottom |
| View → Show / Hide tile coordinates | The tile's row and column at the mouse |
| View → Show / Hide levels | The level of every area (also L) |
| View → Show / Hide the height tint | Higher tiles lighter, lower tiles darker |
| View → Parties… | Your parties and who is in them |
| View → Waypoints… | The waypoints and Go to (section 6) |
| View → Settings… | Theme, UI size, HUD, pop-up messages, tile coordinates, clear the log |
| Help → Controls… | A short summary of the controls (also F1) |

## 11. Comfort

| Input | Action |
|---|---|
| Die button (above the log button) | Open / close the dice tray |
| Log button (bottom square of the toolbox) | Show / hide the last messages; new messages also pop up above the HUD for a few seconds |
| ☰ (top of the toolbox) | The menu: save a copy, join or leave a table, show the log, hide the HUD, tile coordinates, levels and the height tint, your parties, the controls help |
| ☰ → View → Settings… | Theme, UI size, HUD, pop-up messages, tile coordinates, clear the log |
| Ctrl + `+` / Ctrl + `-` | Bigger / smaller console text, toolbox, HUD and menus (remembered for the next start) |
| Arrow keys, Enter | Play without a mouse: move a cursor, Enter = left click, Right Shift + Up / Down = zoom. While placing a new character, Enter places it on the cursor's tile and Right Shift + Enter goes back to the summary |

## 12. The console

You don't need it, except to quit. Press `:` (on a German keyboard: Shift + `.`) to open it with a `:` already
typed, write a command and press Enter.

| Input | Action |
|---|---|
| `:q` / `:q!` | Quit / quit without saving (the window's close button doesn't quit) |
| Ctrl + Enter | Open / close the console |
| Alt + Enter | Show / hide the log |
| Up / Down | Earlier commands |
| Tab | Complete a command or argument (`:c` too); Tab again cycles |
| Mouse wheel over the console | Scroll the log |
| `:h [command]` | Help |

Everything else can be typed instead of clicked:

| Typed | Same as |
|---|---|
| `:join <code> <your-name>` | Join a table… (section 1). The name: up to 24 characters, no spaces or quotes. Ctrl + V pastes the code |
| `:leave` | Leave the table… |
| `:c damage <n>`, `:c heal <n>`, `:c hp <n>` | the HP bar (section 3), on the selected character |
| `:c spend <n>`, `:c recover <n>`, `:c stamina <n>` | the stamina bar; spend is refused with "Not enough stamina" |
| `:c name <name>` | the name in the character sheet (quotes for spaces: `:c name "Mao Clausewitz"`) |
| `:cd`, `:cd add <condition> [n] [to <character>]`, `:cd set <condition> <n>`, `:cd remove <condition>`, `:cd list` | Conditions… (section 3), on the selected character |
| `:i next` | End my turn (section 4) |
| `:r 1d20+3` | the dice tray (section 5): `<number>d<sides>`, optionally `+<n>` or `-<n>` |
| `tp <waypoint>`, `tp <row> <col>`, `tp waypoint` | ☰ → View → Waypoints… (section 6); `tp waypoint` lists them |
| `:lv` | the level of the selected tile (section 6) |
| `:lv view`, `:lv tint` | L, ☰ → View → Show the height tint (section 6) |
| `:claim` | Claim (ask the GM) on the selected character (section 7) |
| `:c name Mao str 1 agi 2` on an empty, selected tile | + Create character (section 7): attributes −2 to 3, then a picture; without `agi` or `speed` it can't move; without room "No room on that tile" |
| `:party` | ☰ → View → Parties… |
| `:players` | ☰ → Session → Players… |
| `:save [file]` | ☰ → File → Save / Save as… |
| `:hud`, `:t [name]`, `:cl` | ☰ → View → Settings… (HUD, theme, Clear log) |

Everything else (editing your characters' other stats and attributes, deleting characters, walls, initiative, the background) is the GM's job.
