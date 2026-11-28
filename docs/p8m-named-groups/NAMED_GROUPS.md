# P8m — Named pin groups and units

Roadmap step P8m (ARCHITECTURE.md#roadmap): a Datasheet declares its chip's Pin Groups (pins carrying one value, for the analyzer) and its Units (pins working together, for the hover), each by a name and its pins written out; a name in a sheet is then a pin, a group, or not a link, looked up and never parsed. One object, a chip's set of pins, goes from a click (a page's link, a Board pad, a Shift-click) to every tool, and every tool answers it. Design: [NAMED_GROUPS_DESIGN.md](NAMED_GROUPS_DESIGN.md). Plan: [NAMED_GROUPS_PLAN.md](NAMED_GROUPS_PLAN.md).

## Why

P8l made Pin Groups data, but a range is still read by a rule on names: `ExpandRange` decides that `` `A`–`D` `` is `A B C D` because the letters count up, and gives up on `` `Y0_N`–`Y15_N` ``. A group's row is named back from its first and last pins, so the 6530's `PB0`–`PB5`, `PB7` is called `PB0-PB7`, six pins named as eight. What the player met (the user, 2026-11-28):

- I click, nothing happens. A range on a chip's page is one link for several pins, and a page's link reaches a tool only when it is one pin (`RouteLink`): under the analyzer, `` `A`–`D` `` and `` `QA`–`QD` `` on the 74LS161's page frame the chip and clip nothing, while `` `QA` `` alone clips. 45 of the `Groups` bullets are lists (`` `1A`, `1B` ``, `` `R01`, `R02` ``, the 74LS154's two ranges): no link there is the group. A span naming two pins (`` `RS1 RS0` `` on the 6520, `` `A1 A0` `` on the 6530) is silently no link at all.
- The hover (P8j, `WorksWith`) finds a pin's unit by a leading digit (`2A` is gate 2). Right on the 22 chips named that way, silent on the others: the 74LS365's buffers (`A3 Y3`), the MC3446's transceivers (`DA RA BUSA`), the 74LS90's two counters (`CKA QA`, `CKB QB QC QD`) light nothing but the pin hovered.
- The same idea twice in each layer: `BoardTarget::pad` and `pads`, `ManualLink::pin` and `pins`, `AnalyzerSetup::clip` and `clipGroup`, `unclip` and `unclipGroup`, a four-way branch in `ToolClick`.

The user's design (2026-11-28): a group is declared once in its chip's sheet, with a name and its pins; anywhere a name is written, it is looked up: a pin of the chip, else a group of the chip. Rendering and clicking then decide what to do with the group, the same object everywhere.

## User decisions

The user, 2026-11-28, from the roadmap row:

