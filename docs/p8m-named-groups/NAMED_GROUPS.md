# P8m — Named pin groups

Roadmap step P8m (ARCHITECTURE.md#roadmap): a Datasheet declares each Pin Group by a name and its pins, written out; a name in a sheet is then a pin, a group, or not a link, looked up and never parsed. One object, a chip's set of pins, goes from a click (a page's link, a Board pad, a Shift-click) to every tool, and every tool answers it. Basic spec (2026-11-28); the design and the plan come when the step is implemented, after the questions below.

## Why

P8l made Pin Groups data, but a range is still read by a rule on names: `ExpandRange` decides that `` `A`–`D` `` is `A B C D` because the letters count up, and gives up on `` `Y0_N`–`Y15_N` ``. A group's row is named back from its first and last pins, so the 6530's `PB0`–`PB5`, `PB7` is called `PB0-PB7`, six pins named as eight. What the player met (the user, 2026-11-28):

- I click, nothing happens. A range on a chip's page is one link for several pins, and a page's link reaches a tool only when it is one pin (`RouteLink`): under the analyzer, `` `A`–`D` `` and `` `QA`–`QD` `` on the 74LS161's page frame the chip and clip nothing, while `` `QA` `` alone clips. 45 of the `Groups` bullets are lists (`` `1A`, `1B` ``, `` `R01`, `R02` ``, the 74LS154's two ranges): no link there is the group. A span naming two pins (`` `RS1 RS0` `` on the 6520, `` `A1 A0` ``) is silently no link at all.
- The same idea twice in each layer: `BoardTarget::pad` and `pads`, `ManualLink::pin` and `pins`, `AnalyzerSetup::clip` and `clipGroup`, `unclip` and `unclipGroup`, a four-way branch in `ToolClick`.

The user's design (2026-11-28): a group is declared once in its chip's sheet, with a name and its pins; anywhere a name is written, it is looked up: a pin of the chip, else a group of the chip. Rendering and clicking then decide what to do with the group, the same object everywhere.

## User decisions

The user, 2026-11-28:

- A Datasheet's `Groups` section declares each group with a name and its pins listed one by one; no name is parsed into pins.
- A code span on a chip's page is a pin if the chip has that pin, else a group if the sheet declares that name, else not a link. A pin is a group of one.
- A group's name is what the analyzer's row shows (with the reference: `U2 A-D`). A hand group (`GROUP`) keeps its generated name (`group 1[3:0]`).
- A full roadmap step, its aim robustness: no click that does nothing, no chip handled apart in code.

Chosen without asking, to confirm at the step's start:

- The syntax keeps code spans (the Markdown has no link syntax): `` - `A-D` = `A` `B` `C` `D`: value to load ``. The author chooses the name: `` `1A-1B` `` on a gate, `` `PB` `` or `` `PB0-PB5,PB7` `` on the 6530.
- The one object: a chip's reference and its pins in bit order (bit 0 first) and the group's name. A Board pad gives a set of one; with Shift or `BUS`, the group holding that pin; a page's link, what it names.
- Every tool answers every set: the analyzer clips it (one pin a row, several a Channel Group; clipped already: unclipped); the probe, the meter and the scope measure a set of one and, given several, say why on the bench (a refusal line, as for a full analyzer) besides framing the chip. Nothing is silent.
- The datasheet check, at start-up and in the tests: a group's name is no pin's name, its pins exist, no pin in two groups, every pin of the chip in `Pins` (a group's name there counts its pins), and a code span in a `Pins` or `Groups` bullet's names that names nothing is an error. The 145 code spans in the sheets' prose that are values or a Machine's signals (`` `00` ``, `` `$FFFF` ``, segments `` `a` ``–`` `g` ``, `` `A12` `` of the ZX80) stay text; the two-name spans become a group's name or two spans.

## Questions for the step's start

- `Pins` too: its ranges (312 range spans in the sheets today) become a group's name or names written out, so `ExpandRange` and the range link go from the manual code; or `Groups` first and `Pins` later.
- A range in `Pins` crossing groups (a gate sheet's `` `1A`–`4A` ``: inputs A): written out, or reworded.
- Shift-click on a pin of a clipped group: still the whole group unclipped (P8l's Later), or the pin only.
- The Machine manuals' links (`U1.A0`, runs `U1`–`U5`): a group's name there too (`U1.A0-A15`), or unchanged.

## What the tests show

- A case over every Datasheet's every link and every tool: each click has a visible result (a clip, a measure, a refusal), none silent.
- The check's errors (a group's name that is a pin, a member missing, a pin in two groups, a bullet span naming nothing).
- The P8l session cases on the declared names; the Service Manuals' setups clipping the same pins.

## Later

- The datasheet hover (P8j, `WorksWith`) still finds a pin's unit by a leading digit: a unit (`1A 1B 1Y`) is not a value group, and could be declared the same way.
