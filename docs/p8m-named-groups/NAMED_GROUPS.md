# P8m — Named pin groups and units

Roadmap step P8m (ARCHITECTURE.md#roadmap): a Datasheet declares its chip's Pin Groups (pins carrying one value, for the analyzer) and its Units (pins working together, for the hover), each by a name and its pins written out; a name in a sheet is then a pin, a group, or not a link, looked up and never parsed. One object, a chip's set of pins, goes from a click (a page's link, a Board pad, a Shift-click) to every tool, and every tool answers it. Basic spec (2026-11-28); the design and the plan come when the step is implemented, after the questions below.

## Why

P8l made Pin Groups data, but a range is still read by a rule on names: `ExpandRange` decides that `` `A`–`D` `` is `A B C D` because the letters count up, and gives up on `` `Y0_N`–`Y15_N` ``. A group's row is named back from its first and last pins, so the 6530's `PB0`–`PB5`, `PB7` is called `PB0-PB7`, six pins named as eight. What the player met (the user, 2026-11-28):

- I click, nothing happens. A range on a chip's page is one link for several pins, and a page's link reaches a tool only when it is one pin (`RouteLink`): under the analyzer, `` `A`–`D` `` and `` `QA`–`QD` `` on the 74LS161's page frame the chip and clip nothing, while `` `QA` `` alone clips. 45 of the `Groups` bullets are lists (`` `1A`, `1B` ``, `` `R01`, `R02` ``, the 74LS154's two ranges): no link there is the group. A span naming two pins (`` `RS1 RS0` `` on the 6520, `` `A1 A0` `` on the 6530) is silently no link at all.
- The hover (P8j, `WorksWith`) finds a pin's unit by a leading digit (`2A` is gate 2). Right on the 22 chips named that way, silent on the others: the 74LS365's buffers (`A3 Y3`), the MC3446's transceivers (`DA RA BUSA`), the 74LS90's two counters (`CKA QA`, `CKB QB QC QD`) light nothing but the pin hovered.
- The same idea twice in each layer: `BoardTarget::pad` and `pads`, `ManualLink::pin` and `pins`, `AnalyzerSetup::clip` and `clipGroup`, `unclip` and `unclipGroup`, a four-way branch in `ToolClick`.

The user's design (2026-11-28): a group is declared once in its chip's sheet, with a name and its pins; anywhere a name is written, it is looked up: a pin of the chip, else a group of the chip. Rendering and clicking then decide what to do with the group, the same object everywhere.

## User decisions

The user, 2026-11-28:

