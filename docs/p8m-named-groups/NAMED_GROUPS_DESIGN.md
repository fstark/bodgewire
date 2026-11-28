# P8m — Named pin groups and units — Design

How [NAMED_GROUPS.md](NAMED_GROUPS.md) is built. Plan: [NAMED_GROUPS_PLAN.md](NAMED_GROUPS_PLAN.md). Numbers in parentheses (§3) are the spec's items.

The kernel, the Parts, the Machines' circuits and Boards are untouched. New: the sheets' notation and `## Units`, a Pin Set type, the analyzer's set API, `SetRefusal`. Changed: the manual layer reads names instead of parsing ranges; `LinkAt`, `ManualLink`, `BoardTarget`, `BoardClick`, `RouteLink`, `ToolClick`, `WorksWith` carry or read a set; the 72 Datasheets and 6 lines of the Machine manuals.

## Files

| File | Change |
|---|---|
| `src/netlist/parser.hpp` | `PinSet` beside `PinRef` |
| `src/parts/catalogue.hpp` | `NamedPins`, `ChipNames`, `ChipNamesByPart` in place of `PinGroups`, `PinGroupsByPart` |
| `src/manual/manual.hpp`, `.cpp` | `DatasheetNames`, `BulletNames`, `NameOnChip`, `LinkContext`; `ManualLink::set`; `PinBullet` and the checks take the names; the new check rules; `ExpandRange`, `BulletPins`, `DatasheetGroups`, `ChipPinLink`'s range removed; `LoadManuals` reads the sheets before the manuals |
| `src/session/analyzer_setup.hpp`, `.cpp` | `setNames`, `pinGroupOf`, `clip(PinSet)`, `clipped`, `unclip(PinSet)`, `unclip(AnalyzerRow)`; `clipGroup`, `unclipGroup`, `clip(ref, pin)`, `unclip(channel)` removed from the public API |
| `src/view/board_scene.hpp`, `.cpp` | `BoardTarget`: `pads` and `group` (no `pad`), `pin()`, `Part()`, `Pin()`; `boundsOf` on `pin()` |
| `src/view/focus.hpp`, `.cpp` | `LinkAction::MeasureAndFrame`; `RouteLink` on any set; `SetRefusal` |
| `src/view/pin_marks.hpp`, `.cpp` | `WorksWith(units, names, kinds, pin)`; `Section()` removed |
| `src/ui/board_view.hpp`, `.cpp` | `BoardClick::set`; `route` fills it; `setNames` for the hover's Units; `target.pad` → `pin()` |
| `src/ui/manual_view.hpp`, `.cpp` | `FlowSpans`, `ManualView::draw`, `DrawSpans`, `DrawTable` take a `LinkContext`; a link's set → `BoardTarget` |
| `src/ui/chip_panel.hpp`, `.cpp` | `Units` drawn after `Groups`; `WorksWith` and `PinBullet` on the names; `BoardTarget::Pin` |
| `src/ui/manual_window.cpp`, `contents_page.cpp` | `LinkContext`; `BoardTarget::Part` |
| `src/ui/tool_click.cpp` | the clicked set (`PinsClicked`), Shift widening, `SetRefusal`, the analyzer's toggle |
| `src/ui/analyzer_window.cpp` | the × calls `unclip(row)` |
| `src/ui/bench_setup.cpp` | `--clip`, `--group` on `clip(PinSet)` and `pinGroupOf` |
| `src/ui/loaded.cpp`, `main.cpp` | `setNames` on the analyzer and the Board view; `main.cpp`'s pin `Tooltip` on `PinBullet` with the names (phase 1) |
| `datasheets/*.md` (72) | `Groups` rewritten, `## Units` added, `Pins` and prose ranges replaced |
| `machines/045-knob-meter/manuals/service.md` | its 6 pin ranges as groups' names |
| `tests/manual/manual_test.cpp`, `tests/machines/manuals_test.cpp`, `tests/view/pin_marks_test.cpp`, `tests/view/focus_test.cpp`, `tests/view/board_scene_test.cpp`, `tests/session/session_test.cpp` | below |
| `docs/GLOSSARY.md`, `docs/NAMING.md`, `docs/STYLE.md`, `docs/recipes/ADD_PART.md`, `docs/ARCHITECTURE.md`, `AGENTS.md` | §7 |

