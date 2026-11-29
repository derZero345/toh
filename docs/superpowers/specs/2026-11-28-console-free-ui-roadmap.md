# Roadmap: playing without the console

Goal: everything a GM or player can do today through the console has a UI route as well. The console stays in the
game for power users and for `--exec` tests. It just stops being required.

This is a list of sub-plans with a rough UI idea for each. It is not a design. Each sub-plan gets its own spec and
plan when it is started, and, as always, its own update of `gmcontrols.md`, `playercontrols.md`, the README controls
and test mode.

## What already works without the console

- Camera, selection, copy/paste, measure/line/area/cone/drag tools (mouse + keys, toolbox)
- Character creation in the HUD bar and from the tile menu (GM and player requests)
- Move, Recover, attack, block and dodge actions and Take back, through the action menu
- HUD (HP/stamina/attributes), UI scale (Ctrl + / −), log toggle (Alt + Enter)

## What still needs the console

| Area | Commands |
|---|---|
| Answers | y/n questions (claims, player characters, multi-tile create, …) |
| Characters | all `:c` edits, `:c owner`, `:c party`, `:c delete`, `:claim`, `:party` |
| Map | `:w`, `:w delete`, `:e delete`, `:b`, `:g` |
| Initiative | `:i`, `add`, `remove`, `next`, `show`, `clear` |
| Dice | `:r` |
| Navigation | `tp`, waypoints |
| Session | `:host`, `:host --direct`, `:unhost`, `:join`, `:leave`, `:players`, `:kick`, `:ban`, `:unban` |
| Files | `:save`, `:load`, `:load!`, `:q`, `:q!` |
| GM toggles | `:gm`, `:tm` |
| Display | `:t`, `:hud`, `:d`, `:cl`, `:h` |

---

## Phase A: foundations (everything else builds on these)

Plans:
- [A1 Widget kit and panels](../plans/2026-11-28-ui-a1-panels.md)
- [A2 Command layer](../plans/2026-11-28-ui-a2-commands.md)
- [A3 Log and toasts](../plans/2026-11-28-ui-a3-log-toasts.md)
- [A4 Questions as cards](../plans/2026-11-28-ui-a4-questions.md)

Do them in this order.

### A1. UI widget kit and panel framework
Reusable pieces that later panels share, building on `hud_widgets.c`: a movable or docked **panel/window** with a
title and ✕, buttons, toggles, a text field (generalised from the creation name field: focus, paste, keys not
reaching the map), number spinner (− / value / +), dropdown, scrollable list, tooltip, and the theme and UI scale
hooks. It also needs input routing so the map, HUD, radial menu and panels don't steal each other's clicks or keys.
- Rough UI: themed panels like the HUD; one open panel at a time per screen side.

### A2. Command layer for UI actions
UI buttons call the same code paths as the console (ops / session / tools), so permissions, network sync, log
messages and test-mode rules stay in one place. This may need small refactors where console parsing and logic are
still tangled (e.g. `:c` arguments).
- No visible UI. It keeps every later sub-plan from duplicating rules.

### A3. Log and notifications without the console
Today the log lives in the console. Needed: a log panel the mouse can open (a button, not just Alt + Enter), with
scrolling and clear-log, plus **toasts** for short feedback ("Only the GM can do that", "No room on that tile"),
so a player never has to open the log to learn why something failed.
- Rough UI: small log icon in a corner; toasts stacked above the HUD that fade out.

### A4. Questions and requests as dialogs
Replace typed y/n with clickable **Allow / Deny** (or Yes / No) for every question the console asks: claims,
player-created characters (with the picture preview), multi-tile create, and future confirms (load over
unsaved changes, quit, delete-all). The GM gets a **request queue** when several are waiting.
- Rough UI: a card at the top-right per request ("Bob wants to claim Mao · Allow / Deny"), with a counter badge
  when more are waiting. A plain modal dialog for confirmations.
