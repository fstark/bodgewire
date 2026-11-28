# P8n — Value and unit on the hover

Roadmap step P8n (ARCHITECTURE.md#roadmap): on a chip's page, a hovered pin's Pin Group tints its rows and its Units' pins show their symbols in reverse video. Design: [HOVER_MARKS_DESIGN.md](HOVER_MARKS_DESIGN.md). Plan: [HOVER_MARKS_PLAN.md](HOVER_MARKS_PLAN.md).

## Why

P8m gave each chip two kinds of names: a Pin Group (pins carrying one value, what the analyzer's Shift-click clips) and a Unit (pins working together). The hover showed the Units only, by tinting their rows: the 74LS161's `QA` lit nothing though `QA-QD` is a value, and on the 74LS20 `2D` lit gate 2 without saying that `2A-2D` is a value and `2Y` is not. The 74LS157's `2A` is in gate 2 and in the word `1A-4A`, across the gates: one tint cannot say both.

## User decisions

The user, 2026-11-28, after mock-ups (a margin bar, an outline, a second tint, all rejected):

- A row's tint is the hovered pin's Pin Group only: "the pin is part of a larger value".
- The Unit is shown on the pin symbols the page already draws (P8j): each pin of the hovered pin's Units has its symbol in reverse video, the arrow in paper on a violet disc whose diameter is the whole symbol.
- The Board is unchanged: its marks beside the name plates are already drawn for the hovered pin's Unit only.
- A short step: one phase.

Chosen without asking: the hovered row keeps its darker tint, in a Pin Group or not; a pin in no Pin Group tints only its own row; power and NC pins are never lit (they have no Unit, as before); a chip with no Units lights no disc.

## What the player sees

1. The 74LS20, `2D` hovered: rows `2A`–`2D` tinted, `2D` darker; discs on `2A`–`2D` and `2Y`.
2. The 74LS157, `2A` hovered: rows `1A`, `2A`, `3A`, `4A` tinted; discs on `2A`, `2B`, `2Y`, `S`, `G_N`.
3. The 74LS161, `QA` hovered: rows `QA`–`QD` tinted; no disc (no Units).

## Tests

- Unit: `pin marks: a pin's Pin Group` (the helper on the 74LS20, 74LS157, 74LS161; a pin in none, power, a Part with no groups).
- Screenshots (release, viewed): the three cases above.
- Debug: `pin marks` under the sanitizers; the web preset built; the full release suite.
