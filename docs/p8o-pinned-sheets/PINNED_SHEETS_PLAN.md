# P8o — Pinned sheets — Implementation Plan

Spec: [PINNED_SHEETS.md](PINNED_SHEETS.md). Design: [PINNED_SHEETS_DESIGN.md](PINNED_SHEETS_DESIGN.md).

## Status

| Phase | Description | Commit |
|---|---|---|
| 1 | Pinned sheets in the binder's model | `54baf75` |
| 2 | Pinned tabs, the dashed slot, the drag, `--sheets` | `ca5b6dd` |
| 3 | Torn-out pages | |
| 4 | Docs, release check | |

## Phase 1 — Pinned sheets in the binder's model

1. `Divider::Sheet`, `kPinnedSheets`, `kMinTabStep`, `TabsBottom`, `sheets()`, `full()`, `pin`, `openSheet`, `unpin`, `moveSheet`, `sheet()`; `frame()`, `here()`, `go()`, coming out and `turn()` as design §1.
2. `manual_window.cpp`: `PageId` and the `switch` on the divider gain `Sheet` (nothing drawn yet: no sheet can be pinned), so it builds with `-Werror`.
3. The eight `[binder]` cases (design §1, Tests).

Fence: release `ctest --preset release -R "binder"`; debug `ctest --preset debug -R "binder"`. Commit: `view: pinned sheets in the binder's model (P8o phase 1)`.

## Phase 2 — Pinned tabs, the dashed slot, the drag, `--sheets`

1. The binder's least height from its tab count (design §2, The binder's least height).
2. `tabs()` by slots: buttons on their visible part, pinned tabs, the dashed slot (`DashedRect`), the open one's × (design §2, The tab strip).
3. The drag and its drops, applied after the loop: pin, move; a drop off the binder does nothing until phase 3 (design §2, The drag).
4. The pinned page: `shownPage`, its child id, Back and Forward without All chips (design §2, The pinned page).
5. `--sheets REF,...` and `--manual sheet` with their `bench options` cases, the usage case included; the parser refuses `:out` until phase 3, which changes that case. `ApplyBenchOptions`' check; `main.cpp` (design §4).

Fence: release `ctest --preset release -R "binder|bench options"`; the web preset built; screenshots viewed on the BW-1 (`machines/120-bw1/puzzles/01-odd-seven.bwp`):
- `--sheets U1,U2 --probe U5.1`: the binder out at U1's pinned tab, two tabs, the slot, U5 selected;
- `--sheets U1,U2,U3 --binder-height 70%`: no slot, nine tabs at most here (seven), the binder grown to its least;
- `--probe U1.1 --manual datasheet --drag X:Y:DX:DY` from the Datasheets tab's centre to the slot's (both read off the first shot): `--after 550ms` (the ghost, the lit slot) and `--after 2s` (a tab `U1` / `6502`, open).

Commit: `ui: pinned sheets on tabs below Datasheets (P8o phase 2)`.

## Phase 3 — Torn-out pages

1. `src/ui/paper.hpp`, `.cpp`: the paper moved out of `manual_window.cpp` (design §3).
2. `SheetWindow`, and `ManualWindows::torn_`, `tearOut`, `tearOutAtStart`; drawn before the binder's early return (design §3).
3. The drop off the binder (design §2, The drag, third row).
4. `--sheets REF:out` accepted (the usage-errors case changed).

Fence: release `ctest --preset release -R "binder|bench options"`; the web preset built; screenshots viewed: `--sheets U1:out,U2` (a torn-out page and the binder at U2), a `--drag` of a pinned tab off the binder (`--sheets U1,U2`, after: U2's tab gone, its page on the bench); the BW-80 (`machines/140-bw80/…`) with `--sheets` of three pinned and two `:out` against `--manual datasheet` alone: ratio and UI ms. Commit: `ui: a sheet dragged off the binder is torn out (P8o phase 3)`.

## Phase 4 — Docs, release check

1. GLOSSARY, AGENTS.md (design §6).
2. ARCHITECTURE: the P8o row done, with the date and links.
3. The plan cut to this table and the notes.

Fence: the full release suite (`ctest --preset release -j`); the phase 2 and 3 screenshots once more. Commit: `docs: P8o done, pinned sheets (P8o phase 4)`.

## Implementation notes

- 2026-11-29, review (a fresh agent on the three docs): must-fixes folded in before phase 1. The Datasheets tab drags only while open, its chip `pointedComponent()`. Nine tabs at most, kept 40 px apart by a least height, buttons on their visible parts. A pin while away is no move. `--sheets` brings the binder out. The references are checked in `ApplyBenchOptions`. The usage test gains `sheet`. No false claim about the hover. Drops are applied after the slot loop. A torn-out page's margins are its own. Should-fixes taken: the × out of the tab's button, IDs per chip, the slop in both axes, the slot as the last index, the ghost on the main viewport, placement at first draw, the paper's constants named, `Slot::Kind` an enum class, the web build in phase 2, two drag shots, a second finger cancelling.
- 2026-11-29, phase 1: as designed. Two test expectations corrected: Back reports where it lands (Datasheets for a sheet unpinned), and a Back/Forward walk moves the selection as the caller would. Checks: release and debug `-R binder`.
- 2026-11-29, phase 2: as designed. The binder's `kSizeKey` colour renamed `kSizeKeyFill`, because `view/case_strip.hpp` (now included for `Box`) has its own. The × is drawn as a 10 px cross, since the 14 px "×" glyph was too faint. Checks: release `-R "binder|bench options"` (41 cases); the web preset built; screenshots viewed: `--sheets U1,U2 --probe U5.1` (U1 open while U5 is selected), `--sheets U1,U2,U3 --binder-height 70%` (no slot, seven tabs 40 px apart, the binder grown to 364 px), `--drag 572:360:0:50` at 550 ms (the ghost over the gold slot) and at 2 s (U1's tab open, a new slot).
- 2026-11-29, phase 3: as designed, with one difference: `kPageMinWidth` lives in `paper.hpp` for the torn-out page, but the binder still works out its page width from its own size. Checks: release `-R "binder|bench options"`; the web preset built; screenshots viewed: `--sheets U1:out,U2` (a torn page with its edge, holes, × and grip; U2 pinned), `--sheets U1,U2 --drag 572:460:300:-150` (U2's tab gone, the slot back, its page on the bench and clamped to it). BW-80 speed: `--manual datasheet --probe IC1.1` 0.25× and 0.24×, UI 0.5 ms; `--sheets IC1,IC2,IC3,IC4:out,IC5:out` 0.24× and 0.25×, UI 0.5 and 0.6 ms. No measurable cost.
