# P8l — Pin groups in datasheets — Design

How [PIN_GROUPS.md](PIN_GROUPS.md) is built. Plan: [PIN_GROUPS_PLAN.md](PIN_GROUPS_PLAN.md). Numbers in parentheses (§3) are the spec's items.

The Datasheets gain a `Groups` section, checked with `Function` and `Pins` by `CheckDatasheet` and parsed by `LoadManuals` into a map by Part name. `Load` (`src/ui/loaded.cpp`) hands that map to the Session's `AnalyzerSetup`, whose `clipGroup` and `group` read it in place of `BusBitOf`. The name rule (`StemOf`, `NameStem`) and the Parts' declarations (`declarePinGroup`, `PinGroup`, `Component::pinGroups`) are removed. The analyzer's window changes in one place: a Channel Group made from a Pin Group drops the `[n:0]` its plate adds today. Untouched: the kernel, the Parts' behaviour, the Machines' circuits, the rest of the analyzer (`groups()`, `ungroup`, triggers, rows).

## Files

| File | Change |
|---|---|
| `datasheets/*.md` (72) | `## Groups` appended after `## Pins` (§4) |
| `src/parts/catalogue.hpp` | `PinGroups`, `PinGroupsByPart` aliases |
| `src/manual/manual.hpp`, `.cpp` | `Manuals::pinGroups`; `DatasheetGroups`; `CheckDatasheet` checks `Groups`; `LoadManuals` fills the map |
| `src/ui/chip_panel.hpp`, `.cpp` | a third section, `Groups`, after `Pins` (§3) |
| `src/session/analyzer_setup.hpp`, `.cpp` | `setPinGroups`; `clipGroup` and `group` on Pin Groups; `ChannelGroup::hand`; `BusBitOf` removed |
| `src/ui/analyzer_window.cpp` | the plate's `[n:0]` for a hand group only |
| `src/ui/loaded.cpp` | the Session's analyzer given `manuals.manuals.pinGroups` |
| `src/instruments/logic_analyzer.hpp`, `.cpp` | `NameStem`, `StemOf` removed |
| `src/sim/component.hpp`, `.cpp` | `PinGroup`, `declarePinGroup`, `pinGroups`, `pinGroups_` removed |
| `src/parts/ls138.cpp`, `ls161.cpp`, `ls164.cpp`, `ls165.cpp`, `ls47.cpp`, `ls48.cpp`, `ls90.cpp`, `ls93.cpp`, `ls154.cpp`, `ttl145.cpp`, `ttl177.cpp` | the 13 `declarePinGroup` calls removed |
| `tests/manual/manual_test.cpp` | `Groups` parse and check cases; `manual: checks` with the third section |
| `tests/session/session_test.cpp` | the group cases and the four slow Machines' cases on the Datasheets' groups; new cases |
| `tests/instruments/logic_analyzer_test.cpp` | `analyzer: StemOf` removed |
| `machines/110-led-computer/manuals/service.md`, `machines/120-bw1/manuals/service.md` | `U1 A`, `U1 D` → `U1 A0-A15`, `U1 D0-D7` |
| `machines/110-led-computer/docs/LED_COMPUTER_DESIGN.md`, `machines/120-bw1/docs/BW1_DESIGN.md` | the same names, and `U1 PHI` → `U1 PHI0-PHI2` |
| `docs/recipes/ADD_PART.md`, `docs/NAMING.md`, `docs/GLOSSARY.md`, `docs/ARCHITECTURE.md` | §6 |
| `docs/readme/analyzer.png` | regenerated: its rows were `U1 A[15:0]`, `U1 D[7:0]` (`tools/readme_shots.py`, `--group U1.A0,U1.D0`) |
| `docs/readme/binder-datasheet.png` | regenerated if the 74LS161's `Groups` shows in it |

## 1. The section (§1, §4)

```markdown
## Groups

- `1A`–`1D`: inputs of gate 1
- `2A`–`2D`: inputs of gate 2
- `1Y`, `2Y`
```