- Decided in the plan:
  - one card for the question asked now, with "+N more waiting";
  - Y / N keys answer it;
  - typing y / n in the console still works;
  - there is no quit confirmation, because the close button no longer quits (B2).

---

## Phase B: the application shell

Plans:
- [B1 The ☰ menu](../plans/2026-11-28-ui-b1-menu.md)
- [B2 Files](../plans/2026-11-28-ui-b2-files.md)
- [B3 Start screen, Host and Join dialogs](../plans/2026-11-28-ui-b3-start-screen.md)
- [B4 Settings panel](../plans/2026-11-28-ui-b4-settings.md)
- [B5 Controls help](../plans/2026-11-28-ui-b5-help.md)

They need phase A. Do them in this order.

### B1. Main menu bar (or a ☰ menu button)
A single entry point that groups everything that isn't on the map:
**File** · **Session** · **Table** (GM) · **View** · **Help**. Each later sub-plan hangs its entries here.
- Rough UI: a thin bar at the top, or a ☰ button top-left beside the toolbox that opens a dropdown.
- Decided: a ☰ button in the toolbox's top square; the tools move down one square. Groups: File, Session, View and
  Help. Table (GM) comes with the phases that fill it.

### B2. Files: save, save as, load
Save (current file or dialog), Save as, Load, and an "unsaved changes" confirmation (via A1's dialog) instead of
`:load!`.
- Rough UI: File menu; the menu shows the current file name and whether there are unsaved changes.
- Decided (2026-11-28):
  - **no Quit** anywhere. As in the Java version, only `:q` / `:q!` quit, and the window's close button only says
    "Type :q to quit". This is the one deliberate console-only action;
  - no "New table" either: nothing asks for it.

### B3. Start screen
On launch: **Play**, **Host a table…**, **Join a table…**, **Load a table…**, **Settings…** (B4). There is no Quit
button (see B2).
- Rough UI: centred themed card over the empty map.
- Decided: yes, a start screen. The **Host** and **Join** dialogs are built here (taken from C1), also reachable
  from ☰ → Session.

### B4. Settings panel
Theme picker (with the fade), UI scale slider or − / +, HUD on/off, debug mode (tile coordinates), perhaps keybinding
display. Writes `settings.txt` as today.
- Rough UI: View → Settings, a panel with sections.

### B5. In-game help
Replace `:h` with a controls overlay or help panel (the content of `playercontrols.md` / GM extras), opened from
Help and maybe F1. Tooltips on toolbox and buttons cover much of it.

---

## Phase C: sessions and players

Plans:
- [C1 Session status, stop hosting, leave](../plans/2026-11-28-ui-c1-session-status.md)
- [C2 Players panel](../plans/2026-11-28-ui-c2-players.md)

### C1. Session status, stop hosting, leave
The Host and Join dialogs are in B3. Left for C1:
- **Stop hosting** (`:unhost`) and **Leave table** (`:leave`) in ☰ → Session;
- showing the join code again after the Host dialog is closed;
- the port and router-port result for direct hosting;
- join errors inline in the Join dialog (wrong version, banned, bad code) instead of only in the log.
- Rough UI: a status chip ("Hosting · 3 players" / "Joined as Bob") in a corner.

### C2. Players panel
List of players with their colors (`:players`). GM extras: **Kick**, **Ban**, a ban list with **Unban**, and
"give selected characters to…" (ties in with D2's owner field).
- Rough UI: Session → Players, or click the status chip.

---

## Phase D: characters

Plans:
- [D1 Character sheet](../plans/2026-11-28-ui-d1-sheet.md)
- [D2 HP and stamina quick changes](../plans/2026-11-28-ui-d2-quick-hp.md)
- [D3 Owners and claims](../plans/2026-11-28-ui-d3-owners-claims.md)
- [D4 Parties](../plans/2026-11-28-ui-d4-parties.md)
- [D5 Deleting](../plans/2026-11-28-ui-d5-deleting.md)

### D1. Character sheet panel
Open from the HUD tab, the action menu's **Info** entry (a placeholder today) or a double click. It shows and edits
name, picture (change icon), size, STR/AGI/COG/SPI, max HP, max stamina, speed, initiative, ET, with the
derived-stat rules of `:c`. Fields players may not change are read-only for them (they keep name/HP/stamina).
Multi-selection: edit the same field on all selected characters.
- Rough UI: a side panel styled like the creation steps, spinners for numbers, the round picture on top.

### D2. HP and stamina quick changes
Damage / Heal / Set HP, Spend / Recover / Set stamina without typing: number input + buttons, ideally right on the
HUD bars (click a bar → small popover "−5 / +5 / set").
- Rough UI: popover above the HUD bar; also in the sheet (D1).

### D3. Ownership and claims
GM: owner dropdown (players at the table + "none") in the sheet or tile menu. Player: **Claim** entry in the tile
menu of an unowned character (uses A4 on the GM side).

### D4. Parties
Party dropdown or new-party field in the sheet; a parties list (`:party`) with members, owners, NPC marks; GM can
remove from party.
- Rough UI: a Parties tab in a "Table" panel, or a section of the players panel.

### D5. Deleting
Today only "delete all characters" (`:c delete`) and "delete all walls" exist. UI needs at least **Delete all
characters / walls** (GM, with confirm). A per-character / per-wall **Delete** in the tile menu would be new
behaviour, not just new UI, so decide in the spec.

---

## Phase E: map building (GM)

Plans:
- [E1 Wall tool](../plans/2026-11-28-ui-e1-wall-tool.md)
- [E2 Background and grid](../plans/2026-11-28-ui-e2-background-grid.md)
- [E3 Waypoints and go-to](../plans/2026-11-28-ui-e3-waypoints.md)
- [E4 GM toggles](../plans/2026-11-28-ui-e4-gm-toggles.md)

### E1. Wall tool
Make walls a toolbox tool instead of select + `:w`: choose a wall image once, then paint tiles (drag), erase with
a modifier or an eraser mode. **Delete all walls** goes in the Table menu (D5).
- Rough UI: new toolbox icon; a small strip beside it showing the current wall image and "change…".

### E2. Background and grid
Table menu: **Background image…** (file dialog), **Flat / pointy hexes** toggle (marked unstable).

### E3. Waypoints and go-to
Waypoint list (click = centre the view) for everyone; GM: **Create waypoint here** in the tile menu, rename,
delete. A "go to tile" box for coordinates (`tp row col`) if still wanted.
- Rough UI: Waypoints panel or a dropdown in the top bar; waypoint flags drawn on the map (optional).

### E4. GM toggles
**GM mode** (`:gm`, free moves) and **Test mode** (`:tm`) as toggle buttons, visible state on screen (the TEST MODE
label already exists).
- Rough UI: two toggles in a GM strip at the top, or under the toolbox.

---

## Phase F: combat flow

Plans:
- [F1 Initiative tracker](../plans/2026-11-28-ui-f1-initiative.md)
- [F2 Dice tray](../plans/2026-11-28-ui-f2-dice.md)
- [F3 Hotbar](../plans/2026-11-28-ui-f3-hotbar.md)

### F1. Initiative tracker
A panel listing the order with portraits, current (green) / next (yellow) highlight, the phase (Declaration /
Resolution). Buttons: **Start / Next** (GM), **End my turn** (a player on their declaring turn), **Add selected**,
**Add all**, **Remove**, **Show markers**, **End initiative**. Right-click entries in it for remove.
- Rough UI: a vertical strip on the right edge, or a horizontal strip at the top beside the phase label; a big
  "End turn" button near the HUD when it's your turn.

### F2. Dice roller
Dice buttons (d4 d6 d8 d10 d12 d20 d100), count and modifier, a free text field for expressions like `4d8-2`,
**Roll**, recent results. Keep the roll limit messages.
- Rough UI: a dice icon near the HUD opening a small tray; optionally the hotbar could hold saved rolls (F3).

### F3. Hotbar meaning
The hotbar has no effect yet. Candidates: saved dice rolls, favourite actions (Walk, Recover, …) for the HUD
character, quick-opening the action menu. Only once the above exist.

---

## Phase G: cleanup and polish

Plans:
- [G1 Tile menu without placeholders](../plans/2026-11-28-ui-g1-tile-menu.md)
- [G2 Keyboard reachability](../plans/2026-11-28-ui-g2-keyboard.md)
- [G3 Guides UI-first](../plans/2026-11-28-ui-g3-guides.md)

### G1. Tile menu without placeholders
Replace "Action 3", "Menu A", "Option A4", "GM action" with real entries from the sub-plans above: Create
character, Create waypoint, Claim, Edit (sheet), Add to initiative, Delete, Wall here, … It is the natural
right-click hub.

### G2. Keyboard reachability
Keyboard-only play can't open the radial menu or press bar buttons today. If keyboard-only stays a goal: open the
tile menu with Right Shift + Enter, Tab and arrow navigation in panels and dialogs.

### G3. Guides rewritten UI-first
Once most phases are in, restructure `playercontrols.md` / `gmcontrols.md` / README so the UI route comes first
and the console command is the alternative. (Each sub-plan still updates the guides as it lands; this is only the
reordering.)

---

## Suggested order

Plans exist for A1 to G3 (see their links). They are written to go A1 → A4, then B1 → B5, and each plan says
which earlier ones it needs. The order below is for the phases after that.

1. **A1 to A4.** Nothing else is pleasant without panels, the command layer, a visible log and clickable answers.
2. **F1 initiative tracker** and **D1/D2 character sheet and HP/stamina.** These are what a session uses most.
3. **B1 menu**, **B2 files**, **C1/C2 sessions.** These let a player start and join without typing.
4. **F2 dice**, **D3 to D5**, **E1 to E4.** The GM tools.
5. **B3 to B5**, **G1 to G3**, **F3.** Polish.

## Status

Update this list as sub-plans get a spec, a plan, and are pushed.

| Sub-plan | Spec | Plan | Done |
|---|---|---|---|
| A1 Widget kit and panels | in the plan | [plan](../plans/2026-11-28-ui-a1-panels.md) | |
| A2 Command layer | in the plan | [plan](../plans/2026-11-28-ui-a2-commands.md) | |
| A3 Log and toasts | in the plan | [plan](../plans/2026-11-28-ui-a3-log-toasts.md) | |
| A4 Question dialogs | in the plan | [plan](../plans/2026-11-28-ui-a4-questions.md) | |
| B1 ☰ menu | in the plan | [plan](../plans/2026-11-28-ui-b1-menu.md) | |
| B2 Files | in the plan | [plan](../plans/2026-11-28-ui-b2-files.md) | |
| B3 Start screen | in the plan | [plan](../plans/2026-11-28-ui-b3-start-screen.md) | |
| B4 Settings panel | in the plan | [plan](../plans/2026-11-28-ui-b4-settings.md) | |
| B5 In-game help | in the plan | [plan](../plans/2026-11-28-ui-b5-help.md) | |
| C1 Session status, stop hosting, leave | in the plan | [plan](../plans/2026-11-28-ui-c1-session-status.md) | |
| C2 Players panel | in the plan | [plan](../plans/2026-11-28-ui-c2-players.md) | |
| D1 Character sheet | in the plan | [plan](../plans/2026-11-28-ui-d1-sheet.md) | |
| D2 HP / stamina quick changes | in the plan | [plan](../plans/2026-11-28-ui-d2-quick-hp.md) | |
| D3 Ownership and claims | in the plan | [plan](../plans/2026-11-28-ui-d3-owners-claims.md) | |
| D4 Parties | in the plan | [plan](../plans/2026-11-28-ui-d4-parties.md) | |
| D5 Deleting | in the plan | [plan](../plans/2026-11-28-ui-d5-deleting.md) | |
| E1 Wall tool | in the plan | [plan](../plans/2026-11-28-ui-e1-wall-tool.md) | |
| E2 Background and grid | in the plan | [plan](../plans/2026-11-28-ui-e2-background-grid.md) | |
| E3 Waypoints and go-to | in the plan | [plan](../plans/2026-11-28-ui-e3-waypoints.md) | |
| E4 GM toggles | in the plan | [plan](../plans/2026-11-28-ui-e4-gm-toggles.md) | |
| F1 Initiative tracker | in the plan | [plan](../plans/2026-11-28-ui-f1-initiative.md) | |
| F2 Dice roller | in the plan | [plan](../plans/2026-11-28-ui-f2-dice.md) | |
| F3 Hotbar | in the plan | [plan](../plans/2026-11-28-ui-f3-hotbar.md) | |
| G1 Tile menu cleanup | in the plan | [plan](../plans/2026-11-28-ui-g1-tile-menu.md) | |
| G2 Keyboard reachability | in the plan | [plan](../plans/2026-11-28-ui-g2-keyboard.md) | |
| G3 Guides UI-first | in the plan | [plan](../plans/2026-11-28-ui-g3-guides.md) | done |

## Decided (2026-11-28)

- **Menu:** a ☰ button in the toolbox. Panels are placed by the game (centred dialogs, popups at their button, the
  question card top right), not dragged.
- **Start screen:** yes.
- **Closing the window:** it doesn't quit (the Java version's joke); only `:q` / `:q!`.
- **Keyboard in panels:** basic keys (Enter = OK, Esc = Cancel or close, Tab = next field). Full keyboard
  navigation stays in G2.
- **D1 sheet:** a panel at the right edge that doesn't block the map. Changes wait for **Apply** (one change,
  **Revert** drops them), and closing it or opening another character's sheet with changes pending asks first.
  It edits one character at a time; several at once stay with `:c`. No double-click opening: the HUD's tab, Info
  in the action menu, and Character sheet in the tile menu open it.
