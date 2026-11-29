# P8o — Pinned sheets — Implementation Plan

Spec: [PINNED_SHEETS.md](PINNED_SHEETS.md). Design: [PINNED_SHEETS_DESIGN.md](PINNED_SHEETS_DESIGN.md).

## Status

| Phase | Description | Commit |
|---|---|---|
| 1 | Pinned sheets in the binder's model | `54baf75` |
| 2 | Pinned tabs, the dashed slot, the drag, `--sheets` | `ca5b6dd` |
| 3 | Torn-out pages | `6b6adb0` |
| 4 | Docs, release check | the docs commit after `6b6adb0` |

## Implementation notes

- 2026-11-29, review (a fresh agent on the three docs): must-fixes folded in before phase 1. The Datasheets tab drags only while open, its chip `pointedComponent()`. Nine tabs at most, kept 40 px apart by a least height, buttons on their visible parts. A pin while away is no move. `--sheets` brings the binder out. The references are checked in `ApplyBenchOptions`. The usage test gains `sheet`. No false claim about the hover. Drops are applied after the slot loop. A torn-out page's margins are its own. Should-fixes taken: the × out of the tab's button, IDs per chip, the slop in both axes, the slot as the last index, the ghost on the main viewport, placement at first draw, the paper's constants named, `Slot::Kind` an enum class, the web build in phase 2, two drag shots, a second finger cancelling.
- 2026-11-29, phase 1: as designed. Two test expectations corrected: Back reports where it lands (Datasheets for a sheet unpinned), and a Back/Forward walk moves the selection as the caller would. Checks: release and debug `-R binder`.
- 2026-11-29, phase 2: as designed. The binder's `kSizeKey` colour renamed `kSizeKeyFill`, because `view/case_strip.hpp` (now included for `Box`) has its own. The × is drawn as a 10 px cross, since the 14 px "×" glyph was too faint. Checks: release `-R "binder|bench options"` (41 cases); the web preset built; screenshots viewed: `--sheets U1,U2 --probe U5.1` (U1 open while U5 is selected), `--sheets U1,U2,U3 --binder-height 70%` (no slot, seven tabs 40 px apart, the binder grown to 364 px), `--drag 572:360:0:50` at 550 ms (the ghost over the gold slot) and at 2 s (U1's tab open, a new slot).
- 2026-11-29, phase 3: as designed, with one difference: `kPageMinWidth` lives in `paper.hpp` for the torn-out page, but the binder still works out its page width from its own size. Checks: release `-R "binder|bench options"`; the web preset built; screenshots viewed: `--sheets U1:out,U2` (a torn page with its edge, holes, × and grip; U2 pinned), `--sheets U1,U2 --drag 572:460:300:-150` (U2's tab gone, the slot back, its page on the bench and clamped to it). BW-80 speed: `--manual datasheet --probe IC1.1` 0.25× and 0.24×, UI 0.5 ms; `--sheets IC1,IC2,IC3,IC4:out,IC5:out` 0.24× and 0.25×, UI 0.5 and 0.6 ms. No measurable cost.
- 2026-11-29, phase 4: GLOSSARY (Datasheet, the binder's tabs), AGENTS.md (`paper.hpp`, `--sheets`), and the ARCHITECTURE row set to done. Recipes: none concerns the binder. Checks: the full release suite, 1779 cases passed in 80 s.
