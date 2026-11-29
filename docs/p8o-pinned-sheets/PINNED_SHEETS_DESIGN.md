# P8o — Pinned sheets — Design

How [PINNED_SHEETS.md](PINNED_SHEETS.md) is built. Plan: [PINNED_SHEETS_PLAN.md](PINNED_SHEETS_PLAN.md). Numbers in parentheses (§3) are the spec's items.

The Board view, `ChipPanel` and the kernel are untouched: a pinned or torn-out page is `ChipPanel::draw` of a fixed chip, its hits given to `BoardView::route` as Datasheets' are (a page's hover is `hoverFromOutside`: it marks the Board, never `pointedComponent()`). New: the pinned sheets in `Binder` (pure, tested), their tabs and drags in `ManualWindows`, a torn-out page's window. Changed: the binder's tab strip and least height, its page choice, two flags.

## Files

| File | Change |
|---|---|
| `src/view/binder.hpp`, `.cpp` | `Divider::Sheet`, `kPinnedSheets`, the pinned chips and their operations; `frame()`, `here()`, `go()`, `show()` know a sheet; `kMinTabStep`, `TabsBottom` |
| `tests/view/binder_test.cpp` | the eight `[binder]` cases (spec, Tests) |
| `src/ui/paper.hpp`, `.cpp` (new) | the binder's paper, moved out of `manual_window.cpp` |
| `src/ui/sheet_window.hpp`, `.cpp` (new) | `SheetWindow`: one torn-out page |
| `src/ui/manual_window.hpp`, `.cpp` | the tab strip's slots, the drag, the pinned page, the torn-out pages kept and drawn |
| `src/ui/CMakeLists.txt` | `paper.cpp`, `sheet_window.cpp` in `bw_ui` |
| `src/view/bench_options.hpp`, `.cpp` | `--sheets`, `--manual sheet` |
| `tests/view/bench_options_test.cpp` | the flags, their errors, the usage |
| `src/ui/bench_setup.cpp` | `--sheets`' references checked |
| `src/ui/main.cpp` | `--sheets` applied |
| `docs/GLOSSARY.md`, `docs/ARCHITECTURE.md`, `AGENTS.md` | §6 |

## 1. Pinned sheets in the model (§1, §3–§5)

### `src/view/binder.hpp`

```cpp
enum class Divider : std::uint8_t { User, Service, Datasheets, Repairs, Contents, GiveUp, Sheet };

// At most this many pinned sheets (P8o): with the four usual tabs, Contents and Give up, nine tabs.
inline constexpr std::size_t kPinnedSheets = 3;

// The least distance between two tabs' tops (P8o): a two-line label shows whole.
inline constexpr float kMinTabStep = 40;
// The least `bottom` for TabTops to keep `count` tabs kMinTabStep apart.
float TabsBottom(std::size_t count, float top, float tabHeight);

class Binder {
public:
    ...
    // P8o. The pinned chips, in their tabs' order.
    std::span<const std::size_t> sheets() const { return sheets_; }
    bool full() const { return sheets_.size() == kPinnedSheets; }
    // `chip` pinned after the last; out, its tab opened too (a move); away (--sheets before the
    // first frame), only pinned: no turn, nothing recorded. A chip already pinned: its tab
    // opened (out). False, nothing changed, when full and `chip` is not pinned.
    bool pin(std::size_t chip);
    void openSheet(std::size_t index);  // its tab clicked: a move
    // Its × or torn out: the tab gone; the open one turns the binder to Datasheets (a move).
    void unpin(std::size_t index);
    // Dragged to `to` (0 … sheets().size() - 1), the others closing up; the open one stays open.
    void moveSheet(std::size_t from, std::size_t to);
    std::optional<std::size_t> sheet() const;  // the open pinned chip, on Divider::Sheet

private:
    std::vector<std::size_t> sheets_;
    std::size_t sheet_ = 0;  // the open one's chip, while divider_ == Sheet
};
```

The rules, beside the existing ones:

