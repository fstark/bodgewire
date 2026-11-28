# P8l — Pin groups in datasheets — Implementation Plan

Spec: [PIN_GROUPS.md](PIN_GROUPS.md). Design: [PIN_GROUPS_DESIGN.md](PIN_GROUPS_DESIGN.md).

## Status

| Phase | Description | Commit |
|---|---|---|
| 1 | Groups in the Datasheets: parsed, checked, shown, the 72 sheets filled | `754d057` |
| 2 | The analyzer on Pin Groups; the name rule and the declarations removed | `3314c49` |
| 3 | Docs, README shots, ARCHITECTURE row | this commit |

## Implementation notes

- Review (2026-11-28, a fresh agent on the three docs): must-fixes taken into the docs before phase 1: the four slow `with every instrument` cases need the groups (they test the Service Manuals' setups); `HeartbeatSession(bool)` for the case without groups; the debug fence narrowed to the fast group cases (no BW-2001, BW-80 or tennis in debug); `manual: checks` changes with the third section; the analyzer's plate adds `[n:0]` to a group's name (now for a hand group only, `ChannelGroup::hand`); ADD_PART's datasheet row; 13 declarations on 11 Parts, not nine. Should-fixes taken: the spec's chip facts (6520 `RS0 RS1`, the 74125 a quad, the 74100's halves, the 74LS139's `1G_N 2G_N`), several ranges in one bullet (`Y0_N`–`Y15_N` does not expand), names a Part lacks skipped, stale comments listed, GLOSSARY's example and Pin Group told from Section and Bus, a scriptable phase 1 shot, the README's datasheet picture, the gate cases aligned (74LS08 `U11`), no redundant release `-R` before the full suite, a debug run of the `manual:` cases, the lister's build line, the Machine design docs' names, the web build.
- Phase 1 (2026-11-28): as designed. The fill's text came from the matching `Pins` bullet; read whole, then trimmed by hand where that prose was not about the value ("driven by the 6502 only while writing", pad numbers), words added to the groups that had none (clocks, control lines, outputs), and the gate sheets' groups ordered inputs first, outputs last. A Groups line is long enough to be read, not a second Pins. Checks: release `-R "manual"` (23, with `manuals: every catalogue Part has a Datasheet` over the 72 sheets), debug `-R "^manual: "` (18), the web preset built, the 74LS20's page shot viewed (scrolled by a scripted drag: `--binder-height` does not reach a page that long).
- Phase 2 (2026-11-28): as designed. `std::map::at` takes no `string_view`: `clipGroup` finds the Component with `find`, `pinGroupOf` having proved it is there. `group()`'s one-Pin-Group test also asks for one reference: two chips of one Part share their groups' vectors. Checks: debug `-R "^session: (clip|group|unclip leaves|hand groups|no group)"` (12); shots viewed: the Test Pattern with `--group U6.9,U1.14 --clip U11.1` (plates `U6 2A-2D`, `U1 QA-QD`, `U11.1 1A`; the gate's inputs read A, 5, D) and the LED Computer with `--group U1.PHI0,U1.A0,U2.O0` (`U1 PHI0-PHI2`, the longest, fits beside its value at the minimal size); the full release suite, 1759 passed in 87 s.
- Phase 3 (2026-11-28): ADD_PART's datasheet row and pin-names bullet, NAMING's pin names, GLOSSARY's Pin Group (new) and Channel Group; `docs/readme/analyzer.png` regenerated and viewed (`U1 A0-A15`, `U1 D0-D7`); `binder-datasheet.png` regenerated too, its page's `Groups` below the shot (only its scrollbar changed). The phases' steps cut from this plan, as the recipe asks.
