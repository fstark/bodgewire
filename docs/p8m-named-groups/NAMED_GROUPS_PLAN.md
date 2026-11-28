# P8m — Named pin groups and units — Implementation Plan

Spec: [NAMED_GROUPS.md](NAMED_GROUPS.md). Design: [NAMED_GROUPS_DESIGN.md](NAMED_GROUPS_DESIGN.md).

## Status

| Phase | Description | Commit |
|---|---|---|
| 1 | Groups named, ranges gone: the sheets, the manual layer, the analyzer's names | `059e636` |
| 2 | The Pin Set from every click to every tool | `db01eb0` |
| 3 | Units on the hover | (this commit) |
| 4 | Docs, screenshots, the full release suite | |

## Phase 1 — Groups named, ranges gone

1. `PinSet` (`netlist/parser.hpp`), `NamedPins`, `ChipNames`, `ChipNamesByPart` (`parts/catalogue.hpp`); `PinGroups` removed (design §2).
2. The manual layer (design §2): `BulletNames`, `DatasheetNames` (Groups only: `units` empty until phase 3), `PinBullet` on names, `NameOnChip`, `LinkContext`, `ManualLink::set`, `LinkAt` on names in both scopes, `LooksLikePinName` with `-` and `,`; `CheckDatasheet`'s Groups, Pins, range and one-name rules; `CheckSpans`' group names and ranges; `LoadManuals` sheets first. `ExpandRange`, `BulletPins`, `DatasheetGroups` removed.
3. The fill script, steps 1–3 (design §6); the 6530's `PB0-PB5,PB7`; the two-name spans by hand; each sheet's diff read. The Knob Meter's 6 ranges.
4. `AnalyzerSetup::setNames` in place of `setPinGroups`, its Channel Group named `REF name` from the sheet (`clipGroup` kept until phase 2); `loaded.cpp`, the session tests' setup.
5. The UI compiles on the new link: `manual_view.cpp` builds its target from `link->set` (one pin: `pad`; several: `pads`), `FlowSpans`/`ManualView::draw` on `LinkContext`, `chip_panel.cpp` and `manual_window.cpp` build it; `PinBullet` with names in `chip_panel.cpp` and `main.cpp`'s `Tooltip`.
6. Tests (design §2): the new manual cases; `manual: chip pins`, `manual: a sheet never links a reference`, `manual: links`, `manual: checks`, `manual: Groups checked`, `manual: run and pin name checks` rewritten; `manual: ranges` removed; `manuals: every catalogue Part has a Datasheet` with the Channels bound; `manuals: every Machine's manuals pass their checks` with the names; the session tests' `GivePinGroups` on `setNames`.

Fence: the full release suite (shared code: the slow `session: … with every instrument` cases read the groups' names); debug `-R "^(manual: |session: (clip|group|unclip|hand|no group))"`; the web preset built; the 74LS161's page shot viewed (its `QA-QD` a link). Commit: `manual: Pin Groups named in the sheets, ranges gone (P8m phase 1)`.

## Phase 2 — The Pin Set from every click to every tool

1. `BoardTarget`: `pads` and `group`, `pin()`, `Part()`, `Pin()`; every `.pad` and four-field literal replaced, `tests/view/board_scene_test.cpp` too; `boundsOf` boxes the pads (design §3).
2. `BoardClick::set`; `route()` fills it, `MeasureAndFrame` frames.
3. `RouteLink` on sets, `SetRefusal` (design §3).
4. `AnalyzerSetup`: `pinGroupOf`, `clip(PinSet)`, `clipped`, `unclip(PinSet)`, `unclip(AnalyzerRow)`; `clipGroup`, `unclipGroup` and the single-pin `clip`/`unclip(channel)` gone from the public API (design §4).
5. `ToolClick` on `PinsClicked` (design §3); `analyzer_window.cpp`'s × on `unclip(row)`; `bench_setup.cpp` (`--group`'s nullopt → "bad group").
6. Tests: `focus: a link's set to every owner`; `board scene: what a target frames` on the factories, a set's box; the session cases on the set API (design §4), the new toggle and Shift cases.

Fence: release `-R "manual|session|focus|board scene"`; debug `-R "^(focus|board scene|session): (clip|group|unclip|hand|no group|a set|Shift|a link|what a target)"`; the web preset built; shots viewed: the 74LS161's page with `QA-QD` clicked under the analyzer (one row `U5 QA-QD`), the same under the probe (framed, the refusal line). Commit: `ui: one Pin Set from every click to every tool (P8m phase 2)`.

## Phase 3 — Units on the hover

1. `## Units` (design §1, §2): `DatasheetNames` reads it, `CheckShape` requires it, its checks.
2. The fill script, steps 4–5 (design §6): Units on the 22 chips, `None.` elsewhere; the one-off comparison with the old rule run and reported here; then the spec's cases by hand.
3. `WorksWith` on Units; `Section()` gone; `BoardView::setNames`; `chip_panel.cpp` on the names and drawing `Units` (design §5).
4. Tests: the manual Units cases; `manual: checks` and `manual: Groups checked` gain `## Units` and the four-section message; the pin marks cases (design §5).

