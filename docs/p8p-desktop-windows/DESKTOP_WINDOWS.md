# P8p — In the app or on the desktop

Roadmap step P8p (ARCHITECTURE.md#roadmap): one setting says whether the bench's objects open in the app or in desktop windows of their own; changing it moves every object out or back at once, and each object's desktop place is saved, so it opens where the player left it on every bench and every launch. The per-object pop-out goes. Design: [DESKTOP_WINDOWS_DESIGN.md](DESKTOP_WINDOWS_DESIGN.md). Plan: [DESKTOP_WINDOWS_PLAN.md](DESKTOP_WINDOWS_PLAN.md).

## Why

On a computer, and above all with several displays, desktop windows (P6j) are worth having: the TV on one display, the binder on another, the Board filling the main window. Getting there is tedious:

- each object is popped out by hand, by a double-click on its shelf drawing or its body (P6o), and that double-click is hard to discover;
- every bench starts with nothing popped out and no place remembered (`ResetBench`), so the player pops everything out again on every Puzzle, and moves each window back to its display;
- moving a window back and forth is buggy (2026-11-29, Mac, two displays): a double-click on an object popped out on the second display puts it at the main display's top left, then it jumps back to the second display and follows the unclicked mouse until a click;
- a torn-out page (P8o) never leaves the bench.

A player picks a way of working once and keeps it: one setting fits that better than a gesture per object per bench.

## User decisions

The user's proposal, then seven questions (the user, 2026-11-29):

- One setting, **In the app** or **On the desktop**, for the whole game. Changing it moves every object that is out to its desktop window, or back onto the bench, at once.
- The setting is the first line of a **Settings card** opened by a key on the shelf, a gear **beside the Back arrow** (the Leave tray); only there, not on the Launcher. Room for later settings.
- The **double-click no longer pops out** (the bug's path goes with it). In the app it **fills the bench** and back, on every build, as the web build does since P8f; on the desktop it does nothing.
- The **first desktop places** (nothing saved yet): beside the main window, **side by side outward** in bench order (the order the bench draws them, chosen without asking below), 16 px apart, each top kept where it was; one that does not fit goes on the next display, else left of the main window.
- **One saved place per object** for every Machine (the BW-2001's TV and the Tennis's share one); an object that keeps its proportions keeps its saved width, its height from its own shape.
- A saved place never opens off every display: one on a display since unplugged comes back on one.
- A **torn-out page** is a desktop window of its own on the desktop, where it is dropped; its place is not saved (it lasts as long as the bench).
- Desktop windows are **ordinary windows**: a click on the main window may bring it in front of them, as now.

Chosen without asking (overturn any):

- The setting starts **In the app** (today's behaviour, and the web's).
- Where there are no desktop windows (the web build, `--one-window`) the card would be empty: the gear is not on the shelf there, and the setting is read as In the app.
- The card is a popup above the gear: "Settings", then "Windows" and a two-way choice, **In the app · On the desktop** (`Choice`, ControlHeight high); a click elsewhere closes it; a change applies at once and is saved.
- The Brief (glued to the Board) and the Debug window stay on the bench in both settings.
- A place is saved when a desktop window's place or size has changed and no mouse button is down (the end of a drag or a resize), in desktop logical px, beside the reading size in `settings.txt`.
- "Bench order" is the order the bench draws its windows: TV, knob box, the torn-out pages, the binder, analyzer, scope, keyboard. An object coming out later with no saved place goes beside the main window in the first free place outward, past the desktop windows already out there: one rule for a bench's start, a switch and a later show.
- The command line's `--desktop` and `--text-size` are for the run: never saved.
- Back in the app, an object goes where it was on the bench before it went out, else its default place, shrunk in proportion to fit (as P6o's pop-in); an object filling the bench stops filling before it goes out.
- A saved place is kept on a display when it is used (the object's first show on a bench, or a switch to the desktop), not while displays change during a bench.
- `--pop` goes; `--desktop` starts the run On the desktop (not saved); `--settings FILE` reads and writes the settings there, as `--progress FILE` does the progress (a `--screenshot` without it touches none).
- The main window's own place is not saved (Later).

## What the player sees

1. The shelf's Leave tray holds two cells: the Back arrow, then a gear ("Settings"). Not on the web build or with `--one-window`.
2. A click on the gear opens the Settings card above it: "Settings", a line "Windows" with **In the app · On the desktop**, the current one lit. A click elsewhere closes it.
3. **In the app** (the default): every object comes out on the bench, as now. A double-click on an object's shelf drawing, or on its drag zone (a case's body off its controls, the binder's cover; the TV's glass), fills the bench with it; a second puts it back where it was (P8f's rule, now on every build). The Machine slot's double-click fills the bench with its first object (the TV when there is one).
4. **On the desktop**: every object but the Brief and the Debug window comes out in a desktop window of its own, drawn the same, with no title bar. The first time (nothing saved), beside the main window, side by side outward in bench order (TV, knob box, torn-out pages, binder, analyzer, scope, keyboard), 16 px apart, tops kept. For example: the main window filling a 1440 × 900 display, a 1920 × 1080 display to its right, the TV (440 wide) at x 1456, the binder (600) at x 1912, the keyboard (640) at x 2528; one that would cross 3360 goes on the next display to the right, else left of the main window, else stays where it is. A double-click does nothing.
5. Moved or resized on the desktop, an object is saved there: it opens there on the next bench and the next launch, whatever the Machine, the TV, keyboard and knob box at their saved width. A saved place on a display that is no longer there comes back on the display holding most of it, else the nearest, moved inside it (shrunk in proportion when larger).
6. Switching the card from In the app to On the desktop: every object that is out goes at once to its saved place, else beside (§4); from On the desktop to In the app: each goes back onto the bench where it was before it went out, else at its default place, shrunk to fit. Put-away objects follow the setting when they next come out.
7. A torn-out page (P8o) on the desktop: a desktop window of its own, dropped where the tab was let go (off the binder, anywhere on the desktop, kept on a display); a `--sheets U3:out` one beside the main window; switching moves the torn-out pages too, in bench order (before the binder). Its × still throws it away.
8. `bw_ui … --desktop` starts On the desktop; `--settings FILE` uses that settings file (read, and written by the card and the saved places); a `--screenshot` composes every window on the desktop's layout, as now.

## What is new

1. **The settings** (`src/view/settings`, new; `src/view/reading_size` narrowed; `src/ui/progress_store`): one `Settings` (reading size, windows, a place per object) parsed from and written to `settings.txt`; the store keeps it.
2. **Places on the desktop** (`src/view/bench_places`): side by side outward from the main window (replacing `BesidePlace`); a saved place kept on a display.
3. **The bench under the setting** (`src/ui/bench`): popped out follows the setting, not a per-object flag; the switch; saved places used and kept; the double-click fills the bench (`TogglePop` becomes `ToggleFill`, `PopOnDoubleClick` `FillOnDoubleClick`, `PopOutAtStart` gone).
4. **The Settings card and the gear** (`src/ui/settings_card`, new; `src/ui/shelf`, `src/ui/shelf_drawings`): the shelf's new item and its popup; the Machine slot's double-click.
5. **Torn-out pages on the desktop** (`src/ui/sheet_window`, `src/ui/manual_window`).
6. **Flags** (`src/view/bench_options`, `src/ui/bench_setup`, `src/ui/main`): `--desktop`, `--settings FILE`; `--pop` removed.

Untouched: the kernel, Parts, Machines, the renderers (`gpu_render.cpp`, `gpu_render_web.cpp`: multi-viewports as P6j left them), the Launcher.

## Tests

- Unit (`[view]`): `settings: the file's lines written and read back`, `settings: unknown and bad lines skipped, the rest kept`, `settings: no file is the defaults` (the reading size's file case folded into the first); `bench places: side by side outward, 16 px apart, tops kept`, `bench places: one that does not fit goes on the next display`, `bench places: left of the main window when the right is full`, `bench places: past the desktop windows already out`, `bench places: no room anywhere, it stays`, `bench places: a saved place on a display is kept`, `bench places: across two displays, on the one holding most of it`, `bench places: on a display gone, on the nearest`, `bench places: larger than its display, shrunk in proportion`; of the P6j `BesidePlace` cases, `beside, moved up to fit the display's bottom` and `on a display further left, at its edge nearest the main window` rewritten on the new function, the four the new cases cover removed; `bench options: a file's bench flags` gains `--desktop`, `--settings`; `bench options: usage errors` gains `--pop`; `machine slot:` loses `PopAll`'s case; `shelf layout: the narrow cells where the BW-2001's Shelf does not fit` gains the gear's cell.
- Screenshots (release, viewed; the places as this host's displays allow, judged against the rule): the BW-2001 `--desktop` (TV, binder and keyboard beside the main window, side by side); the same with `--settings` holding saved places, one on a display that does not exist (it comes back on one); the gear and the card open (`--tap` on the gear); the card switched to On the desktop by a second tap (every object out), then back; In the app, a `--double-tap` on the TV (it fills the bench); `--sheets U3:out --desktop` (a torn-out page beside).
- Speed: the BW-80 `--desktop` with the binder and the TV out: ratio and UI ms against In the app.
- Sanitizers: the new `[view]` cases under debug once (new C++ logic; no kernel, Part, builder or device change).
- The web preset built (the gear absent, the double-click's fill unchanged). The full release suite.
- Only the user, on the Mac with two displays: the first switch's places; a window moved to the second display reopening there on the next Puzzle and after a relaunch; a display unplugged; the bug of 2026-11-29 gone (no window follows the mouse after a switch or a double-click); a torn-out page dropped on the second display.

## Later

- The main window's place and size saved.
- Pinned sheets and torn-out pages saved across benches.
- A setting for a single object (the TV on the desktop, the rest in the app).
- Desktop windows kept in front of the main window (the user, 2026-11-29: ordinary windows for now).