## 1. The sheets' notation (§1)

```markdown
## Pins
- `A0-A15`: address; `A0` is the lowest bit          (a group's name)
- `1A-1B`, `2A-2B`, `3A-3B`, `4A-4B`: inputs; gate n uses nA and nB
- `QB`, `QC`, `QD`: outputs of the ÷5 counter, `QB` lowest
- `VCC`: +5 V

## Groups
- `A0-A15` = `A0` `A1` `A2` … `A15`: address; `A0` is the lowest bit   (abbreviated here: the sheet writes all sixteen)
- `PB0-PB5,PB7` = `PB0` `PB1` `PB2` `PB3` `PB4` `PB5` `PB7`: port B

## Units
- port A = `PA0-PA7` `CA1` `CA2` `IRQA_N`
- gate 2 = `2A` `2B` `2C` `2D` `2Y`
```

`None.` for a chip with no group or no Unit. The sections in order: `Function`, `Pins`, `Groups`, `Units` (`CheckShape`'s rule list gains `{"Units"}`).

- A Pin Group: a code span (its name), text that trims to `=`, two code spans or more (pins) with only spaces between, then optionally text from `:` on (what the value is).
- A Unit: text (its name, trimmed, before ` = `), then code spans (pins, or groups' names standing for their pins) with only spaces between, then optionally `:` and words.
- A `Pins` bullet's names: its code spans before the first `:` (pins or groups' names; commas between as today).
- A prose range that is a group becomes its name (`` `QA`–`QD` `` → `` `QA-QD` ``); one that is not, its ends in words (`` `A0` to `A5` ``). A span of two names becomes a group's name or two spans (`` `RS1 RS0` `` → `` `RS0-RS1` ``, `` `A1 A0` `` → `` `A1` and `A0` ``, the sentence reworded by hand).

## 2. The manual layer (§2)

### `src/netlist/parser.hpp`

```cpp
// One chip's pins named together (P8m): one pin, or a Pin Group by its Datasheet's name. What a
// click hands a tool, from the Board, a page or a manual.
struct PinSet {
    std::string reference;
    // Pin numbers ("7"), bit 0 first: what NameOnChip, pinGroupOf and PinsClicked give. A set
    // written by hand (a flag, a test) may name pins as a PinRef does ("SYNC"): clip and clipped
    // resolve each by PadLeadOf, so a name and its number are the same pin.
    std::vector<std::string> pins;
    std::string name;               // the Pin Group's ("A0-A15"); "" for one pin
    bool operator==(const PinSet&) const = default;
};
```

### `src/parts/catalogue.hpp`

```cpp
// Pins a chip's Datasheet names together (P8m).
struct NamedPins {
    std::string name;               // a Pin Group's "A0-A15", a Unit's "gate 2"
    std::vector<std::string> pins;  // pin names; a Pin Group's bit 0 first
};
struct ChipNames {
    std::vector<NamedPins> groups;  // Pin Groups: one value each, disjoint
    std::vector<NamedPins> units;   // Units: pins working together, may share pins
};
using ChipNamesByPart = std::map<std::string, ChipNames, std::less<>>;
```

`PinGroups` and `PinGroupsByPart` go (their users: `AnalyzerSetup`, `Manuals`).

### `src/manual/manual.hpp`

```cpp
struct Manuals {
    …
    ChipNamesByPart names;  // P8m: each loaded Datasheet's Groups and Units, by Part name
};

// A `Pins` bullet's names (P8m): its code spans before the first ':'.
std::vector<std::string> BulletNames(const Block& bullet);
// A Datasheet's Groups and Units (P8m), a Unit's group names replaced by their pins; empty for
// `None.`, a missing section or a bullet not in the notation (CheckDatasheet reports those).
ChipNames DatasheetNames(const Markdown& datasheet);
// The Pins bullet naming `pin`, itself or by a group's name; nullptr if none.
const Block* PinBullet(const Markdown& datasheet, const ChipNames& names, std::string_view pin);

// What `name` stands for on chip `reference` (P8m): its pin of that name, else its Pin Group of
// that name; looked up, never parsed. nullopt: neither, or no such chip.
std::optional<PinSet> NameOnChip(const LoadedCircuit& design, const ChipNamesByPart& names,
                                 std::string_view reference, std::string_view name);

// What a page's links are read against (P8m: the Datasheets' names beside the design).
struct LinkContext {
    const LoadedCircuit& design;
    const ChipNamesByPart& names;
    LinkScope scope;
    std::string_view chip = {};  // the Chip scope's reference
};

struct ManualLink {
    std::vector<std::string> references;  // one part, or a run's parts in netlist order
    std::optional<PinSet> set;            // a pin or a Pin Group (P8m); references {its chip}
    std::optional<std::string> net;       // a Net link: no references
    std::size_t spansUsed = 1;            // a run: 3 (`U1`, "–", `U5`)
    std::size_t pinChars = 0;  // leading chars of spans[i + 1] that are " pin N"; rest is text
};
std::optional<ManualLink> LinkAt(std::span<const Span> spans, std::size_t i,
                                 const LinkContext& context);

std::vector<Diagnostic> CheckUserManual(const Markdown&, std::string_view file,
                                        const LoadedCircuit&, const ChipNamesByPart&);
std::vector<Diagnostic> CheckServiceManual(… the same);
```

`CheckDatasheet(doc, file, part)` keeps its signature: it reads the sheet's own names. A Part whose `PartPinNames` is empty (`R`, `C`: no Component) has its names unchecked, as today's coverage is: only the shape, the title and the notation of `Groups` and `Units` (`None.` on both).

- `LinkAt`, Chip scope: `NameOnChip(design, names, chip, span)`; one span, never three. Machine scope: a part with " pin N" gives the set of that one pin; `REF.NAME` gives `NameOnChip(REF, NAME)`; runs and Nets as today. `LooksLikePinName` also accepts `-` and `,` (a group's name after the dot).
- `NameOnChip`: the pin by `PinNumber`; else the chip's Part's `ChipNames::groups` entry of that name, each member's number by `PinNumber` (a member the Part lacks: no set, the check reports it).
- `CheckSpans` (Machine manuals): `REF.NAME` "has no pin or group NAME"; a `REF.X`, a dash, a `REF.Y` both naming pins of one part: "a range: name its group". The range test is one helper, `RangeAt(spans, i, resolve)`, shared with the sheet check.
- `CheckDatasheet`, beyond today's title and shape:
  - `Groups`: bullets or `None.`; a bullet not in the notation ("Groups: `NAME` = `P` `Q`…"); its name a pin's ("Groups: A is a pin") or given twice; a member no pin; fewer than two; a pin in two Pin Groups.
  - `Units`: bullets or `None.`; a bullet not in the notation; its name twice; a member neither pin nor group; fewer than two pins.
  - `Pins`: each bullet name a pin or a group ("Pins: X names nothing"); every pin covered, a group's name covering its pins.
  - Every block and table cell: `RangeAt` ("a range `X`–`Y`: name its group or write the pins out"); a code span of several words each naming something ("`RS1 RS0`: one name a span").
- `LoadManuals`: the Datasheets first (`names` filled), then the user and service manuals checked against them.
- Removed: `ExpandRange`, `BulletPins`, `DatasheetGroups`, `ChipPinLink`'s three-span range, `ManualLink::pin` and `pins`.

### Tests (`tests/manual/manual_test.cpp`, `[manual]`)

`manual: bullet names` (was `bullet pins and ranges`), `manual: pin bullet` (a pin by a group's name), `manual: Groups parsed`, `manual: Units parsed` (a group's name expanded, `None.`), `manual: Groups checked`, `manual: Units checked`, `manual: Pins name pins or groups`, `manual: no range, one name a span`, `manual: chip pins` (a pin, a group, nothing), `manual: runs and pins by name` (`U2.ENT`, and a group by name), `manual: run and pin name checks` (a group by name passes, a range of pins fails). `manual: ranges` removed. The counter's 74LS161 sheet in the test strings is written in the new notation.

Existing cases rewritten for the notation and the new `ManualLink`: `manual: chip pins` and `manual: a sheet never links a reference` (a `D0`–`D7` range becomes the group `D0-D7`, its eight pins), `manual: links` (`link->set` for `link->pin`), `manual: checks` and `manual: Groups checked` (their sheet strings; in phase 3 they gain `## Units` and the expected "sections must be: Function, Pins, Groups, Units").

`tests/machines/manuals_test.cpp`: `manuals: every catalogue Part has a Datasheet` also checks every Pin Group has at most `kChannels` pins; `manuals: every Machine's manuals pass their checks` passes the names to `CheckUserManual` and `CheckServiceManual`. No separate every-link case: a link is `NameOnChip`'s answer by construction, and what could leave a click silent (a range, two names in a span, a bullet name naming nothing) is the sheet check's.

## 3. The Pin Set from the click (§2, §3, §6)

### `src/view/board_scene.hpp`

```cpp
struct BoardTarget {
    std::vector<std::size_t> components;  // one part, or a run's parts; empty for a Net
    std::vector<std::size_t> pads;        // with one part: a pin, or a Pin Group's in bit order
    std::optional<NetId> net;
    std::string group;                    // the Pin Group's name (P8m); "" for a pin
    std::optional<std::size_t> pin() const;  // the one pad, when there is exactly one
    static BoardTarget Part(std::size_t component);
    static BoardTarget Pin(std::size_t component, std::size_t pad);
};
```

Every `BoardTarget{{k}, pad, std::nullopt, {}}` becomes `Pin(k, pad)` or `Part(k)` (also in `tests/view/board_scene_test.cpp`'s `board scene: what a target frames`); every `target.pad` is `pin()` (the Board's flash and rings, the outside hover's Net, the meter's held link, `focus`'s margin). A set of several rings its pads and lights no Net, as a range did. `boundsOf` boxes a target's pads when it has any (a pin as today, a set of several its pads' box, each with `padMargin`), else the components' courtyards: a group's link frames its pins, not the chip (a case added to `what a target frames`).

### `src/ui/board_view.hpp`

```cpp
struct BoardClick {
    …
    // A link's pins (P8m): its pin or Pin Group as a set; nullopt for a click on the Board,
    // whose pin is the pick's pad.
    std::optional<PinSet> set = {};
};
```

`route()`'s Measure: `click_` picks the first pad as today and carries the set (reference and pad numbers from the Board, `group`). `MeasureAndFrame`: the same, then `focus(target)`.

### `src/view/focus.hpp`

```cpp
enum class LinkAction : std::uint8_t { Measure, MeasureAndFrame, Frame, FrameAndSelect };
// A link to one part's pads (no Net) under a measuring owner is measured; several pads under an
// owner that takes one pin (SetRefusal) also framed. Ctrl or Cmd, a second click, anything else:
// as before.
LinkAction RouteLink(Owner owner, const BoardTarget& target, bool frame, bool secondClick);
// Why `owner` refuses a set of `pins` pins (P8m): "Probe: one pin at a time", "Meter: …",
// "Hook: …"; nullopt when it takes them (the analyzer, or one pin).
std::optional<std::string> SetRefusal(Owner owner, std::size_t pins);
```

### `src/ui/tool_click.cpp`

- `PinsClicked(click, board)`: `click.set`, else the pick's pad as a set of one (its reference and number); nullopt off a pad.
- Probe, Scope, Meter: a set with `SetRefusal` refuses with it before anything else.
- Analyzer: the set, Shift widening a set of one to `analyzer().pinGroupOf(reference, pin)`; then `clipped(set)` ? `unclip(set)` : `clip(set)` (its error refused as `Clip: …`). The four-way branch goes.

### `src/ui/manual_view.cpp`

`DrawSpans` builds the `BoardTarget` from `link->set`: its pads by `padIndex`, `group = set->name`. `FlowSpans`, `ManualView::draw`, `DrawTable` take `const LinkContext&` instead of `design, scope, chip`; their callers (`chip_panel.cpp`, `manual_window.cpp`) build it from `Manuals::names`.

### Tests (`tests/view/focus_test.cpp`, `[view]`)

`focus: a link's set to every owner`: for each Owner, a pin, a set of three pads, a part, a Net, with and without `frame` and `secondClick`: what `RouteLink` returns, and `SetRefusal` non-empty exactly for the probe, meter and scope given several. No owner gets a set and does nothing: a measuring owner is either the analyzer (takes it) or refuses it.

## 4. The analyzer on a set (§2, §4)

### `src/session/analyzer_setup.hpp`

```cpp
struct ClipResult {                    // was ClipGroupResult
    std::size_t first;                 // a Channel of the set's first pin
    std::optional<std::size_t> group;  // its Channel Group; nullopt for one pin
};

// The Datasheets' names of the Machine's Parts (P8m), by Part name; no Pin Groups until set.
void setNames(ChipNamesByPart names);
// The Pin Group holding the pin, named as its Datasheet names it; the pin alone (name "") when in
// none or on a passive Part. nullopt: no Machine, or no such pin.
std::optional<PinSet> pinGroupOf(std::string_view reference, std::string_view pin) const;
// The set's pins each to the lowest free Channel, in order; several: one Channel Group named
// "REF name", those clipped already moved into it. Errors (reason text): no Machine or an unknown
// pin, not enough free Channels.
std::expected<ClipResult, std::string> clip(const PinSet& set);
// Clipped as the set names it: its one pin clipped; several: one Channel Group of exactly them.
bool clipped(const PinSet& set) const;
void unclip(const PinSet& set);       // each of its pins that is clipped
void unclip(const AnalyzerRow& row);  // the window's ×: a loose Clip, or a group's members
```

`clip(set)` is today's `clipGroup` body from its member list on (one pin: today's `clip`, an already clipped pin returning its Channel). `pinGroupOf` takes a pin by number or name (`"9"`, `"A3"`, by `PadLeadOf`), gives numbers, and is today's `pinGroupOf` hit turned into a set; the private hit (for `group()`'s bit order) is renamed `groupHit`. `unclip(set)` unclips each member's Channel (`leaveGroup` as today); `unclip(row)` is today's `unclipGroup` for a group row, today's `unclip(channel)` for a loose one. `rows()`, `group()`, `ungroup()`, the triggers: unchanged.

### `src/ui/bench_setup.cpp`

`--clip REF.PIN` → `clip({ref, {pin}, ""})`; `--group REF.PIN` → `pinGroupOf(ref, pin)`, nullopt (no Machine, unknown pin) giving today's "bad group 'X'" error, else `clip(*set)`, its error appended as today.

### Tests (`tests/session/session_test.cpp`, `[session]`)

A test-local `Pin(ref, pin)` set and `Clip(session, ref, pin)` (the first Channel or nullopt) keep the 65 single-pin calls short. `session: clip a group` and the group cases on `clip(*pinGroupOf(…))`, their plates from the sheets (`U6 2A-2D`, `U1 A0-A15`). New: `session: a set clipped twice is unclipped` (a pin; a group; a group whose pins are clipped loose is grouped, not unclipped), `session: Shift on a clipped group's pin` (the Pin Group unclipped whole; on a hand group's pin, the Pin Group clipped). `session: no group without Datasheets` on `pinGroupOf` giving the pin alone. The slow `session: … with every instrument` cases on `--group`'s path.

## 5. Units on the hover (§5)

### `src/view/pin_marks.hpp`

```cpp
// The pins, as indices into `names` (a Part's pin names in pad order, `kinds` beside them), that
// pin `pin` works with, itself included, ascending (P8j; P8m: by its Datasheet's `units`). A pin
// in Units: every pin of those Units and the shared pins (in no Unit); a shared pin: every Unit's
// pins and itself. Power and NC pins (by kind), pins without a kind, a Part with no Units:
// nothing (empty: the caller lights the pin alone).
std::vector<std::size_t> WorksWith(std::span<const NamedPins> units,
                                   std::span<const std::string> names,
                                   std::span<const std::optional<PinKind>> kinds, std::size_t pin);
```

`Section()` and the leading-digit rule go. A Unit's member that is power or NC by kind is skipped as today.

### Callers

- `chip_panel.cpp`: `manuals.names` by `scene.partName(component)`; `PinBullet` with the same names.
- `board_view.cpp` `DrawPinNames`: `BoardView::setNames(ChipNamesByPart)` (a copy, set in `main.cpp` from the loaded manuals beside the analyzer's), looked up by part name.

### The chip's page

`ChipPanel` gains a `units_` `ManualView`; the loop draws `Function`, `Pins`, `Groups`, `Units`.

### Tests (`tests/view/pin_marks_test.cpp`, `[view]`)

`PinsOf(part)` also reads `datasheets/<part>.md`'s Units (`DatasheetNames`, the test links the manual library). `pin marks: gates`, `pin marks: shared pins` unchanged in what they expect; `pin marks: no sections` → `pin marks: no units` (74LS161, a resistor, a button); new `pin marks: units at the end` (74LS365 `A3` → `A3 Y3 G1_N G2_N`; 2518 `IN3`), `pin marks: a pin in several units` (MC3446 `ENABC_N` → channels A–C; `DA` → `DA RA BUSA ENABC_N`; `END_N` → channel D), `pin marks: two counters` (74LS90 `QA` → `CKA QA` and the four resets, not `QB`).

## 6. The sheets (§1, the first fill)

A script in the scratchpad, run once, not kept:

1. `Groups`: each bullet's pins (today's `BulletPins`, ranges expanded as `ExpandRange` does) written `` `FIRST-LAST` = `P` `Q`…: words ``; the 6530's named `PB0-PB5,PB7`.
2. `Pins` heads (the user's "reworded by group"): the head's pins expanded; every group whose pins all lie in the head is written by its name, at its first pin's place; the pins left written out. The 74LS08's `` `1A`–`4A`, `1B`–`4B` `` holds four whole groups: `` `1A-1B`, `2A-2B`, `3A-3B`, `4A-4B` ``; the 74LS90's `` `QB`–`QD` `` none: `` `QB`, `QC`, `QD` ``.
3. Prose ranges: equal to a group → its name; else `` `X` to `Y` ``.
4. `Units`: on a chip where the leading-digit rule finds units, one bullet a unit, its members in pin order (a whole group among them by its name, as in step 2: `` gate 2 = `2A-2D` `2Y` ``), named by the chip's kind (`gate`, `buffer`, `flip-flop`, `bit`, `half`, `multiplexer`, `decoder`), shared pins in none; every other chip `None.`.
5. A one-off comparison: for every pin of the 22 chips, `WorksWith` on the written Units equals the old rule's answer.

Then by hand: the spec's cases (74LS365, MC3446, 74LS90, 74LS93, 74177, 2518, 6520, 6522, 6530), the two-name spans, each sheet's diff read whole.

## 7. Docs

- GLOSSARY: Section → **Unit** (pins working together, declared in the sheet's `Units`; hovering lights them); **Pin Group** (declared with a name, its pins written out); **Pin Set** (new: one chip's pin or Pin Group, what a click hands a tool); **Channel Group** (named `REF name` from the sheet).
- ADD_PART.md's datasheet row: the notation of `Pins`, `Groups` and `Units`, no ranges, a group's name `FIRST-LAST`, what the check rejects; `ExpandRange` gone. Its pin-names step: Units, not names, say what works together.
- NAMING.md: a name says nothing about groups or units.
- STYLE.md: the manual link forms gain `` `U10.1Q-4Q` `` (a group by name); several pins are a group's name or written out, never a range of pin links.
- AGENTS.md's Shared helpers: `ExpandRange`'s line replaced by `NameOnChip`, `DatasheetNames` and `PinSet` (what a name on a chip stands for; a sheet's Groups and Units; the clicked set).
- ARCHITECTURE: the P8m row done; the Machine docs that show a renamed group (`PB0-PB7`). The README's one `--group` (`U1.A0,U1.D0`) keeps its names: nothing to regenerate.

## Checks

- Phase 1 (sheets, manual layer, the analyzer's names: shared code): the full release suite; debug `-R "^(manual: |session: (clip|group|unclip|hand|no group))"`; the web preset built.
- Phase 2 (the Pin Set and the analyzer): release `-R "manual|session|focus|board scene"`, debug `-R "^(focus|board scene|session): (clip|group|unclip|hand|no group|a set|Shift|a link|what a target)"`; the web preset built.
- Phase 3 (Units): release `-R "manual|pin marks"`, debug `-R "^(manual|pin marks): "`; the web preset built.
- Phase 4: screenshots viewed (the 74LS20's and MC3446's pages, the analyzer after a group's link, the 6530's port B row, an `ENABC_N` hover on the BW-2001 Board), the full release suite.
