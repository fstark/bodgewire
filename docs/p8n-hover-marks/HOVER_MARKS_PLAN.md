# P8n — Value and unit on the hover — Implementation Plan

Spec: [HOVER_MARKS.md](HOVER_MARKS.md). Design: [HOVER_MARKS_DESIGN.md](HOVER_MARKS_DESIGN.md).

## Status

| Phase | Description | Commit |
|---|---|---|
| 1 | The tint for the value, the disc for the unit | (this commit) |

## Implementation notes

- 2026-11-28: a short step at the user's word; no separate review (one helper, one page), its design taken from the mock-up the user chose.
- Phase 1 (2026-11-28): as designed. A pin of the hovered pin's own Pin Group in another Unit (the 74LS20's `2Y` hovered) tints `1Y-2Y`, the outputs' value, as the sheet declares it. Checks: release `-R "pin marks|manual"` (36); debug `-R "^pin marks: "` (8); the web preset built; shots viewed: the Test Pattern's U6 with `2D` hovered (rows `2A`–`2D` tinted, discs on `2A`–`2D` and `2Y`), the BW-2001's UD2 with `2A` (rows `1A`–`4A`, discs on `2A`, `2B`, `2Y`, `S`, `G_N`), the Counter's U5 with `QA` (rows `QA`–`QD`, no disc); the full release suite, 1771 passed in 79 s.
