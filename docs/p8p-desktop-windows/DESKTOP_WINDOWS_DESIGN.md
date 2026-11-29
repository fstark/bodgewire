# P8p — In the app or on the desktop — Design

How [DESKTOP_WINDOWS.md](DESKTOP_WINDOWS.md) is built. Plan: [DESKTOP_WINDOWS_PLAN.md](DESKTOP_WINDOWS_PLAN.md). Numbers in parentheses (§3) are the spec's items.

The renderers, the multi-viewports (P6j), the Launcher, the kernel and the Machines are untouched. New: a `Settings` value with its file format, two pure place functions, the Settings card. Changed: the bench's pop-out state becomes one setting for the run instead of a flag per object, an object's first show on a bench (or after a switch) places it by one rule in each setting, the double-click fills the bench on every build, a torn-out page can have its own viewport, and the settings store keeps the whole `Settings`.

## Files

| File | Change |
|---|---|
| `src/view/settings.{hpp,cpp}` (new) | `Settings`, `WindowsMode`, `ParseSettings`, `SettingsText`, the objects' names (§1) |
| `src/view/reading_size.{hpp,cpp}` | `SettingsText` and `ParseReadingSize` move to `settings` (§1) |
| `src/view/bench_places.{hpp,cpp}` | `SideBySide` replaces `BesidePlace`; `OnADisplay`; `LeavesBench` (§2) |
| `src/view/machine_slot.{hpp,cpp}` | `PopAll` and `SlotObject::popped` removed (§4) |
| `src/view/bench_options.{hpp,cpp}` | `--settings FILE`, `--desktop`; `--pop` removed; `kObjects` read from `settings` (§1, §6) |
| `src/view/focus.hpp` | `bringOut`'s comment (no `--pop`) |
| `src/view/CMakeLists.txt` | `settings.cpp` |
| `src/ui/progress_store.{hpp,cpp}` | `SettingsStore` keeps a `Settings`: `settings()`, `save()`; `--settings` (§1) |
| `src/ui/bench.{hpp,cpp}` | the setting, the first-show rule, the switch, saved places kept, `ToggleFill`, `FillOnDoubleClick`, `DesktopAreas` (§3) |
| `src/ui/settings_card.{hpp,cpp}` (new) | the card's popup (§4) |
| `src/ui/shelf_drawings.{hpp,cpp}` | `Item::Settings`, the gear (§4) |
| `src/ui/shelf.{hpp,cpp}` | the gear's entry, `settingsClicked`/`settingsAt`; the double-clicks; the tooltip (§4) |
| `src/ui/tv_window.cpp`, `keyboard_window.cpp`, `matrix_keyboard_window.cpp`, `knob_window.cpp`, `scope_window.cpp`, `analyzer_window.cpp`, `manual_window.cpp` | `PopOnDoubleClick` → `FillOnDoubleClick`; the TV's glass `TogglePop` → `ToggleFill` (§3) |
| `src/ui/sheet_window.{hpp,cpp}`, `src/ui/manual_window.{hpp,cpp}` | a torn-out page on the desktop and through a switch (§5) |
| `src/ui/main.cpp`, `src/ui/bench_setup.cpp` | the store passed mutable, the mode set, the card, `KeepPlaces` each frame, the flags (§1, §3, §6) |
| `src/ui/CMakeLists.txt` | `settings_card.cpp` |
| `tests/view/settings_test.cpp` (new), `reading_size_test.cpp`, `bench_places_test.cpp`, `machine_slot_test.cpp`, `bench_options_test.cpp`, `shelf_layout_test.cpp`, `focus_test.cpp` (a comment), `tests/CMakeLists.txt` | §1–§6 tests |
| `docs/GLOSSARY.md`, `docs/recipes/ADD_INSTRUMENT.md`, `docs/recipes/ADD_CONNECTOR_DEVICE.md`, `AGENTS.md`, `docs/README_SPEC.md`, `README.md`, `docs/ARCHITECTURE.md` | §7 |

## 1. The settings (spec §2, §5, §8)

### `src/view/settings.hpp` (new)

