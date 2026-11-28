# P8n — Value and unit on the hover — Design

How [HOVER_MARKS.md](HOVER_MARKS.md) is built. Plan: [HOVER_MARKS_PLAN.md](HOVER_MARKS_PLAN.md). The page only: the Board, the analyzer and the Datasheets are untouched.

## Files

| File | Change |
|---|---|
| `src/view/pin_marks.hpp`, `.cpp` | `GroupOfPin` beside `WorksWith` |
| `src/ui/chip_panel.cpp` | the rows' tint from `GroupOfPin`, `lit` from `WorksWith`; `DrawPinSymbol` draws a lit symbol in reverse video |
| `tests/view/pin_marks_test.cpp` | `pin marks: a pin's Pin Group` |
| `docs/GLOSSARY.md` | Pin Group, Unit, Pin Mark: how the hover shows them |

## `src/view/pin_marks.hpp`

```cpp
// The pins, as indices into `names`, of the Pin Group (P8m: the Datasheet's `groups`) holding
// pin `pin`, in bit order; empty when it is in none (P8n: the rows a hover tints).
std::vector<std::size_t> GroupOfPin(std::span<const NamedPins> groups,
                                    std::span<const std::string> names, std::size_t pin);
```

## `src/ui/chip_panel.cpp`

`Group` holds `unit` (WorksWith's pads), `value` (GroupOfPin's) and the hovered pad. `Row` sets `tint` to `kHoveredTint` for the hovered pad, `kGroupTint` for a pad in `value`, and `lit` for a pad in `unit`. `DrawPinSymbol(…, bool lit)`: a lit symbol draws a `kSymbol` disc of radius `kStub / 2` centred on the stub, then its arrowheads (both ways: 8 px either side of the centre) in paper; a hollow head filled `kSymbol`, outlined in paper; the active-low bubble and the clock's pulse as before, the pulse over a paper outline where it crosses the disc's edge.

## Checks

Release `-R "pin marks|manual"`, debug `-R "^pin marks: "`, the web preset built, the three shots viewed, the full release suite.
