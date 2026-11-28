# P8l — Pin groups in datasheets

Roadmap step P8l (ARCHITECTURE.md#roadmap): the Logic Analyzer's Shift-click clips the pins a chip's Datasheet lists together in a new `Groups` section, instead of pins guessed from their names. Design: [PIN_GROUPS_DESIGN.md](PIN_GROUPS_DESIGN.md). Plan: [PIN_GROUPS_PLAN.md](PIN_GROUPS_PLAN.md).

## Why

Since P8i a Shift-click (or a click with `PIN | BUS` on `BUS`) clips a pin's whole bus as one Channel Group. Which pins form that bus is guessed: a Part's declared group if it has one (`declarePinGroup`, 13 groups on 11 Parts: `QA`–`QD`, `A`–`D`…), else the pins whose names differ only in their last run of digits, that run being the bit (`StemOf`: `A12` is bit 12 of `A#`).

The guess reads every name one way, but the names follow two conventions (NAMING.md, ADD_PART.md): digits at the end are a bit (`A0`–`A15`, `Y0_N`, `1A1`), a leading digit is a unit, a gate or a flip-flop (`1A`, `2Y`, `1CLK`). So on every gate package a Shift-click takes the same input across separate gates: on the Test Pattern's 74LS20, `2A` clipped `1A` and `2A` as "U6 A", where the player wanted gate 2's inputs `2A`–`2D` (the user, 2026-11-28). A name cannot tell a unit from a bit: `1D` is bit 1 of the 74LS273's register and the input of the 74LS74's first flip-flop. Trailing digits make odd buses too: the 74LS90's resets `R01 R02 R91 R92` as bits 1, 2, 91 and 92, the connectors' grounds `GND1`–`GND7`. And the 74LS30's eight inputs `A`–`H` make none.

Only the chip knows its groups, and its Datasheet already says them in prose ("`2A`–`2D`: inputs of gate 2"). Written as data there, a group is definitive, the odd chips are a line to edit, and the player can read on the sheet what a Shift-click takes, which nothing shows today.

## User decisions

The user, 2026-11-28:

- Pin Groups are data in each chip's Datasheet, not a rule on pin names: the one source of what a group is. The sections are filled once by a script, then by hand for the chips the script gets wrong; ADD_PART.md gains the step for new chips.
- Parsed at start-up: the code has a precise notion of a group, no guess left.
- A Pin Group is pins that together carry one value. A gate's inputs, not its output (a 74LS00 gate: `1A 1B`, read 0–3; `1Y` stays a signal of its own). Flip-flops in one package are separate (74LS74, 74LS107: no group), unless one clock clocks them all: a register (74LS175, 74LS273, 74LS373: its `D`s and its `Q`s).
- When in doubt, a group: one more group loses nothing (a Shift-click there clipped one pin). The value rule decides only where a pin could belong to two groups, choosing one making the other unavailable (`1A 1B` or `1A 1B 1Y`; a gate's `1A 1B` or the package's `1A 2A 3A 4A`). So the 6520's `RS0 RS1` and the 6522's `RS0`–`RS3`, the 2518's `IN1`–`IN6` and `OUT1`–`OUT6`, the 74LS47's and 74LS48's segment outputs are groups.

Chosen without asking:

- The section, `## Groups` after `## Pins`: one bullet a group, its pins as code spans and ranges as in `Pins` (`` `1A`–`1D` ``, `` `A0`–`A15` ``), bit 0 first, then optionally a colon and what the value is. A Part with none says `None.` Every Datasheet has the section, so a missing one is an error, never a silent "no groups".
- Read where the Datasheets are already read (the manual layer, `LoadManuals`), handed to the Session; the Part classes read no Markdown. `declarePinGroup`, `PinGroup`, `StemOf` and `BusBitOf` go: one source, not two.
- A Channel Group made by Shift-click is named by its reference and its first and last pins, an ASCII hyphen between (the analyzer's font has no en dash): `U6 2A-2D`, `U1 A0-A15` (today `U6 A`, `U1 A`; the declared ones were already `U1 QA-QD`). Its row's plate shows that name alone: the `[15:0]` the window adds to a group's name today would say the range twice. A hand group keeps it (`group 1[3:0]`).
- A pin in no Pin Group: a Shift-click clips it alone, as today for a pin with no partner. A group's name the Part lacks (a sheet failing its check) is skipped; fewer than two pins left, the pin is clipped alone.
- `GROUP` by hand: the ticked rows in Pin Group bit order when they are all one Pin Group's pins, else the top row most significant (today's fallback).
- Without Datasheets (a Session on a bare netlist, a test that loads none): no Pin Groups, every Shift-click clips one pin.
- Unchanged: a Shift-click on a pin of a clipped Channel Group still unclips the whole group (the confusion of 2026-11-28, a separate question).

## What the player sees

1. A Shift-click (or `BUS`) on a pin of a Pin Group clips the group's pins as one Channel Group, its plate `REF FIRST-LAST`. On the Test Pattern, `U6.9` (`2A`) clips `U6 2A-2D`; a hand group's plate still ends in `[n:0]`.
2. A Shift-click on a pin in no Pin Group clips that pin alone.
3. A chip's page in the binder shows `Groups` under `Pins`, its pins linked as the `Pins` bullets' are.
4. The Service Manuals' setups that Shift-click a bus (`UC3.A0`, `UF3.D0`, `U1.A0`, `IC2.O0`…) clip the same pins as before, under the new names.

## The first fill

What the script writes, then the hand fixes, chip by chip in the plan. The base is today's guess (trailing digits, the nine declared groups), then:

- Kept as today: the buses by trailing digits (`A0`–`A15`, `D0`–`D7`, `PA0`–`PA7`, `Y0_N`–`Y15_N`, `1A1`–`1A4`, `IO1`–`IO4`, `DIO1`–`DIO8`, the keyboards' rows and columns, `RS0`–`RS3`, `IN1`–`IN6`…), the pairs no one would call a value but which cost nothing (`CLK1 CLK2`, `PHI0`–`PHI2`, `G1_N G2_N`, `CA1 CA2`, `CS0 CS1`, `READ1 READ2`), the declared letters (`QA`–`QD`, `A`–`D`, `A`–`C`, `A`–`H`, `QA`–`QH`), and across units where a unit has one input: registers and words (74LS175, 74LS273, 74LS373, 74LS157; the 74100's two halves of four, `1D1`–`1D4`, `2D1`–`2D4`, and their `1G 2G`), one-input gates and buffers (74LS04, 74LS05, 7417: `1A`–`6A`, `1Y`–`6Y`; the 74125's `1A`–`4A`, `1Y`–`4Y`, `1OE_N`–`4OE_N`), the halves' enables (74LS244 `1OE_N 2OE_N`, 74LS139 `1G_N 2G_N`).
- Each gate's inputs, in place of the same input across gates: 74LS00, 02, 08, 32, 86 `1A 1B`…; 74LS10, 27 `1A`–`1C`…; 74LS20, 21 `1A`–`1D`, `2A`–`2D`; the 74LS139's selects `1A 1B`, `2A 2B`. Their outputs across gates (`1Y`–`4Y`) kept: no pin in two groups.
- Dropped: the dual flip-flops' groups across units (74LS74, 74LS107: none), ground pins (`GND1`–`GND7`), a digit's two common pins (`CA1 CA2`, `CC1 CC2`: one pin joined inside).
- Split: the 74LS90's resets, `R01 R02` and `R91 R92` (two AND-ed pairs).
- Dropped too: a switch's two terminals `1 2` (BUTTON, KEY, SLIDE).
- Added: the 74LS30's `A`–`H`, the 74LS164's serial inputs `A B`, the 74LS47's `SA_N`–`SG_N` and the 74LS48's `SA`–`SG`, a digit's segments `A`–`G`, the MC3446's `DA`–`DD`, `RA`–`RD`, `BUSA`–`BUSD`.

## What is new

1. The `Groups` section and its check, beside `Function` and `Pins` (`src/manual/manual.cpp`): every Datasheet has it; each bullet names at least two pins of the Part, no pin in two groups.
2. The parse: a Part's Pin Groups, each its pins in bit order, from the loaded Datasheets.
3. `AnalyzerSetup` takes its Pin Groups from the Session: `clipGroup` and `group` use them; `BusBitOf`, `StemOf`, `declarePinGroup` and `Component::pinGroups` removed, with the 11 Parts' declarations. The analyzer's window drops `[n:0]` from a Pin Group's plate.
4. The 72 Datasheets: `## Groups` on each (the script once, not kept; then the hand fixes).
5. The chip's page in the binder draws `Groups` after `Pins`.
6. Docs: ADD_PART.md's datasheet row and pin-names step (write the `Groups` section, no `declarePinGroup`), NAMING.md (a name says nothing about groups), GLOSSARY (Pin Group; Channel Group's Shift-click and example); the Service Manuals and Machine design docs that name a group by its old name; the README pictures that show one.

Untouched: the kernel, the Parts' behaviour, the Machines' circuits, the Puzzles, the analyzer's window but its plate's suffix.

## Tests

- Unit: the section's parse and check (a range, a list, `None.`, an unknown pin, a pin in two groups, a one-pin group, a missing section).
- Every Datasheet: its check passes against its Part's pin names (the existing case `manuals: every catalogue Part has a Datasheet`).
- Session: today's `clipGroup` cases (`A3`, `D0`, `PHI2`, `QC`, `1A1`…) on the Datasheets' groups, plus on the Test Pattern the 74LS20's `2A` → `2A`–`2D`, the 74LS08's `1A` → `1A 1B` and `1Y` → `1Y`–`4Y`, the 74LS74's `1D` alone, and no groups without Datasheets. The slow cases `session: … with every instrument` (LED Computer, BW-1, BW-2001, BW-80) clip their buses by Shift-click as the Service Manuals say (§4), on the Datasheets' groups.
- Screenshots (release, viewed): the 74LS20's page with its `Groups`; the analyzer after `--group U6.9 --clip U11.1` on the Test Pattern, its rows `U6 2A-2D` and `U11.1 1A`.
- Debug: the manual cases and the session group cases (not the slow ones) under the sanitizers. The full release suite.

## Later

- The datasheet's hover (P8j, `WorksWith`) finds a pin's unit by the same kind of name rule (a leading digit is a section); the same data could say it.
- A Shift-click on a pin of a clipped Channel Group unclips the whole group: whether a click should ever remove more than one pin.