```cpp
enum class WindowsMode : std::uint8_t { App, Desktop };

// The player's settings (settings.txt beside the Progress; localStorage["bodgewire.settings"] on
// the web): the pages' reading size (2026-11-27), where the bench's objects open (P8p), and each
// object's saved desktop place (P8p), in desktop logical px; none for the Brief and Debug.
struct Settings {
    int readingSize = kReadingSizes.front();
    WindowsMode windows = WindowsMode::App;
    std::array<std::optional<Area>, kBenchObjects> places{};
    bool operator==(const Settings&) const = default;
};

// "# Bodgewire settings", "text-size 20", "windows desktop", then one "place tv 1456 16 440 422"
// a saved place (x y width height, whole px), objects in BenchObject order.
std::string SettingsText(const Settings& settings);
// Never fails: blank and '#' lines, unknown lines, and a bad value skipped (that line only:
// the default, or the place left unsaved); the last of a repeated line wins.
Settings ParseSettings(std::string_view text);

// The objects' names in the file and on the command line (`--away`): manual, tv, keyboard, knob,
// analyzer, scope. nullopt for another name.
std::optional<BenchObject> ObjectNamed(std::string_view name);
std::string_view ObjectName(BenchObject object);  // "" for the Brief and Debug
```

`kObjects` moves from `bench_options.cpp` to `settings.cpp`, sized to its six entries (today `std::array<…, 7>` with an empty seventh); `bench_options.cpp`'s `Named<BenchObject>(kObjects, …)` for `--away` becomes `ObjectNamed`, with the same usage error. A place for the Brief or Debug, or a width or height under 1, is skipped. Whole px read with `std::from_chars`, as `text-size` is now; negative x and y allowed (a display left of or above the main one). `Area` gains `bool operator==(const Area&) const = default;`.

`reading_size.hpp` keeps `kReadingSizes`, `NextReadingSize`, `IsReadingSize`; `SettingsText(int)` and `ParseReadingSize` go (their one user, `SettingsStore`, now reads `Settings`).

### `src/ui/progress_store.hpp`

```cpp
class SettingsStore {
public:
    static SettingsStore For(const Options& options);  // after SDL_Init; reads at once
    Settings& settings() { return settings_; }         // as saved, changed in place by the run
    void save() const;                                 // settings() written
private:
    Where where_; std::filesystem::path file_; Settings settings_;
};
```

