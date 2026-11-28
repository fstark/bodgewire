# P8l — Pin groups in datasheets — Implementation Plan

Spec: [PIN_GROUPS.md](PIN_GROUPS.md). Design: [PIN_GROUPS_DESIGN.md](PIN_GROUPS_DESIGN.md).

## Status

| Phase | Description | Commit |
|---|---|---|
| 1 | Groups in the Datasheets: parsed, checked, shown, the 72 sheets filled | |
| 2 | The analyzer on Pin Groups; the name rule and the declarations removed | |
| 3 | Docs, README shot, ARCHITECTURE row | |

## Phase 1 — Groups in the Datasheets

1. `PinGroups`, `PinGroupsByPart` in `src/parts/catalogue.hpp` (design §1).
2. `DatasheetGroups`, `Manuals::pinGroups`, filled by `LoadManuals` (design §1).
3. `CheckDatasheet`: `Groups` required after `Pins`, its rules (design §1, `CheckDatasheet`).
4. The cases `manual: Groups parsed`, `manual: Groups checked`; `manual: checks` updated (design §1, Tests).
5. The fill (design §4): the scratch lister and script, then the whole diff of `datasheets/` read and fixed by hand against the spec's first fill; the 72 sheets pass `manuals: every catalogue Part has a Datasheet`.
6. `ChipPanel`: the `Groups` section (design §2).

Fence: release `ctest --preset release -j -R "manual"`; debug `ctest --preset debug -j -R "^manual: "`; the web preset built; a shot of the Test Pattern's binder at U6's page (design Checks), its `Groups` read. Commit: `datasheets: a Groups section on every sheet, parsed and checked (P8l phase 1)`, its body naming the checks.

## Phase 2 — The analyzer on Pin Groups

1. `AnalyzerSetup::setPinGroups`, `pinGroupOf`; `clipGroup` and `group` on them; `ChannelGroup::hand`; `BusBitOf` removed; the header's comments (design §3).
2. The analyzer's plate: `[n:0]` for a hand group only (design §3, `src/ui/analyzer_window.cpp`).
3. `Load` gives the Session its groups (design §3, `src/ui/loaded.cpp`).
4. Removed: `NameStem`, `StemOf`, `analyzer: StemOf`; `PinGroup`, `declarePinGroup`, `pinGroups`, `pinGroups_` and the 11 Parts' 13 calls (design §3, Removed).
5. `tests/session/session_test.cpp`: `GivePinGroups`, `HeartbeatSession(bool)`, the group cases and the four slow Machines' cases (design §3, Tests); `tests/manual/manual_test.cpp`'s `manual: checks` already in phase 1.
6. The 110 and 120 Service Manuals' group names, and their Machine design docs' (design §5).

Fence: debug `ctest --preset debug -j -R "^session: (clip|group|unclip leaves|hand groups|no group)"`; a shot of `machines/050-test-pattern/test_pattern.bwn --pop analyzer --group U6.9 --clip U11.1` viewed (plates `U6 2A-2D`, `U11.1 1A`, nothing clipped); the full release suite (shared code). Commit: `analyzer: Shift-click clips a Datasheet's Pin Group, no name rule (P8l phase 2)`.

## Phase 3 — Docs

1. ADD_PART.md, NAMING.md, GLOSSARY (design §5).
2. `docs/readme/analyzer.png` regenerated and viewed; `binder-datasheet.png` too if it shows `Groups` (design Checks).
3. ARCHITECTURE: P8l done, the date, one line and the links; this plan cut to its table and notes.

Fence: the shot viewed; `git diff --stat` only docs and the shot. Commit: `docs: Pin Groups in the recipes and glossary (P8l phase 3)`.

## Implementation notes

- Review (2026-11-28, a fresh agent on the three docs): must-fixes taken into the docs before phase 1: the four slow `with every instrument` cases need the groups (they test the Service Manuals' setups); `HeartbeatSession(bool)` for the case without groups; the debug fence narrowed to the fast group cases (no BW-2001, BW-80 or tennis in debug); `manual: checks` changes with the third section; the analyzer's plate adds `[n:0]` to a group's name (now for a hand group only, `ChannelGroup::hand`); ADD_PART's datasheet row; 13 declarations on 11 Parts, not nine. Should-fixes taken: the spec's chip facts (6520 `RS0 RS1`, the 74125 a quad, the 74100's halves, the 74LS139's `1G_N 2G_N`), several ranges in one bullet (`Y0_N`–`Y15_N` does not expand), names a Part lacks skipped, stale comments listed, GLOSSARY's example and Pin Group told from Section and Bus, a scriptable phase 1 shot, the README's datasheet picture, the gate cases aligned (74LS08 `U11`), no redundant release `-R` before the full suite, a debug run of the `manual:` cases, the lister's build line, the Machine design docs' names, the web build.
- Phase 1 (2026-11-28): as designed. The fill's text came from the matching `Pins` bullet; read whole, then trimmed by hand where that prose was not about the value ("driven by the 6502 only while writing", pad numbers), words added to the groups that had none (clocks, control lines, outputs), and the gate sheets' groups ordered inputs first, outputs last. A Groups line is long enough to be read, not a second Pins. Checks: release `-R "manual"` (23, with `manuals: every catalogue Part has a Datasheet` over the 72 sheets), debug `-R "^manual: "` (18), the web preset built, the 74LS20's page shot viewed (scrolled by a scripted drag: `--binder-height` does not reach a page that long).
- Phase 2 (2026-11-28): as designed. `std::map::at` takes no `string_view`: `clipGroup` finds the Component with `find`, `pinGroupOf` having proved it is there. `group()`'s one-Pin-Group test also asks for one reference: two chips of one Part share their groups' vectors. Checks: debug `-R "^session: (clip|group|unclip leaves|hand groups|no group)"` (12); shots viewed: the Test Pattern with `--group U6.9,U1.14 --clip U11.1` (plates `U6 2A-2D`, `U1 QA-QD`, `U11.1 1A`; the gate's inputs read A, 5, D) and the LED Computer with `--group U1.PHI0,U1.A0,U2.O0` (`U1 PHI0-PHI2`, the longest, fits beside its value at the minimal size); the full release suite, 1759 passed in 87 s.