- **D5 deleting:** per character (the action menu and the sheet) and per wall (the tile menu), plus **Delete all
  characters / walls** in a new GM-only ☰ → **Table** group; every delete asks first; the console commands stay.
- **E1 wall tool:** right click / drag paints, Shift + right click / drag erases, and the wall picture can be
  changed (a strip beside the toolbox with the picture and **Change picture…**; `:w`'s picture becomes it too).
- **E2 / E4:** the background, grid and the two GM toggles go in ☰ → **Table**. The TEST MODE label stays and a
  GM MODE label is added.
- **E3 waypoints:** no rename (move = the same name on another tile) and no marks on the map.
- **F1 initiative:** a strip at the top of the map under the TEST MODE / phase labels: portraits in order, current
  green, next gold, the GM's buttons at its end, End my turn for players. No strip without an order; the GM starts
  one from ☰ → Table.
- **F3 hotbar:** the slots hold favourite actions of the HUD's character, picked with a right click on a slot and
  saved in `settings.txt`.
- **G2 keyboard:** keyboard-only play is a goal. Right Shift + Enter opens the tile menu at the keyboard cursor, the
  arrows and Tab pick ring entries, and Tab / Shift + Tab / the arrows move a focus over panel and bar controls.
- **G3 guides:** `gmcontrols.md` goes in session order (21 sections). Each part starts with the UI, then the
  command after "**Or type:**". The console section ends with a command index. `playercontrols.md`'s numbered
  sections have no console commands; a last section, The console, lists the typed equivalents. Run it after A1 to
  G2; `tests/guides_check.sh` (in `make test`) keeps the rules.

## Open questions to settle per spec

- None at the moment.