`For`: `--settings FILE` gives `Where::File` at that path, even with `--screenshot` (as `--progress`); else as now (the pref path, nothing for a `--screenshot`, the browser on the web). It reads at once (`ParseSettings` of the file's text; missing: the defaults).

The run's overrides stay out of `Settings`, so they are never written: `--text-size` goes to `SetReadingSize` only (as now: `options.textSize.value_or(settings.settings().readingSize)`), `--desktop` to `SetWindowsMode` only (§3). What is written is what the player changed: the aA key (`readingSize`), the card (`windows`), a desktop window moved (`places`).

`main.cpp`: `SettingsStore settings = SettingsStore::For(options)` (no longer const), passed to `RunBench` as `SettingsStore&`; the reading-size saver sets `settings.settings().readingSize` and calls `save()`.

### Tests (`tests/view/settings_test.cpp`, `[view]`)

- `settings: the file's lines written and read back`: 20 px, desktop, the TV at (1456, 16, 440, 422) and the scope at (−1200, 40, 680, 520): `ParseSettings(SettingsText(s)) == s`; the text's lines in order. (Covers the old `reading size: the settings file's text-size line, written and read back`, which goes.)
- `settings: unknown and bad lines skipped, the rest kept`: `text-size 17`, `windows sideways`, `place brief 1 2 3 4`, `place tv 1 2 0 4`, `place tv 1 2 x 4`, `colour red` beside good lines: the good ones read, the rest defaults.
- `settings: no file is the defaults`: `ParseSettings("")`: 16, App, no place.

## 2. Places on the desktop (§4, §5)

### `src/view/bench_places.hpp`

```cpp
// Whether `object` can be in a desktop window (P8p): every object but the Brief and Debug.
bool LeavesBench(BenchObject object);

// Where objects going to the desktop with no saved place go (P8p; P6j's BesidePlace for one),
// in the order given, each beside the main window, side by side outward (below); an object
// neither side fits stays where it is (its own area returned). `already`: the desktop windows
// out; those right of `main` (x ≥ its right edge) or left of it (right edge ≤ its x) push the
// first place out on that side. `displays`: work areas. One result per object.
std::vector<Area> SideBySide(std::span<const Area> objects, std::span<const Area> already,
                             Area main, std::span<const Area> displays);

// A saved place as it will be shown (P8p): as is when one display holds it whole; else on the
// display holding most of it, else (on none: a display unplugged) the nearest display by the
// centres' distance; shrunk in proportion to fit that display's work area, then moved just
// enough to lie inside it. As is when there are no displays.
Area OnADisplay(Area place, std::span<const Area> displays);
```

`SideBySide`, for an object `w × h` at top `y` (implemented in phase 3; phase 2's "past the furthest `already`" left no room between the main window and a saved window far out):

- Right side: `x` starts at `main.x + main.width + kBenchMargin`. For each display `d` with `d.x + d.width > x`, in increasing `d.x`: `x = max(x, d.x)`; while the column `[x, x + w)` crosses a window taken (`already`, and those placed before it, by x alone), `x` moves to that window's right edge plus `kBenchMargin`; the first display with `x + w ≤ d.x + d.width` and `h ≤ d.height` takes it.
- Else the left side, mirrored: the right edge starts at `main.x − kBenchMargin`, displays in decreasing `d.x`, a crossed window pushes it to that window's left edge minus `kBenchMargin`; it takes it when `right − w ≥ d.x` and `h ≤ d.height`.
- `y = clamp(y, d.y, d.y + d.height − h)` on the display taken.

`BesidePlace` goes: its one caller (`PopOutFrom`) goes in §3. Of its six cases, the two whose rule is not in a new case are rewritten on `SideBySide` with one object and no `already`, same numbers: `bench places: beside, moved up to fit the display's bottom` and `bench places: on a display further left, at its edge nearest the main window`. The other four ("right of the main window, its top kept", "left … when the right has no room", "no room either side", "a second display right of the first") are the new cases below and go.

### Tests (`tests/view/bench_places_test.cpp`)

Displays: A (0, 0, 1440, 900) holding the main window (0, 25, 1440, 875), B (1440, 0, 1920, 1080) to its right.

- `bench places: side by side outward, 16 px apart, tops kept`: TV (440 × 422 at y 16), binder (600 × 500 at y 210), keyboard (640 × 230 at y 470), in that order: x 1456, 1912, 2528; y 16, 210, 470 (the spec's §4 example).
- `bench places: one that does not fit goes on the next display`: B (1440, 0, 1000, 1080) and C (2440, 0, 1920, 1080), the same three: the TV at 1456, the binder (it would cross B's edge at 2512) at C's 2440, the keyboard at 3056.
- `bench places: left of the main window when the right is full`: only A and L (−1920, 0, 1920, 1080): the TV at −456 (its right edge 16 px left of the main window), the binder at −1072.
- `bench places: past the desktop windows already out`: `already` holds (1456, 16, 440, 422); a lone scope (680 × 520) goes at 1912; with only (2800, 16, 440, 422) out, at 1456 (the gap before it).
- `bench places: no room anywhere, it stays`: only A: the object's own area.
- `bench places: a saved place on a display is kept`: (2000, 100, 440, 422) on B: as is.
- `bench places: across two displays, on the one holding most of it`: (1300, 100, 440, 422) (140 px on A, 300 on B): (1440, 100).
- `bench places: on a display gone, on the nearest`: (4000, 100, 440, 422): B's centre nearer than A's: (2920, 100).
- `bench places: larger than its display, shrunk in proportion`: (1440, 0, 2400, 1200): 1920 × 960 (B's width the limit) at (1440, 0).

## 3. The bench under the setting (§3, §4, §5, §6)

### `src/ui/bench.hpp`

```cpp
// Where the bench's objects open (P8p), for the run (a fresh bench keeps it): App where there
// are no desktop windows (WindowsModeNow also checks ImGuiConfigFlags_ViewportsEnable each call:
// the web build, --one-window, and Wayland, where ImGui clears it at the first NewFrame).
void SetWindowsMode(WindowsMode mode);
WindowsMode WindowsModeNow();
// The run's saved places, read by PlaceNext (a first show) and written by KeepPlaces; set once
// per bench, after ResetBench.
void SetSettings(Settings* settings);
// The Settings card's change: SetWindowsMode(mode), and every object out comes to its first show
// again from the next frame (below); those away do at their next show.
void SwitchWindows(WindowsMode mode);
// After every bench window this frame, before Render: a desktop window the player moved or
// resized (the mouse up, not placed by the bench in the last two frames) has its place copied
// into the settings. True when one changed (the caller saves).
bool KeepPlaces();
// Every window on the desktop now, outside the main viewport (the objects, torn-out pages;
// not tooltips, popups or children), with what is placed for the next frame.
std::vector<Area> DesktopAreas();

bool PoppedOut(BenchObject object);  // WindowsModeNow() == Desktop && LeavesBench(object)
// In the app: fills the bench, or back (P8f's, now on every build). On the desktop: nothing.
void ToggleFill(BenchObject object, const char* window);
void FillOnDoubleClick(BenchObject object);  // PopOnDoubleClick's zone, ToggleFill's action
```

`PlaceNext(BenchObject, ImVec2 first)` keeps its signature and its nine call sites (TV, keyboard, matrix keyboard, knob, scope, analyzer, binder, Brief, Debug). `PopOutAtStart`, `TogglePop`, `PopOnDoubleClick`, `PopOutFrom`, `PopInSized`, and the `popped_` and `popAtStart_` arrays go.

**The first show.** `bench.cpp` keeps per object `shown_[i]` (false: its next `PlaceNext` is a first show), `first_[i]` (its first bench area: the default place with its pivot turned into a top left, its first size, through `PlaceNext`'s small-bench rule; computed in every `PlaceNext`, as now), `benchAt_[i]` (`std::optional<Area>`: where it last was on the bench, set when it leaves it), and `settle_[i]` (frames since the bench placed it). A first show sets position and size `ImGuiCond_Always`, from the next rules, then `shown_[i] = true`, `settle_[i] = 2`:

- In the app, or an object that does not `LeavesBench`: `benchAt_[i]` through `FitBench`/`ReturnPlace` (P6o's pop-in rule) if set, else `first_[i]`. `OnBench()`.
- On the desktop: the saved place (`settings->places[i]`) through `OnADisplay(…, Displays())`; else `SideBySide({from}, DesktopAreas(), MainArea(), Displays())[0]`, where `from` is the window's current area when it exists and is on the main viewport (it was on the bench), else `first_[i]`. Its own viewport (the `NoAutoMerge` window class, as popped out now). An object that keeps its proportions (`KeepsAspect`) gets the saved width; its height comes from `KeepAspect`'s callback, which ImGui applies after `SetNextWindowSize` (`CalcWindowSizeAfterConstraint`).

Later frames: where ImGui has it (`FirstUseEver`, as now). `ResetBench` clears every array (`shown_` false: every object's first show on a new bench) and keeps the mode.

**The order.** First shows happen in the order the bench draws its windows (main.cpp: Brief, TV, knob box, the binder's torn-out pages then the binder, analyzer, scope, keyboard, Debug), each seeing the ones placed before it in `DesktopAreas()` (their pending `at_`/`size_` included, and windows `Active || WasActive`: one drawn later this frame is not yet `Active`). Windows still on the bench lie inside the main window, so they push nothing (§2's `already` rule). One rule for a bench's start and a switch.

**`SwitchWindows(mode)`.** `SetWindowsMode(mode)`; every object's `shown_` false. For each `LeavesBench` object whose window exists and is active (a name table in bench.cpp: `kTvWindowName`, both keyboards', `kKnobWindowName`, the analyzer's, the scope's, `kManualWindowName`): filling the bench, unfilled first (`filledFrom_` is its area, not the filled one); to the desktop, `benchAt_[i]` = its current area. `letGo_` set, so a window move in progress is stopped as `FillFrom` does (the card is a click on the main window, so none is expected). An object away during the switch has `shown_` false too: back in the app it comes out at `benchAt_` or `first_`, never at its desktop coordinates.

**`KeepPlaces()`.** For each `LeavesBench` object on the desktop whose window is active this frame: `settle_[i] > 0` is counted down and nothing else (the bench placed it); else, unless `ImGui::IsAnyMouseDown()`, its area (pos and size rounded to whole px) against `last_[i]`, the area seen at its last call; different: `last_[i]` and `settings->places[i]` set, true. `last_[i]` is set at every call, so a first show (or the `OnADisplay` move of a saved place) is never saved: only the player's move or resize is.

**`ToggleFill`.** The current `TogglePop`'s no-viewport branch, taken whenever `WindowsModeNow() == App`; on the desktop it returns at once.

This removes every code path that moves a window across viewports on a double-click: the 2026-11-29 bug (a window that follows the mouse after the double-click's pop-in) has no trigger left. The switch is a click on the card in the main window.

### `main.cpp`

`main()`: `SetWindowsMode(options.desktop ? Desktop : settings.settings().windows)` once before the first screen; for the web build (`__EMSCRIPTEN__`) and `--one-window`, `App` (and `WindowsModeNow` checks the live flag, above). `RunBench`: `SetSettings(&settings.settings())` after `ResetBench`; the `--pop` loop goes; the Board's cover (`setCovered`) counts the TV and the knob box only when `WindowsModeNow() == App` (the `onBench` lambda's `options.bench.pop` goes); after the bench's windows and the card, before `ImGui::Render`: `if (KeepPlaces()) settings.save();`.

`KeepPlaces` costs seven `FindWindowByName` and compares a frame; nothing is written while still.

### Tests

The bench's state is ImGui's; its rules are §2's pure functions. Screenshots (Checks) show the rest.

## 4. The Settings card and the gear (§1, §2, §3)

### `src/ui/settings_card.hpp` (new)

```cpp
// The Settings card (P8p): a popup above the shelf's gear, "Settings" then one line a setting:
// "Windows" with In the app · On the desktop (Choice). A click elsewhere closes it.
class SettingsCard {
public:
    void open(ImVec2 at);  // its bottom left at `at` (Shelf::settingsAt), opening upwards
    // Each frame, after the shelf. The mode chosen when it changed this frame (the caller calls
    // SwitchWindows, ManualWindows::switchWindows, sets Settings::windows and saves).
    std::optional<WindowsMode> draw();
};
```

Built on `QuestionPopup`'s way (an ImGui popup, `SetNextWindowPos(at, Always, {0, 1})`, `NoMove | NoTitleBar | AlwaysAutoResize`), its lit choice `WindowsModeNow()`; `constexpr std::array<const char*, 2> kWindows{"In the app", "On the desktop"}; Choice("##windows", kWindows, index)`. Mouse and finger alike (`Choice` is ControlHeight high).

### `src/ui/shelf_drawings` and `src/ui/shelf`

`Item::Settings` after `Item::Leave`; `kItems` gains `{Item::Settings, "Settings", Tray::Leave, 1}` second (17 entries). `DrawItem`'s gear: a toothed wheel of eight teeth round a hole, in the Leave arrow's colours. Left out of `items` (as the Brief is) when `WindowsModeNow()` cannot be Desktop (no `ImGuiConfigFlags_ViewportsEnable`). A click sets `settingsClicked` and `settingsAt` (the gear cell's own `min.x - kTrayPad`, `origin.y - cellGap`: the card opens above the gear); `main` opens the card there.

The double-clicks (`second`, the second click of one):

- In the app: as the no-viewport branches do now, on every build: the Machine slot fills the bench with its first object (the TV when there is one); the binder and an Instrument `bringOut` then `ToggleFill`.
- On the desktop: the second click is ignored on every item (a double-click is one click): no `bringOut`, no fill.

The Machine slot's desktop branch (`PopAll`) goes; `SlotObject::popped` goes with `PopAll` (`shelf.cpp:208`'s `PoppedOut(m.object)` field dropped), and `machine_slot_test.cpp`'s two remaining cases lose the third field of their initialisers. The tooltip (`shelf.cpp` "double-click: its own window, or back"): "double-click: the bench filled, or back" in the app, none on the desktop (`windows` becomes `WindowsModeNow() == App`).

The shelf grows by one cell (`ShelfMetricsFor` picks the narrow cells sooner). `shelf layout: the narrow cells where the BW-2001's Shelf does not fit` models the real shelf: its first tray becomes two cells, and the checks stay (the BW-2001's shelf is then 1126 px wide in normal cells, 1002 in narrow: still normal at 1264, narrow at 1064).

## 5. Torn-out pages on the desktop (§7)

### `src/ui/sheet_window.hpp`

```cpp
void again();  // a switch: its next draw is a first show (as an object's, §3)
```

`SheetWindow` keeps its own `benchAt_` (`std::optional<Area>`) and `shown_`. `draw`: In the app `OnBench()`, on the desktop the `NoAutoMerge` class (as `PlaceNext`). Its first show (`first_` now, or after `again()`), position and size `Always`:

- In the app: `benchAt_` through `FitBench`/`ReturnPlace`, else the drop point `at_` clamped into the bench (as now), else the cascade place.
- On the desktop: the drop point `at_` (desktop coordinates, ImGui's with viewports on) through `OnADisplay`; with none (`--sheets U3:out`, or a switch), `SideBySide({its current area on the bench, else its cascade place}, DesktopAreas(), MainArea(), Displays())`. A page on the bench going out sets `benchAt_` first.

`ManualWindows::switchWindows()`: `again()` on each torn-out page; called by `main` with `SwitchWindows`. The pages are drawn before the binder (`ManualWindows::draw`), so they take their places before it, in the bench's draw order (§3). `DesktopAreas` sees them (every window off the main viewport), so an object coming out later does not land on one.

`ManualWindows`'s drop (`off`): unchanged test (outside the binder's window). With the mouse captured during the drag, the SDL3 backend reports the global position off every app window; if a drop on bare desktop reports none (checked in phase 4), the page goes `SideBySide` instead.

## 6. Flags (§8)

`bench_options`: `Options::settings` (`std::optional<std::filesystem::path>`, `--settings FILE`, phase 1) and `Options::desktop` (bool, `--desktop`, phase 3); `BenchOptions::pop` and the `--pop` Flag go. `bench_setup.cpp`: the `options.pop` check goes. The usage text gains both.

### Tests (`tests/view/bench_options_test.cpp`)

`bench options: a file's bench flags`: `--settings s.txt` (phase 1), `--desktop` (phase 3; the `--pop tv,scope` pair dropped); `bench options: usage errors`: `--pop tv` unknown, `--settings` without a file; `bench options: the usage lists every flag` gains both.

## 7. Docs

- GLOSSARY: *Settings card* (new, after *Shelf*); *Equipment* (line 310: the double-click fills the bench on every build, the setting decides the desktop, `--pop` gone) and *Machine Slot* (line 307: its double-click) rewritten; *Datasheet* (line 248: a torn-out page on the desktop); *Typing* (line 420: "out, put away or popped out" → "on the bench or the desktop").
- ADD_INSTRUMENT.md: the Window row (line 17) and lines 30, 31, 38: `FillOnDoubleClick`, `ToggleFill`; desktop windows from the setting, not `--pop`. ADD_CONNECTOR_DEVICE.md line 22: "popped out" → "on the desktop (the setting, P8p)".
- AGENTS.md: the Shared helpers' bench line (`TogglePop`, `PopOnDoubleClick` → `ToggleFill`, `FillOnDoubleClick`, `SwitchWindows`; `SideBySide`, `OnADisplay` beside `FitBench`); `--desktop`, `--settings FILE` beside `--progress FILE`; `--one-window`'s double-click note (now In the app on every build).
- README_SPEC.md lines 125 and 193 ("windows that pop out", "a double-click filled the bench instead of popping out"): rewritten for the setting; README.md (lines 139, 300) regenerated from it (`tools/readme_shots.py` takes no `--pop`).
- ARCHITECTURE: the P8p row done, with the date and links; the P6j row's `--pop` left as history.

## Checks

- Release: `ctest --preset release -j -R "^(settings|reading size|bench options): "` (phase 1), `"^(bench places): "` (phase 2), `"^(bench options|machine slot|bench places|shelf layout): "` (phases 3, 4); the full release suite in phase 5 (shared code: the shelf, every window).
- Debug: `ctest --preset debug -R "^(settings|bench places): "` once (phase 2).
- Screenshots (release, viewed), `--settings` always on a scratch copy: the BW-2001 `--desktop --manual user` (the TV, binder and keyboard side by side as far as this host's displays allow: on one display, right of the 1280 × 800 main window if it has room, else left, else on the bench where they were); the same with `--settings` holding a TV place on a display and one at x 9000 (both shown on a display); `--tap` on the gear (the card), then a second `--tap` on On the desktop (every object out), and back; In the app, `--double-tap` on the TV (it fills the bench); `--window 1080:810` (the shelf, narrow cells); the BW-1 `--sheets U3:out --desktop`. What this host's displays are is printed first (`system_profiler SPDisplaysDataType`), and the shots are judged against §2's rule on them.
- Speed: the BW-80 `--desktop --manual user` ratio and UI ms against without.
- Web: `cmake --build --preset web` (phases 3, 4).
