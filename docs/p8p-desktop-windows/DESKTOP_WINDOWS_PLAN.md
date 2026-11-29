# P8p — In the app or on the desktop — Implementation Plan

Spec: [DESKTOP_WINDOWS.md](DESKTOP_WINDOWS.md). Design: [DESKTOP_WINDOWS_DESIGN.md](DESKTOP_WINDOWS_DESIGN.md).

## Status

| Phase | Description | Commit |
|---|---|---|
| 1 | Settings value and store | `00b7113` |
| 2 | Places on the desktop | `a7e7363` |
| 3 | The bench under the setting, flags | `f4cfdcf` |
| 4 | Settings card, gear, torn-out pages | |
| 5 | Docs, release check | |

## Phase 1 — Settings value and store

1. `src/view/settings.{hpp,cpp}`: `WindowsMode`, `Settings`, `SettingsText`, `ParseSettings`, the object names moved from `bench_options.cpp` (design §1); `Area` is `bench_places.hpp`'s.
2. `reading_size`: `SettingsText(int)` and `ParseReadingSize` removed, their file case folded into `tests/view/settings_test.cpp`'s three (design §1); `Area::operator==`.
3. `SettingsStore` keeps a `Settings` (`For` loads, `settings()`, `save()`), `--settings FILE` parsed (`Options::settings`) and read in `For`; `--away` through `ObjectNamed`; `main.cpp` passes the store mutable, the reading-size saver through it, `--text-size` kept out of `Settings`.

Fence: release `ctest --preset release -j -R "^(settings|reading size|bench options): "`; a Counter Puzzle `--screenshot` with `--settings` on a scratch file holding `text-size 24` (the Brief at 24 px), viewed. Commit: `view: the settings as one value, windows and places (P8p phase 1)`.

## Phase 2 — Places on the desktop

1. `LeavesBench`, `SideBySide`, `OnADisplay` (design §2); `BesidePlace` kept until phase 3 removes its caller (`PopOutFrom`), then removed.
2. The nine new `bench places:` cases; the two P6j cases rewritten on `SideBySide` (design §2); the other four stay until phase 3 removes `BesidePlace`.

Fence: release `-R "^(bench places): "`; debug `ctest --preset debug -R "^(settings|bench places): "` (new logic, sanitizers once). Commit: `view: desktop places side by side and kept on a display (P8p phase 2)`.

## Phase 3 — The bench under the setting, flags

1. `bench.{hpp,cpp}`: `SetWindowsMode`, `WindowsModeNow`, `SetSettings`, `SwitchWindows`, `KeepPlaces`, `DesktopAreas`, `ToggleFill`, `FillOnDoubleClick`; the first-show rule (`shown_`, `first_`, `benchAt_`, `settle_`, `last_`); `popped_`, `popAtStart_`, `PopOutAtStart`, `PopOutFrom`, `PopInSized`, `TogglePop`, `PopOnDoubleClick` gone; `BesidePlace` and its four remaining cases gone (design §2, §3).
2. The seven windows' `PopOnDoubleClick` → `FillOnDoubleClick`, the TV glass's `ToggleFill`; the shelf's double-clicks (`second`) as design §4 (fill in the app, ignored on the desktop), the tooltip, the Machine slot's desktop branch, `PopAll` and `SlotObject::popped` gone with their test's field.
3. `bench_options`: `--desktop`; `--pop` gone; `bench_setup.cpp`'s check gone; `focus.hpp`/`focus_test.cpp` comments; `main.cpp`: `SetWindowsMode` (`--desktop`, the web, `--one-window`), `SetSettings`, `KeepPlaces` before `Render`, the Board's cover by the mode (design §3, §6).

Fence: release `-R "^(bench options|machine slot|bench places|shelf layout): "`; screenshots viewed (this host's displays printed first; `--settings` on scratch copies): the BW-2001 `--desktop --manual user` (TV, binder, keyboard side by side as §2's rule gives on them), with `--settings` holding a TV place on a display and one at x 9000 (both shown on a display; the file unchanged after the run), and In the app `--double-tap` on the TV (it fills the bench); the web preset built. Commit: `ui: the bench's objects in the app or on the desktop by one setting (P8p phase 3)`.

## Phase 4 — Settings card, gear, torn-out pages

1. `Item::Settings` and its gear drawing; its `kItems` entry in the Leave tray, absent without viewports; `settingsClicked`, `settingsAt` above the gear; the `shelf layout:` case's first tray two cells (design §4).
2. `src/ui/settings_card.{hpp,cpp}`; `main.cpp` opens it, on a change `SwitchWindows`, `ManualWindows::switchWindows`, `save()`.
3. `SheetWindow` on the desktop, its first-show rule and `again()`; `ManualWindows::switchWindows`; a drop off the binder on bare desktop checked (design §5).