- A Datasheet's `Groups` section declares each Pin Group with a name and its pins listed one by one; no name is parsed into pins.
- A code span on a chip's page is a pin if the chip has that pin, else a group if the sheet declares that name, else not a link. A pin is a group of one.
- A group's name is what the analyzer's row shows (with the reference: `U2 A-D`). A hand group (`GROUP`) keeps its generated name (`group 1[3:0]`).
- Two kinds, both declared in the sheet: a Pin Group is pins carrying one value (the 74LS20's `2A`–`2D`, seen as a number in the analyzer), a Unit is pins working together (`2A`–`2D` and `2Y`, lit together by the hover: what goes in and comes out of gate 2). The hover stays; it reads the Units, the leading-digit rule goes. Not tags on pins: a Unit's list is the same information, written where the player can read it, in the same notation as `Groups`.
- The glossary's Section (the pins of one unit) is renamed Unit; the sheet's heading is `## Units`.
- A hovered pin lights the union of every Unit it is in.
- A full roadmap step, its aim robustness: no click that does nothing, no chip handled apart in code.

The user, 2026-11-28, at the step's start:

- `Pins` too, now: every range in every sheet (`Pins`, `Groups`, prose) becomes a group's name or names written out; `ExpandRange` and the range link go.
- A `Pins` range crossing groups is reworded by group: the groups named where there are groups (74LS08: `` `1A-1B`, `2A-2B`, `3A-3B`, `4A-4B`: inputs ``), the pins written out where there are none (74LS90: `` `QB`, `QC`, `QD` ``).
- A Shift-click (or `BUS`) on a pin of a clipped Channel Group unclips the whole group, as today: it hands the analyzer the Pin Group, and a set clipped already is unclipped.
- The Machine manuals' `REF.NAME` links look up a group's name too (`U10.1Q-4Q`); their 6 ranges (`` `U10.1Q`–`U10.4Q` ``…) are rewritten so. Runs `` `U1`–`U5` `` are unchanged.
- A Unit's name is plain text, only its members are links (a Unit has no bit order: clipped, it would read as a meaningless number).
- The 6530's port B is `PB0-PB5,PB7`.
- The 6502's `PHI0`–`PHI2` and the 74177's `CLK1 CLK2` stay Pin Groups.

Chosen without asking (the user may overturn them):

- The syntax keeps code spans (the Markdown has no link syntax): `` - `A-D` = `A` `B` `C` `D`: value to load ``; a Unit `` - gate 2 = `2A` `2B` `2C` `2D` `2Y` ``. A Unit's member may be a group's name (`` - port A = `PA0-PA7` `CA1` `CA2` `IRQA_N` ``), looked up as anywhere else; a Pin Group's members are pins.
- A group's name is its first and last pins joined by an ASCII hyphen (`A0-A15`, `2A-2D`, `1A-1B`, `G1_N-G2_N`): the analyzer's rows keep P8l's names, and the name says which pins. The 6530's `PB0-PB5,PB7` is the one that lists its gap.
- The two kinds' rules:

  | | Groups (value) | Units (function) |
  |---|---|---|
  | For | the analyzer: clip and read a value | the hover: what goes in and comes out |
  | 74LS20 | `2A-2D` = `2A`–`2D`; `1Y-2Y` | gate 2 = `2A`–`2D`, `2Y` |
  | Order | bit 0 first | none |
  | A pin in none | clipped alone | shared: works with every Unit's pins |
  | A pin in two | never | allowed: the MC3446's `ENABC_N` enables channels A, B and C, not D |
  | A chip with none | `None.` | `None.`: the hover lights the pin alone |

  The two are independent (the 74LS20's `1Y-2Y` crosses its Units). A pin in no Unit, on a chip with Units, is shared: it lights every Unit's pins (the 74LS175's `CLK`); on a chip whose `Units` is `None.`, the pin alone.
- The one object, a Pin Set: a chip's reference, its pins in bit order (bit 0 first) and the group's name ("" for one pin). A Board pad gives a set of one; with Shift or `BUS`, the Pin Group holding that pin; a page's link, what it names (Shift widens a link of one pin as it does a pad).
- Every tool answers every set: the analyzer clips it (one pin a row, several a Channel Group named `REF name`); clipped already (its one pin clipped, or one Channel Group of exactly its pins), unclipped. The probe, the meter and the scope take one pin; given several they refuse with a line on the bench (`Probe: one pin at a time`) and the Board frames the pins. Nothing is silent.
- A Shift-click on a pin of a hand group (`GROUP`): the Pin Group is clipped, the pin leaving the hand group (today the hand group was unclipped: it is not the set the click names). Likewise a Shift-click (or a click with `BUS`) on a loose clipped pin of a Pin Group clips the group, where today it unclipped the pin: with `BUS` on, a pin of a chip's group is unclipped alone by its row's × or with `PIN`.
- A Part with no pin names (`R`, `C`: no Component, `PartPinNames` empty) has its sheet's names unchecked, as today's coverage is; its `Groups` and `Units` are `None.`.
- A range in prose that is no group becomes its two ends in words (`` `A0` to `A5` ``): two pin links, read as the range they were.
- The datasheet check, at start-up and in the tests: a group's name is no pin's and no other group's; a Unit's name no other Unit's; members exist (a Unit's: pins or groups' names), at least two pins; no pin in two Pin Groups; every pin of the chip in `Pins` (a group's name there counts its pins); a code span in a `Pins` bullet's names that names nothing is an error; and anywhere in a sheet, a range between two names (`` `QA`–`QD` ``) or one span of several names (`` `RS1 RS0` ``) is an error. The 145 code spans in the sheets' prose that are values or a Machine's signals (`` `00` ``, `` `$FFFF` ``, segments `` `a` ``–`` `g` ``, `` `A12` `` of the ZX80) stay text. The Machine manuals' check: `REF.NAME` a pin or a group of REF, and no range between two of one part's pins.
- The first fill: `Groups` rewritten from P8l's bullets by a script (each named by its ends), `Pins` and prose ranges by the same script (a group's name, else written out in `Pins`, else the two ends in words), `Units` from today's leading-digit rule on the 22 chips it reads (gates, buffers, flip-flops, registers, the 74LS139's, 74LS244's and 74100's halves), all once and not kept; then by hand for the chips it misses (the cases below).