- A Datasheet's `Groups` section declares each Pin Group with a name and its pins listed one by one; no name is parsed into pins.
- A code span on a chip's page is a pin if the chip has that pin, else a group if the sheet declares that name, else not a link. A pin is a group of one.
- A group's name is what the analyzer's row shows (with the reference: `U2 A-D`). A hand group (`GROUP`) keeps its generated name (`group 1[3:0]`).
- Two kinds, both declared in the sheet: a Pin Group is pins carrying one value (the 74LS20's `2A`–`2D`, seen as a number in the analyzer), a Unit is pins working together (`2A`–`2D` and `2Y`, lit together by the hover: what goes in and comes out of gate 2). The hover stays; it reads the Units, the leading-digit rule goes. Not tags on pins: a Unit's list is the same information, written where the player can read it, in the same notation as `Groups`.
- The glossary's Section (the pins of one unit) is renamed Unit; the sheet's heading is `## Units`.
- A full roadmap step, its aim robustness: no click that does nothing, no chip handled apart in code.

Chosen without asking, to confirm at the step's start:

- The syntax keeps code spans (the Markdown has no link syntax): `` - `A-D` = `A` `B` `C` `D`: value to load ``. The author chooses the name: `` `1A-1B` `` on a gate, `` `PB` `` or `` `PB0-PB5,PB7` `` on the 6530. `Units` the same: `` - `gate 2` = `2A` `2B` `2C` `2D` `2Y` ``.
- The two kinds' rules:

  | | Groups (value) | Units (function) |
  |---|---|---|
  | For | the analyzer: clip and read a value | the hover: what goes in and comes out |
  | 74LS20 | `2A-2D` = `2A`–`2D`; `1Y-2Y` | gate 2 = `2A`–`2D`, `2Y` |
  | Order | bit 0 first | none |
  | A pin in none | clipped alone | shared: works with every Unit's pins |
  | A pin in two | never | allowed: the MC3446's `ENABC_N` enables channels A, B and C, not D |
  | A chip with none | `None.` | `None.`: the hover lights the pin alone |

  The two are independent (the 74LS20's `1Y-2Y` crosses its Units). A hovered pin lights the union of every Unit it is in (the user, 2026-11-28): on the MC3446, `DA` lights channel A (`DA RA BUSA ENABC_N`), `ENABC_N` channels A, B and C, `END_N` channel D. A pin in no Unit, on a chip with Units, is shared: it lights every Unit's pins (the 74LS175's `CLK`); on a chip whose `Units` is `None.`, the pin alone.
- The one object: a chip's reference and its pins in bit order (bit 0 first) and the group's name. A Board pad gives a set of one; with Shift or `BUS`, the Pin Group holding that pin; a page's link, what it names.
- Every tool answers every set: the analyzer clips it (one pin a row, several a Channel Group; clipped already: unclipped); the probe, the meter and the scope measure a set of one and, given several, say why on the bench (a refusal line, as for a full analyzer) besides framing the chip. Nothing is silent.
- The datasheet check, at start-up and in the tests: a group's or a Unit's name is no pin's name and no other group's, its pins exist, no pin in two Pin Groups, every pin of the chip in `Pins` (a group's name there counts its pins), and a code span in a `Pins`, `Groups` or `Units` bullet's names that names nothing is an error. The 145 code spans in the sheets' prose that are values or a Machine's signals (`` `00` ``, `` `$FFFF` ``, segments `` `a` ``–`` `g` ``, `` `A12` `` of the ZX80) stay text; the two-name spans become a group's name or two spans.
- The first fill of `Units`: today's leading-digit rule, by a script once (the 22 chips it reads: gates, buffers, flip-flops, registers, the 74LS139's, 74LS244's and 74100's halves), then by hand for the chips it misses (the cases below).

## Questions for the step's start

- `Pins` too: its ranges (312 range spans in the sheets today) become a group's name or names written out, so `ExpandRange` and the range link go from the manual code; or `Groups` first and `Pins` later.
- A range in `Pins` crossing groups (a gate sheet's `` `1A`–`4A` ``: inputs A): written out, or reworded.
- Shift-click on a pin of a clipped group: still the whole group unclipped (P8l's Later), or the pin only.
- The Machine manuals' links (`U1.A0`, runs `U1`–`U5`): a group's name there too (`U1.A0-A15`), or unchanged.
- Whether a Unit's name is a link on the page too (`` `gate 2` `` lighting its pins), or only its members.

## Cases to check at the end

The chips the names did not describe, or where a choice was made; each one checked by the user on its Machine once the step is done (hover on the Board and on the chip's page, a click on each group's link under the analyzer, a Shift-click on the Board).

| Chip | Machine | What is irregular | What should happen |
|---|---|---|---|
| 6530 | BW-1 | Port B has no `PB6` (that pin is `CS1` on this mask); `PB7` doubles as the timer's interrupt; `` `A1 A0` `` in the prose is two pins in one span | Group `PB` (or `PB0-PB5,PB7`) of seven pins, read as bits 0–5 and 7; Units port A and port B, the address, data and selects shared |
| 74LS365 | BW-80 | Six buffers numbered at the end (`A3 Y3`); two enables shared by all | Groups `A1-A6`, `Y1-Y6`, `G1_N G2_N`; six Units `A1 Y1`…; hovering `A3` lights `Y3` and both enables |
| MC3446 | BW-2001 | Four transceivers lettered at the end (`DA RA BUSA`); `ENABC_N` enables three of them, `END_N` the fourth | Units A–D, `ENABC_N` in A, B and C (the case for a pin in several Units), `END_N` in D; hovering `ENABC_N` lights three channels |
| 74LS90 | Knob Meter, Stopwatch, Tennis | Two counters in one package: `CKA` → `QA` (÷2), `CKB` → `QB`–`QD` (÷5); the count `QA`–`QD` only when wired in series; two reset pairs | Group `QA-QD` kept (the Machines chain them); Units `CKA QA` and `CKB QB QC QD`, the resets shared; hovering `QA` lights `CKA`, not `QB` |
| 74LS93, 74177 | Bouncing Ball, Tennis, Typewriter, BW-2001, BW-80 | Same split (÷2 and ÷8); the 74177's `CLK1 CLK2` grouped as "clocks" by P8l, though they clock different Units | Units as the 74LS90's; the 74177's clock group reconsidered (two clocks of two counters are no value) |
| 2518 | Typewriter | Six shift registers numbered at the end (`IN1 OUT1`); `REC` and `CLK` shared | Groups `IN1-IN6`, `OUT1-OUT6`; six Units `IN1 OUT1`… |
| 6520 | BW-2001 | Two ports, each with its control lines and its own interrupt (`IRQA_N`, `IRQB_N`); `CS0 CS1` active high, `CS2_N` low; `` `RS1 RS0` `` in a bullet's prose | Units port A (`PA0`–`PA7`, `CA1 CA2`, `IRQA_N`), port B likewise; `CS2_N` outside the `CS0 CS1` group; `RS1 RS0` a link to the register select |
| 6522 | BW-2001 | Like the 6520 but one `IRQ_N`; `PB6` and `PB7` also the timers' | Units ports A and B, `IRQ_N` shared |
| 74LS157, 74LS244, 74100, 74LS139 | BW-2001, BW-80, Tennis, BW-1, Typewriter | Groups across Units: the 74LS157's `1A`–`4A` is the word chosen while `S` is low, its Units the four multiplexers | Shift-click on `2A` clips `1A`–`4A`; hovering `2A` lights `2B 2Y`, `S` and `G_N` |
| 74LS175, 74LS273, 74LS373 | Knob Meter, Typewriter, LED Computer, BW-80 | A register: one clock for all, a Unit is one bit | Hovering `3D` lights `3Q` (`3Q_N`), the clock and the clear; the D's and Q's are Groups |
| 74125 | BW-1 | Each buffer its own enable (`1OE_N`) | Units `1OE_N 1A 1Y`…; Groups `1A-4A`, `1Y-4Y`, `1OE_N-4OE_N` |
| 74LS164, 74LS165 | LED Chaser; Message, Typewriter, BW-2001, BW-80 | The 164's `A B` are AND-ed serial inputs (a value 0–3); the 165's `A`–`H` loaded in parallel, `H` shifted out first | `A-B` a Group; the 165's `A-H` read with `A` as bit 0 (it is not the order the bits come out) |
| 74LS154, 74LS138, 74145, 74LS145 | BW-2001, LED Computer, BW-1 | One-hot outputs (`Y0_N`–`Y15_N`), today two ranges (the `_N` does not expand) | One Group `Y0_N-Y15_N`, its pins written out; its value one bit low among sixteen |
| 74LS47, 74LS48, DIGIT, DIGITCC | Knob Meter, Stopwatch, Tennis, BW-1 | Segments `SA`–`SG` (`a`–`g` in the prose, lowercase, not pins); a digit's common pins `CA1 CA2` joined inside; `DP` alone | Groups of the segments; the prose's `` `a` ``–`` `g` `` stay text; `CA1 CA2` no group |
| 2513 | Message, Typewriter | Address from `A1` (no `A0`); `O5` the leftmost dot, `O1` the rightmost | `A1-A9` with `A1` as bit 0; `O1-O5` with `O1` as bit 0 |
| 2316B, 2332 | BW-2001, BW-80 | Chip selects whose polarity was fixed at manufacture; the `Pins` bullet `` `A0`–`A7`, `A8`, `A9`, `A10`, `A11` ``; the prose's `` `A11` ``, `` `A12` `` are the Machine's lines, not the chip's | Group `CS1-CS3` (2316B), `CS1 CS2`; the prose's Machine lines stay text |
| 6502 | BW-1, BW-2001, LED Computer | `PHI0`–`PHI2` grouped as "clocks" (`PHI0` in, `PHI1 PHI2` out) | Kept or dropped: one clock in and its two phases out are no value |
| BW80KB, USERPORT | BW-80, BW-2001 | Pins named after other chips' lines: the keyboard's rows `A8`–`A15`, the user port's `PA0`–`PA7`, `READ1 READ2`, `CA1`, `CB2` | Names as the sheet writes them; no Units |

## What the tests show

- A case over every Datasheet's every link and every tool: each click has a visible result (a clip, a measure, a refusal), none silent.
- The check's errors (a group's name that is a pin, a member missing, a pin in two Pin Groups, a bullet span naming nothing).
- `WorksWith` on the Units: today's cases unchanged on the 22 chips the rule read, the 74LS365, MC3446 and 74LS90 lighting their Units.
- The P8l session cases on the declared names; the Service Manuals' setups clipping the same pins.