A bullet's pins are `BulletPins(bullet)` (`src/manual/manual.cpp`): the code spans before the first `:`, a range `a`–`b` expanded by `ExpandRange`, several ranges and names in one bullet (`` `Y0_N`–`Y9_N`, `Y10_N`–`Y15_N` ``: `ExpandRange` cannot take `Y0_N`–`Y15_N`). Bit 0 is the first pin. Text after the colon is the player's; none is required. A Part with no group has the one paragraph `None.` instead of bullets.

### `src/parts/catalogue.hpp`

```cpp
// A Part's Pin Groups (P8l): each one value's pin names, bit 0 first, from its Datasheet's
// `Groups` section; by Part name (PartInfo::name).
using PinGroups = std::vector<std::vector<std::string>>;
using PinGroupsByPart = std::map<std::string, PinGroups, std::less<>>;
```

In `bw_parts`, the one layer both `bw_manual` (through `bw_netlist`) and `bw_session` (through `bw_machine`, `bw_board`, `bw_netlist`) see. Plain aliases: no type to keep in step with the parse.

### `src/manual/manual.hpp`

```cpp
struct Manuals {
    std::optional<Markdown> user, service;
    std::map<std::string, Markdown, std::less<>> datasheets;
    PinGroupsByPart pinGroups;  // P8l: each loaded Datasheet's Groups, by Part name
};

// A Datasheet's `Groups` section (P8l): one entry a bullet, BulletPins' order. Empty for `None.`
// or no section (CheckDatasheet reports the latter).
PinGroups DatasheetGroups(const Markdown& datasheet);
```

`LoadManuals` sets `pinGroups[name] = DatasheetGroups(*doc)` beside `datasheets.emplace` for each Datasheet it loads, whether its check passed or not (a warning, as today, never fatal).

### `CheckDatasheet`

`kSections` becomes `{{"Function"}, {"Pins"}, {"Groups"}}` (`CheckShape`: required, in that order, nothing after). Then, against `PartPinNames(part)`:

- the section is either bullets only or the one paragraph `None.`: else `Groups: bullets, or None.`;
- each bullet names at least two pins: else `Groups: a group of one pin`;
- each pin is the Part's: else `Groups: no pin X`;
- no pin in two bullets, nor twice in one: else `Groups: X in two groups`.

Each message at the bullet's line (`Block::line`; the section's heading line for the first), not line 0 as `Pins: missing` (a missing pin has no line).

A Part without pin names (`R`, `C`: no Component) can only have `None.`; its sheet gets it.

### Tests (`tests/manual/manual_test.cpp`, cases `manual: Groups …`, `[manual]`)

- `manual: Groups parsed`: a range, a list, both in one bullet, text after the colon, `None.` → empty.
- `manual: Groups checked`: an unknown pin, a one-pin group, a pin in two groups, a missing section, bullets and `None.` together; each its message.
- `manual: checks` (existing): its 74LS00 sheet gains `## Groups`, so the clean case stays clean; the shape message becomes `sections must be: Function, Pins, Groups`.
- Every real sheet: the existing `manuals: every catalogue Part has a Datasheet` (`tests/machines/manuals_test.cpp`) runs `CheckDatasheet` on all 72, so it now requires the sections and checks their pins.

## 2. The binder (§3)

`ChipPanel` (`src/ui/chip_panel.hpp`) gains `ManualView groups_`; the loop in `ChipPanel::draw` over `{"Function", &function_}, {"Pins", &pins_}` gets `{"Groups", &groups_}`. The section's code spans are the chip's pins, linked as `Pins`' are (`LinkScope::Chip`, P8j). No web path to write (`gpu_render_web.cpp` renders ImGui's draw lists, whatever they hold); the web preset is built anyway, as AGENTS.md asks after a change to what `bw_ui` draws.

## 3. The analyzer (§1, §2)

### `src/session/analyzer_setup.hpp`

```cpp
    // The Pin Groups of the Machine's Parts (P8l: its Datasheets'), by Part name; none until set.
    void setPinGroups(PinGroupsByPart groups);
    ...
private:
    // The Pin Group holding `reference`'s pin `index` (pin number − 1), and the pin's bit in it;
    // nullopt for a passive Part, a pin in none, or no groups.
    struct GroupHit { const std::vector<std::string>* pins; std::size_t bit; };
    std::optional<GroupHit> pinGroupOf(std::string_view reference, PinIndex index) const;
    PinGroupsByPart pinGroups_;
```