## What the player sees

1. A chip's page shows `Groups` and `Units` under `Pins`. Every code span naming a pin or a group is a link: a group's name (`` `A0-A15` ``) lights its pads when hovered, as a range did.
2. Under the analyzer, a click on a group's link clips the group as one Channel Group, its plate `REF name` (`U5 QA-QD`); a second click unclips it. A pin's link clips the pin, as today.
3. Under the probe, the meter or the scope, a group's link frames its pins on the Board (the box of its pads) and the bench says `Probe: one pin at a time` (`Meter:`, `Hook:`). A pin's link measures, as today.
4. A Shift-click (or `BUS`) on a Board pad clips its Pin Group, named as the sheet names it; on a pin of that group once clipped, unclips it. The BW-1's 6530 port B (`U2`, the one wired) reads `U2 PB0-PB5,PB7`.
5. Hovering a pin (on the Board or the page) lights the pins of every Unit it is in and the chip's shared pins: the 74LS365's `A3` lights `Y3`, `G1_N`, `G2_N`; the MC3446's `ENABC_N` channels A, B and C; the 74LS90's `QA` lights `CKA` and the resets, not `QB`. The 22 chips the leading digit read light as before.
6. In a Machine's manual `` `U10.1Q-4Q` `` is one link to the group: clipped as one Channel Group, framed under the probe.

## What is new

1. The sheets' notation: `Groups` as `` `NAME` = `P` `Q`… ``, a new `## Units` after it, `Pins` and prose naming groups instead of ranges; all 72 sheets rewritten. The 6 ranges in the Machine manuals.
2. The manual layer reads names, never parses them: `DatasheetNames` (a chip's Pin Groups and Units), `NameOnChip` (a pin, else a group, as a Pin Set), the check's new rules; `ExpandRange`, `BulletPins` and the three-span range link removed. `LinkAt` takes the Datasheets' names (a `LinkContext`).
3. The Pin Set: one type from a click to a tool. `ManualLink` and `BoardTarget` carry one set of pads (no `pin` beside `pins`, no `pad` beside `pads`), `BoardClick` the set a link named, `RouteLink` routes any set, `SetRefusal` says which tools take one pin.
4. `AnalyzerSetup`: `clip(set)`, `clipped(set)`, `unclip(set)`, `unclip(row)` and `pinGroupOf`, in place of `clip`/`clipGroup` and `unclip`/`unclipGroup`; groups named by the sheet.
5. `WorksWith` on the sheet's Units; the Board and the chip's page given them.
6. Docs: GLOSSARY (Section → Unit, Pin Group, Pin Set, Channel Group), ADD_PART.md's datasheet row, NAMING.md, the Machine docs and README pictures that name a group whose name changes.

Untouched: the kernel, the Parts, the Machines' circuits and Boards, the Puzzles, the analyzer's window but its × and the scope's and probe's behaviour on one pin.

## Tests

- Unit (manual): the names parsed (`Groups`, `Units`, `None.`); the check's errors (a group's name that is a pin, a name twice, a member missing, a pin in two Pin Groups, a group of one, a `Pins` span naming nothing, a range, two names in a span, a missing `Units`); `NameOnChip` and `LinkAt` on a pin, a group, nothing, in both scopes.
- Every Datasheet: `manuals: every catalogue Part has a Datasheet` with the new rules (no range, no span of two names, every bullet name a pin or a group: no link left that names several pins but one); every Pin Group fits the analyzer's Channels. Every Machine's manuals: `manuals: every Machine's manuals pass their checks` with the names (`REF.NAME` resolves, no pin range).
- Every tool (view): `RouteLink` and `SetRefusal` for every Owner on a pin and on a set of several: measured, or refused and framed, never nothing.
- `WorksWith` on the Units: today's cases unchanged (74LS00, 74LS273, 74LS157, 74LS74, 74LS244, 74LS20); the 74LS365, MC3446 and 74LS90 lighting their Units; a chip with `None.`. Once during the fill (not kept): the Units against the leading-digit rule on its 22 chips, every pin the same.
- Session: the P8l group cases on `clip(pinGroupOf(…))`, their names from the sheets; a set clipped then clicked again unclipped; a Shift-click on a clipped group's pin unclips it; the slow `session: … with every instrument` cases clipping the same pins.
- Screenshots (release, viewed): the 74LS20's page with `Groups` and `Units`; the MC3446's page and Board with `ENABC_N` hovered; the analyzer after a group's link was clicked; the 6530's port B row.
- Speed: no kernel change; `WorksWith` on Units runs once a frame for one hovered pin over a chip's few Units (no measurable UI ms); the speed ratio and UI ms printed by the shots, compared with before.
- Debug: the manual, pin-marks, focus and session group cases under the sanitizers (not the slow ones). The full release suite.
- The user, once done: the cases below on their Machines.