- `frame()`: out, a new selection turns to Datasheets but on `Divider::Sheet` (the user's decision): there the selection is only remembered (`selected_`), so the Datasheets tab shows it when clicked. `here()` of a sheet does not hold `selected_`, so no move is recorded.
- `here()`: `{Sheet, sheet_}`. `scrolled()` keys it apart from `{Datasheets, chip}`: a pinned page keeps its own scroll (spec, chosen).
- `go()` (Back, Forward) to `{Sheet, chip}`: the sheet open if `chip` is still pinned, else Datasheets at that chip; the `Visit` returned says which, so `ManualWindows::visit` selects the chip only for Datasheets (as now).
- Coming out with `shown_ == Sheet` (`--manual sheet`, or `--sheets` without `--manual`): the first pinned sheet, else the User Manual.
- `turn(Divider::Sheet)` is never called: a sheet is opened by `openSheet` (`Check`, `src/sim/check.hpp`, in `turn`).

### Tests (`tests/view/binder_test.cpp`, `[binder]`)

`binder: a pinned sheet opens on its tab` (pin from Datasheets: here() `{Sheet, 5}`, back() to `{Datasheets, 5}`); `binder: three at most, a chip once` (a fourth refused, a repeat opens its tab, sheets() unchanged); `binder: a selection does not turn a pinned sheet` (frame with a new selection stays on Sheet, no history; turn(Datasheets) shows the selection); `binder: unpinning the open sheet turns to Datasheets` (and unpinning another leaves the open one); `binder: pinned sheets reordered` (move 0 → 2 and 2 → 0, the open one kept); `binder: back to a pinned sheet, and to one unpinned`; `binder: pinned while away is no move` (two pins away, `show(Sheet)`, out: the first sheet open, `canGoBack()` false); `binder: nine tabs 40 px apart at the least height` (`TabTops(9, 30, TabsBottom(9, 30, 44), 44, 50)`: steps ≥ 40, the last within the bottom; six tabs' `TabsBottom` below the binder's existing least, so six keep today's layout).

## 2. Pinned tabs and the dashed slot (§1–§6)

### The binder's least height

`draw()`'s `SetNextWindowSizeConstraints` takes as least height the larger of today's (`kMinWidth * kAspect * kMinStretch`) and `TabsBottom(count, kTabTop, kTabHeight) + kCoverEdge + kSizeKeyHeight + 6` (the bottom `tabs()` uses, inverted), `count` the tabs `tabs()` will show. A binder shorter than that grows to it the next frame (ImGui applies the constraint). Six tabs need 30 + 5 × 40 + 44 = 274 + 50 = 324 px, under today's 350: unchanged; nine need 444.

### The tab strip (`ManualWindows::tabs`)

`tabs()` lays out slots, not `kTabs` entries: the shown dividers in `kTabs` order with, after Datasheets, one slot a pinned sheet and then the dashed slot while `!binder_.full()` and there is a Board; their tops from `TabTops` as now (the count includes the sheets and the slot). A slot:

```cpp
struct Slot {
    enum class Kind : std::uint8_t { Tab, Sheet, Drop } kind;
    std::size_t index;  // the kTabs entry, or the sheet's
    Box box;            // its visible part: from its top to the next one's (the last, whole)
};
```

Each slot's `InvisibleButton` is its visible part only (`box`), so a click on a tab's top never reaches the one above it. IDs: the dividers' as now (`PushID(int)` of their `kTabs` index, `"##tab"`); a pinned tab's `PushID("sheet")` then `PushID(int chip)`; the slot's `"##slot"`. Drawn:

- a pinned tab as a divider's (`Scaled`, set back unless open), its colour `kSheetTab` (Datasheets' blue lightened), its label two lines: the reference, then `scene->partName(chip)` pushed at a smaller scale when wider than the space left. On the open one, a `×` in the tab's right 28 px (`kControl`), its own `InvisibleButton` of that width and the box's height; the tab's button then the box less those 28 px, and the label centred in it;
- the slot as a tab's outline in dashes (`DashedRect`, a local helper: segments of 5 px, gaps of 4, on the four sides, square corners), in `kCoverEdgeLight`; lit (`kFocusGold`) while a drag is over it. No label.

### The drag

As the analyzer's plates (P8i, `analyzer_window.cpp`): a `Dragging{Source, pressAt, moving}` member. `Source` is the Datasheets tab, only while `binder_.divider() == Datasheets` and it shows a chip (`board.pointedComponent()`, taken at the press: the selection, the pointer being on the binder), or a pinned tab's chip. `moving` once the pointer is past the slop from `pressAt` in either axis (`FingerPointer() ? kTapSlop : 3.0f`, the distance, not `dy`): a drag off the binder is sideways. Once moving, the tab's click is ignored; `PressCancelled()` (a second finger) drops the drag with no effect. While moving, the ghost: the tab's rectangle and label at the pointer, on `ImGui::GetForegroundDrawList(ImGui::GetMainViewport())`, so it shows over the bench (a popped-out binder's ghost only over the bench: the main viewport).

On `IsItemDeactivated`, the pointer `p` gives a `Drop` kept in a local and applied after the slot loop (as the analyzer's `dropAt`): nothing reads a slot of a sheet unpinned during the loop. The tab's × is applied after the loop the same way.

| Source | `p` | Result |
|---|---|---|
| Datasheets | in the dashed slot's box | `binder_.pin(chip)` (§2) |
| a pinned tab `i` | in the column of the sheets' boxes and the dashed slot's (x within the strip, y from the first sheet's top to the last box's bottom) | `moveSheet(i, j)`, `j = BandAt(those boxes, p.y)`, the dashed slot as the last sheet (§5) |
| either | off the binder window's rectangle | `tearOut(chip, p)` (§3); a pinned tab also `unpin(i)` (§6) |
| either | elsewhere | nothing |

The window rectangle is `ImGui::GetWindowPos()` / `GetWindowSize()` taken in `draw()`; a popped-out binder's are in the same global coordinates. A binder filling the bench (web, `--one-window`) leaves the Shelf as off the binder: the page then lands at the nearest point of the bench, over the binder (it comes to the front).

### The pinned page

`shownPage()` gains `{Sheet, binder_.sheet()}`; the page's child id `"page sheet " + reference`, so ImGui keeps each scroll. `navigationKeys(board, false)`: Back and Forward, no All chips. The page is `chip_.draw(*scene, chip, manuals, design)` routed as `datasheets()` routes it. `visit()` selects only for Datasheets, as now.

## 3. Torn-out pages (§6, §7)

### `src/ui/paper.hpp` (new)

Moved from `manual_window.cpp` unchanged: `PushPaper()` (with a `PopPaper()` for its 20 colours, `kPaperColours` kept private), `kPaper`, `kInk`, `kHole`; and `kPageMinWidth = 438` (`kMinWidth - kSpine - kTabStrip - 32`, the binder page's least width, which `manual_window.cpp` then uses in place of that sum: `kMinWidth` stays there). Added to AGENTS.md's Shared helpers.

### `src/ui/sheet_window.hpp` (new)

```cpp
// A torn-out page (P8o): one chip's page on the bench, out of the binder.
class SheetWindow {
public:
    // `at`: its top left on the bench; nullopt (--sheets REF:out): placed at its first draw,
    // once the bench is known, at the bench's right half, `cascade` × 30 px down and right.
    SheetWindow(std::size_t chip, std::optional<ImVec2> at, ImVec2 size, int cascade = 0);
    std::size_t chip() const { return chip_; }
    void front() { front_ = true; }  // torn out again: brought to the front
    // False once its × is clicked: the caller drops it.
    bool draw(const Manuals& manuals, BoardView& board, const LoadedCircuit& design);
    ...
private:
    std::size_t chip_;
    ChipPanel panel_;  // its own: drawn the same frame as the binder's page
    DragScroll scroll_;
    ...
};
```

`draw`: `OnBench()`; the first frame its place (clamped into `BenchArea()`) and size, `ImGuiCond_Always` once (then the player's); `SetNextWindowFocus()` when `front_`; size constraints at least `kPageMinWidth + kLeftMargin + kRightMargin` wide and 220 px tall; `Begin("###sheet " + reference)` with no title bar, no saved settings, no scrollbar, no collapse, `WindowBg` transparent.

The window is paper with margins that are the window's own, where a drag moves it and its controls are seen: left `kLeftMargin` 32 px (a torn edge, a zigzag of 3 px teeth 6 px apart, and three punched holes `kHole` at 0.2, 0.5, 0.8 of the height, as `DrawBinder`'s), top 40 px (the ×'s 40 px corner, `CaseClose`), bottom 28 px (the grip, `CornerGrip`, 28 px drawn), right 12 px. The page child fills the rest, as the binder's page (`PushPaper`, `PushPageFont(PageFace::Text)`, `NoMove`, `NoBackground`): `panel_.draw` routed to the Board, `scroll_.update()`. Then `CaseClose()`, `CornerGrip()`, `PinchResize(scroll_.scrolled())`. No `PopOnDoubleClick`, no `FillBenchWith` (spec, chosen). A click on its title's reference selects the chip, as on Datasheets: a binder out on another divider than a pinned sheet turns to Datasheets (`Binder::frame`, unchanged).

### `ManualWindows`

- `std::vector<SheetWindow> torn_;` (`ChipPanel` is movable).
- `tearOut(std::size_t chip, ImVec2 at)`: a chip already torn out is brought to the front; else a page at `at` less half the ghost tab, sized as the binder's page now.
- `tearOutAtStart(std::size_t chip)` (`--sheets REF:out`): a page placed at its first draw (`at` nullopt, its cascade the count so far), sized as the binder page's first (438 × 400).
- `pin(std::size_t chip)` (`--sheets REF`): `binder_.pin(chip)`.
- `draw()` draws `torn_` first, before the binder's `if (!open) return;`: they stay out while the binder is put away; one whose `draw` returns false is erased after the loop.

## 4. Flags (§8)

### `src/view/bench_options`

`BenchOptions::sheets`, `std::vector<std::pair<std::string, bool>>` (reference, torn out), from `--sheets REF[:out],...` (`Split(text, ',')`); a usage error for a suffix other than `out` or more than `kPinnedSheets` pinned. `kDividers` becomes `std::array<…, 6>` with `{"sheet", Divider::Sheet}`, and `--manual`'s placeholder `user|service|datasheet|repairs|giveup|sheet`; `--manual sheet` without a pinned one in `--sheets` is a usage error (in the checks after the flags, beside `giveup`'s).

### `src/ui/bench_setup.cpp`

In `ApplyBenchOptions`, beside `--contents`: each `--sheets` reference must be a component of `session.machine()->board()`, else `no chip 'U99'`; no Machine (a `.bwn`), the same error. main() prints it with the usage, as now.

### `src/ui/main.cpp`

Beside `--contents`: each reference's index from `scene.componentIndex`, then `manualWindows.pin` or `tearOutAtStart` in order. A pinned one brings the binder out (`focus.bringOut(BenchObject::Manual)`, as `--contents`) and, without `--manual`, `manualWindows.show(Divider::Sheet)`.

## 5. Speed

Nothing runs per frame for a pinned tab but its label; a torn-out page costs one chip page's drawing, as Datasheets'. Measured once (spec, Tests).

## 6. Docs

- GLOSSARY: `Datasheet` gains the pinned sheets and torn-out pages; `Shelf`'s binder sentence names the pinned tabs after Datasheets and the tabs' 40 px least.
- AGENTS.md: `src/ui/paper.hpp` in Shared helpers; `--sheets` and `--manual sheet` beside the screenshot flags.
- Recipes: none concerns the binder (checked: ADD_* and ROADMAP_STEP).
- ARCHITECTURE: the P8o row done, with the date and links.

## Checks

- Phase 1: `ctest --preset release -R "binder"`; `ctest --preset debug -R "binder"` once.
- Phase 2: `ctest --preset release -R "binder|bench options"`; screenshots of §1–§5 (plan); the web preset built.
- Phase 3: screenshots of §6–§7; the BW-80's speed with and without; the web preset built.
- Phase 4: the full release suite.