`ChannelGroup` gains `bool hand = false;`, true for `group()`'s; its `name` comment becomes `"U1 A0-A15"; hand-made: "group 1"`. `ClipGroupResult::group`'s comment: `nullopt: the pin is in no Pin Group, clipped alone`.

`pinGroupOf`: the Part name from `build_->machine->designCircuit().parts` (`LoadedPart::reference`, `info->name`), the pin's name from the design Component's `pins()[index].name` as `BusBitOf` reads it today, then the first group of `pinGroups_[name]` holding that name.

### `clipGroup(reference, pin)`

As today but for where the members come from: `padLead`; if `lead->chip` and `pinGroupOf` finds a group, its members are that group's pins in order, each turned into its pin number (the index of its name in the Component's `pins()`, plus one; a name the Component lacks is skipped, a sheet that failed its check); fewer than two members left, or no group: the pin is clipped alone (`ClipGroupResult{channel, nullopt}`). The free-channel check, `clip` of each member in bit order, `leaveGroup` and the new `ChannelGroup` stay. Its name: `std::format("{} {}-{}", reference, pins.front(), pins.back())`. The refusal reads `group U2 1A1-1A4 needs 4 channels, 2 free`.

### `group(channels)` (hand `GROUP`)

The `BusBitOf` ordering becomes: when every Channel's Clip is a chip pin of one reference and `pinGroupOf` gives the same group for each, the Channels in their bits' order; else reversed as given (today's fallback). The name stays `group N`, `hand` true.

### `src/ui/analyzer_window.cpp`

The plate's name (`AnalyzerWindow::draw`, `isGroup ? std::format("{}[{}:0]", group->name, …)`) adds `[n:0]` only when `group->hand`: a Pin Group's name already shows its range (`U1 A0-A15`, ten characters, as `U1 A[15:0]` was). The longest names on the Machines (`U1 PHI0-PHI2`, `U2 1A1-1A4`) checked against the plate's clip at the analyzer's minimal size in the phase 2 shot.

### `src/ui/loaded.cpp`

`Load` builds the Session into a local, calls `session.analyzer().setPinGroups(manuals.manuals.pinGroups)` (a copy: the binder keeps its own), and returns it, in both of its returns that make a Session (a netlist without a Board has no Machine: `clipGroup` already refuses there). `ApplyBenchOptions` (`--group`) runs after `Load` in `main.cpp`, so start-up flags see the groups.

### Removed

`BusBitOf` (`analyzer_setup.cpp`); `NameStem`, `StemOf` (`src/instruments/logic_analyzer.hpp/.cpp`) and the case `analyzer: StemOf`; `PinGroup`, `declarePinGroup`, `pinGroups`, `pinGroups_` (`src/sim/component.hpp/.cpp`) and the 11 Parts' 13 calls. Nothing else reads them (`grep` of `src`, `tests`, `tools`, 2026-11-28). The comments in `analyzer_setup.hpp` on `ChannelGroup`, `ClipGroupResult`, `clipGroup` and `group` are rewritten for Pin Groups.

### Tests (`tests/session/session_test.cpp`, `[session]`)

A helper `GivePinGroups(Session&)` loads the groups the way `Load` does: `LoadManuals(test::RootDir(), test::RootDir() / "datasheets", session.machine()->designCircuit()).manuals.pinGroups` given to `setPinGroups`. `HeartbeatSession(bool groups = true)` calls it unless asked not to; so do `session: clip a bus by letters` on its `dark_led` Session and the four slow cases that clip buses by Shift-click: `session: led computer with every instrument`, `session: bw1 with every instrument`, `session: bw2001 with every instrument`, `session: bw80 with every instrument` (`[slow]`; they are the tests of the Service Manuals' setups, spec §4: `U1.A0`, `UF3.A0`, `UC3.A0`, `IC2.O0` clip the same pins).

- `session: clip a group`: as today, names `U1 A0-A15`, `U1 D0-D7`, `U1 PHI0-PHI2`.
- `session: clip a bus the Part declares` becomes `session: clip a bus by letters`: `U1 QA-QD`, `U2 A-D`, `ENP` alone, the hand group in bit order; unchanged otherwise.
- `session: group refused without enough channels`: the message `group U2 1A1-1A4 needs 4 channels, 2 free`.
- `session: clip a gate's inputs` (new): on the Test Pattern (`test::NetlistPath("test_pattern")`), `U6.9` (`2A`, 74LS20) clips `U6 2A-2D`, bit 0 `2A`; `U11.1` (`1A`, 74LS08) clips `U11 1A-1B`; `U11.3` (`1Y`) clips the outputs `U11 1Y-4Y`; `U14.2` (`1D`, 74LS74) is clipped alone.
- `session: no group without Datasheets` (new): `HeartbeatSession(false)`: `clipGroup("U1", "A3")` clips `A3` alone.

## 4. The fill (§4)

Once, not kept: a scratch C++ lister (`c++ -std=c++23 -Isrc lister.cpp` against the release build's `libbw_parts.a`, `libbw_instruments.a`, `libbw_sim.a`, `libbw_text.a`; it calls `AllParts`, `PartPinNames` and each Part's `pins()` and `pinGroups()`) writes every catalogue Part's pins with their kinds and the declared groups as JSON; a scratch Python script (`python3 -I`, standard library) builds each Part's groups from today's rule (trailing digits over non-power, non-NC pins; a declared group first) with the spec's changes (§ The first fill), and appends to each sheet:

```markdown

## Groups

- `A0`–`A15`: address bus
```

A bullet is written as the fewest maximal ranges `ExpandRange` gives back exactly, from three pins up, the rest as names: `` `A0`–`A15` ``, `` `Y0_N`–`Y9_N`, `Y10_N`–`Y15_N` ``, `` `1A`, `1B` ``. Its text after the colon is the matching `Pins` bullet's when that bullet covers exactly the same pins (`address bus`), `inputs of gate N` for a gate's inputs, else none. The diff of the 72 sheets is then read whole, and fixed by hand where the words or the groups are wrong.

## 5. Docs (§6)

- ADD_PART.md, the `datasheets/74LSNN.md` row (`## Function`, `## Pins`, now `## Groups`: its format, `None.`, checked by `manuals: every catalogue Part has a Datasheet`) and the pin-names bullet: no `declarePinGroup`; what a group is (one value; a gate's inputs, not its output; a register's bits; when in doubt a group). Its reference commits stay.
- NAMING.md, Pin names: a name says nothing of groups, the Datasheet's `Groups` does.
- GLOSSARY: **Pin Group** (new; not a **Section**, a chip's unit, nor a **Bus**, a Machine's Nets); **Channel Group** clipped from a Pin Group, its example `U1 A0-A15`.
- ARCHITECTURE: the P8l row done, with the date and the links.
- The 110 and 120 Service Manuals: `U1 A`, `U1 D` → `U1 A0-A15`, `U1 D0-D7` (the analyzer's row names); the same in their Machine design docs (`LED_COMPUTER_DESIGN.md`, `BW1_DESIGN.md`, with `U1 PHI0-PHI2`).

## Checks

- Phase 1: release `ctest --preset release -j -R "manual"` (the `manual:` and `manuals:` cases); debug `ctest --preset debug -j -R "^manual: "`; the web preset built; a shot of the 74LS20's page (`bw_ui machines/050-test-pattern/test_pattern.bwn --probe U6.9 --manual datasheet --binder-height 90%`, the binder taller so `Groups` is on screen), viewed.
- Phase 2: debug `ctest --preset debug -j -R "^session: (clip|group|unclip leaves|hand groups|no group)"` (none of the slow cases); a shot of `--pop analyzer --group U6.9 --clip U11.1` on the Test Pattern, viewed; the full release suite (it holds the `session:`, `analyzer:` and slow cases).
- Phase 3: docs; `python3 -I tools/readme_shots.py analyzer` (and `binder-datasheet` if its picture shows `Groups`; the script's usage checked first), the new pictures viewed.