Fence: release `-R "manual|pin marks"`; debug `-R "^(manual|pin marks): "`; the web preset built; shots viewed: the MC3446's page and the BW-2001 Board with `ENABC_N` hovered (a scripted finger's `--hold` on its row and on its pad, else a hover forced in a scratch build, not committed). Commit: `view: the hover reads the sheets' Units (P8m phase 3)`.

## Phase 4 — Docs, screenshots, the full release suite

1. GLOSSARY, ADD_PART.md, NAMING.md, STYLE.md, AGENTS.md's Shared helpers (design §7); Machine docs naming a renamed group.
2. Screenshots (release, viewed): the 74LS20's page with `Groups` and `Units`; the BW-1 with `--group U2.PB0` (the 6530's port B); the Test Pattern with a group's link clicked.
3. The full release suite. ARCHITECTURE row done with the date and links; this plan cut to the table and notes; the spec's cases listed for the user.

Fence: the full release suite; shots viewed. Commit: `docs: P8m done, names in the sheets (P8m phase 4)`.

## Implementation notes

- Review (2026-11-28), must-fixes folded into the docs: `main.cpp`'s `PinBullet` and `board_scene_test.cpp`'s literals in the files; `R` and `C` (no pin names) unchecked; phase 1's fence the full release suite; AGENTS.md's helper list; the fill's Pins rule as the user chose (whole groups by name); `--group`'s nullopt; one phase-2 regex; the old-notation test cases named per phase. Shoulds taken: `bench` dropped from the regex, the web build in phase 1, `PinSet::pins` numbers, the tautological every-link case dropped, the Shift-on-a-loose-pin change in the spec, `boundsOf` on pads, `U2` for the BW-1's port B, the Board shot, STYLE.md, a speed line, the session group cases under debug in phase 1.
- Phase 1 (2026-11-28): as designed. The fill rewrote 59 sheets (336 lines); by hand, the 6520's `RS1 RS0` (the register select `RS0-RS1`, the table's digits explained) and the 6530's `A1 A0` twice (`A1` and `A0`). Prose ranges that were no group became `X` to `Y` (2513, 6530, 74145, 74LS90, 74LS93); the `Pins` heads written out are those with their own words (2513's line and character, EXPANSION's pads, IEEE488's halves, the NC and GND runs, 6530's `PB0`–`PB5`, 74LS90's `QB`–`QD`). `chip_panel.cpp` passes a `Sheet` (the sheet and its names) to its rows for `PinBullet`. Checks: the full release suite (1762 passed in 81 s); debug `-R "^(manual: |session: (clip|group|unclip|hand|no group))"` (34); the web preset built; the Counter's U5 page shot viewed (scrolled by a scripted drag: `A-D` and `QA-QD` links in prose and Pins).
- Phase 2 (2026-11-28): as designed. The private single-pin paths are `clipOne` and `unclipChannel`; the session tests reach the set API through three local helpers (`Clip`, `ClipGroup`, `Unclip`), and `session: clip a group` now finds `first` on bit 0. A set of several with no name (a hand-written one) is named by its reference alone. Checks: release `-R "manual|session|focus|board scene"` (111), then the full release suite (1765 passed in 78 s); debug `-R "^(focus|board scene|session): (clip|group|unclip|hand|no group|a set|Shift|a link|what a target)"` (18); the web preset built; shots viewed: the Counter's U5 page with `QA-QD` tapped under the analyzer (one Channel Group, four tags `1`) and under the probe (`Probe: one pin at a time`, the four pads framed), the BW-1 with `--group U2.PB0,U5.14` (plates `U2 PB0-PB5,PB7` reading 7D, `U5 A0-A9`).
- Phase 3 (2026-11-28): as designed. The Units fill ran on the sheets already in the new notation, the pin names taken from the sheets before phase 1; a whole group inside a Unit is written by its name (`` gate 2 = `2A-2D` `2Y` ``). The one-off comparison: on the 22 chips the Units equal the leading-digit sections, every one (so their hover is unchanged). By hand: 74LS365 (six buffers), MC3446 (channels A–D, `ENABC_N` in three), 74LS90 and 74LS93 (the ÷2 and ÷5 or ÷8 counters, resets shared), 74177 (flip-flop A with `CLK1` and `A`, B to D with `CLK2`), 2518 (six registers), 6520 (ports with their control lines and interrupt), 6522 (ports with their control lines, `IRQ_N` shared), 6530 (ports A and B). `chip_panel.cpp` finds the sheet's names before the hover now uses them. Checks: release `-R "manual|pin marks"` (35); debug `-R "^(manual|pin marks): "` (30); the web preset built; shots viewed: UA9 (MC3446) on the BW-2001, `ENABC_N` hovered on its page (channels A–C tinted, D not) and on the Board zoomed (`--zoom 266:38:40`: channels A–C marked, D plain).
