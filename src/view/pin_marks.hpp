#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "parts/catalogue.hpp"
#include "sim/logic.hpp"

namespace bw {

// A pin's symbol on a chip's pinout and beside its name plate on the Board (P8j): one colour for
// every kind, the kind told by the shape.
enum class PinMark : std::uint8_t { In, Out, OpenCollector, Both, Power, NoConnect, Passive };

struct PinLook {
    PinMark mark = PinMark::Passive;
    bool activeLow = false;  // the name ends in _N: a bubble at the body, the name unchanged
    bool clock = false;      // CLK, CLK1, 1CLK, CKA, PHI, PHI2…: a pulse over the line
    bool operator==(const PinLook&) const = default;
};

// A chip's pin (`chip`: its PartKind is Chip) by its kind: Input in, Output out, OpenCollector its
// own, Bidirectional and PullUp (the ports, a bus: ADD_PART.md) both ways, Power, NoConnect; the
// rest Passive. Anything else's pins (a resistor, LED, digit, switch, connector: their kinds say
// how they are simulated, not what they are) are Passive, but power by kind or by a name that
// starts with VCC or GND. `kind` nullopt (a Part without a Component): Passive.
PinLook LookOf(std::string_view name, std::optional<PinKind> kind, bool chip);

// The pins, as indices into `names` (a Part's pin names in pad order, `kinds` beside them), that
// pin `pin` works with, itself included, ascending (P8j; P8m: by its Datasheet's `units`, each a
// list of pin names). A pin in Units works with every pin of those Units and the shared pins (in
// no Unit); a shared pin with every Unit's pins (and itself). Power and NC pins (by kind), pins
// without a kind, a Part with no Units: nothing (empty: the caller lights the pin alone).
std::vector<std::size_t> WorksWith(std::span<const NamedPins> units,
                                   std::span<const std::string> names,
                                   std::span<const std::optional<PinKind>> kinds, std::size_t pin);
// The pins, as indices into `names`, of the Pin Group (P8m: the Datasheet's `groups`) holding pin
// `pin`, in bit order; empty when it is in none (P8n: the rows a hover tints).
std::vector<std::size_t> GroupOfPin(std::span<const NamedPins> groups,
                                    std::span<const std::string> names, std::size_t pin);

}  // namespace bw