Fence: release `-R "^(bench options|shelf layout|machine slot): "`; screenshots viewed: `--tap` on the gear (the card); the gear then On the desktop (every object out, beside), then back; `--window 1080:810` (the shelf fits); the BW-1 `--sheets U3:out --desktop`; the web preset built (no gear). Commit: `ui: the Settings card on the shelf, torn-out pages on the desktop (P8p phase 4)`.

## Phase 5 — Docs, release check

1. GLOSSARY, ADD_INSTRUMENT.md, ADD_CONNECTOR_DEVICE.md, AGENTS.md, README_SPEC.md (design §7); README regenerated.
2. Speed: the BW-80 `--desktop --manual user` against without (ratio, UI ms).
3. The full release suite; the ARCHITECTURE row done; this plan cut to the table and notes.

Fence: the full release suite; the screenshots of phases 3 and 4 again. Commit: `docs: P8p done, windows in the app or on the desktop (P8p phase 5)`.

## Implementation notes

- Docs review (2026-11-29, before phase 1), fixed: a first show or an `OnADisplay` move no longer saved (`KeepPlaces` compares with the area it last saw, `settle_` skips the bench's own placing); `--desktop` and `--text-size` kept out of `Settings` (never written); the mode set from `--desktop`, the web and `--one-window`, `WindowsModeNow` checking the live viewport flag (Wayland); one first-show rule for a bench's start, a switch and an object away during it (back in the app at its bench place, never its desktop one), in the bench's draw order (the spec's example and the torn-out pages' order rewritten); `DesktopAreas` every window off the main viewport (`Active || WasActive`, pending places, the torn-out pages); a desktop double-click ignored on every item; the shelf's tooltip, `SlotObject::popped`'s test field, the `shelf layout:` case, the anchored `-R` patterns, `kObjects`' size, `Choice`'s array, the card above the gear; four `BesidePlace` cases dropped as covered by the new ones; the docs that name the removed calls (AGENTS' helpers, ADD_INSTRUMENT, ADD_CONNECTOR_DEVICE, README_SPEC, the real GLOSSARY entries); screenshots judged against this host's displays, `--settings` on scratch copies.
- Phase 1 (2026-11-29): as designed; `--settings` got its own case, `bench options: --settings` (beside `--progress`'s), not a line in `a file's bench flags`. A bad `text-size` line is now skipped (the earlier good one kept) where `ParseReadingSize` reset it to 16. Checks: release `^(settings|reading size|bench options): ` (20 cases); a Counter Puzzle shot with `--settings` holding `text-size 24` viewed (the Brief at 24 px; the file unchanged).
- Phase 2 (2026-11-29): as designed; `OnADisplay` and `no room anywhere` gained a second check each (no displays known; too tall beside). Checks: release `^(bench places): ` (23 cases); debug `^(settings|bench places): ` (26 cases, sanitizers clean).
- Phase 3 (2026-11-29): the bench has no window-name table (the windows' headers are heavy): `FillOnDoubleClick`, called in every object's window each frame, records its window and frame, which `SwitchWindows`, `KeepPlaces` and the first show read. `SwitchWindows` only resets the first shows (and turns a fill into its bench place); the first show does the rest, in draw order. `SideBySide` changed from "past the furthest window out" to "the first free column outward" (design §2): with a saved TV far left on the external display, the unsaved keyboard stayed on the bench although the gap beside the main window was free; the first switch's places are the same. `--desktop` is a launcher flag (beside `--one-window`); `bench options: usage errors` checks `--pop tv` unknown. Checks: release `^(bench options|machine slot|bench places|shelf layout|focus|settings): ` (55 cases); screenshots on this host (the laptop 1512 × 982 main, a 3008 × 1692 display up and left), viewed: the BW-2001 `--desktop --manual user` (no room right of the main window: TV, binder, keyboard outward to the left on the external display, tops kept), with `--settings` holding a TV place on the external display and the binder at x 9000 (the TV there, the binder back on the laptop's right edge, the keyboard left of the main window; the file unchanged after the run), In the app a `--double-tap` on the TV (it fills the bench); the web preset built.
- Phase 4 (2026-11-29): as designed; the card's "Windows" is a `BigText` beside a `kBig` `Choice` (one line height); `SheetWindow::place` holds the first-show rule; the dragged tab's ghost is drawn on the app window under the pointer on the desktop (the main window's only, before). A drop on bare desktop (outside every app window) cannot be scripted (scripted fingers stay in the window): left to the user's check. Checks: release `^(bench options|shelf layout|machine slot|bench places|settings): ` (43 cases); screenshots viewed: the gear beside the Back arrow; `--tap` on it (the card above it, In the app lit); then On the desktop (TV, binder, keyboard out to the left on the external display), then In the app again (each back where it was on the bench); `--window 1080:810` (the shelf fits, narrow cells); the BW-1 `--sheets U3:out,U1 --desktop` (the torn-out page beside the main window, the binder further out); the web preset built.