## Cases to check at the end

The chips the names did not describe, or where a choice was made; each one checked by the user on its Machine once the step is done (hover on the Board and on the chip's page, a click on each group's link under the analyzer, a Shift-click on the Board).

| Chip | Machine | What is irregular | What should happen |
|---|---|---|---|
| 6530 | BW-1 | Port B has no `PB6` (that pin is `CS1` on this mask); `PB7` doubles as the timer's interrupt; `` `A1 A0` `` in the prose is two pins in one span | Group `PB0-PB5,PB7` of seven pins, read as bits 0–5 and 7; Units port A and port B, the address, data and selects shared |
| 74LS365 | BW-80 | Six buffers numbered at the end (`A3 Y3`); two enables shared by all | Groups `A1-A6`, `Y1-Y6`, `G1_N-G2_N`; six Units `A1 Y1`…; hovering `A3` lights `Y3` and both enables |
| MC3446 | BW-2001 | Four transceivers lettered at the end (`DA RA BUSA`); `ENABC_N` enables three of them, `END_N` the fourth | Units A–D, `ENABC_N` in A, B and C (the case for a pin in several Units), `END_N` in D; hovering `ENABC_N` lights three channels |
| 74LS90 | Knob Meter, Stopwatch, Tennis | Two counters in one package: `CKA` → `QA` (÷2), `CKB` → `QB`–`QD` (÷5); the count `QA`–`QD` only when wired in series; two reset pairs | Group `QA-QD` kept (the Machines chain them); Units `CKA QA` and `CKB QB QC QD`, the resets shared; hovering `QA` lights `CKA`, not `QB` |
| 74LS93, 74177 | Bouncing Ball, Tennis, Typewriter, BW-2001, BW-80 | Same split (÷2 and ÷8); the 74177's `CLK1 CLK2` clock different Units | Units as the 74LS90's; the 74177's `CLK1-CLK2` kept as a group (the user, 2026-11-28) |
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
| 2316B, 2332 | BW-2001, BW-80 | Chip selects whose polarity was fixed at manufacture; the `Pins` bullet `` `A0`–`A7`, `A8`, `A9`, `A10`, `A11` ``; the prose's `` `A11` ``, `` `A12` `` are the Machine's lines, not the chip's | Group `CS1-CS3` (2316B), `CS1-CS2`; the prose's Machine lines stay text |
| 6502 | BW-1, BW-2001, LED Computer | `PHI0`–`PHI2` grouped as "clocks" (`PHI0` in, `PHI1 PHI2` out) | `PHI0-PHI2` kept (the user, 2026-11-28) |
| BW80KB, USERPORT | BW-80, BW-2001 | Pins named after other chips' lines: the keyboard's rows `A8`–`A15`, the user port's `PA0`–`PA7`, `READ1 READ2`, `CA1`, `CB2` | Names as the sheet writes them; no Units |

## Later

- A Unit as a link (`gate 2` clipping its pins) if a use appears: today a Unit has no value to read.
- A Pin Group across chips (a Machine's 16-bit bus over two 74LS244s) is a hand group (`GROUP`), as today.
