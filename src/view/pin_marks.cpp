#include "view/pin_marks.hpp"

#include <algorithm>
#include <cassert>

#include "text/text.hpp"

namespace bw {

namespace {

// "CLK", "CLK1", "1CLK", "CKA", "CKB", "PHI", "PHI0"–"PHI9".
bool ClockName(std::string_view name) {
    const auto digits = [](std::string_view s) {
        for (const char c : s) {
            if (!IsDigit(c)) {
                return false;
            }
        }
        return true;
    };
    if (name.ends_with("CLK") || name == "CKA" || name == "CKB") {
        return true;
    }
    if (name.starts_with("CLK")) {
        return digits(name.substr(3));
    }
    if (name.starts_with("PHI")) {
        return name.size() <= 4 && digits(name.substr(3));
    }
    return false;
}

bool Marked(std::optional<PinKind> kind) {
    return kind && *kind != PinKind::Power && *kind != PinKind::NoConnect;
}

}  // namespace

PinLook LookOf(std::string_view name, std::optional<PinKind> kind, bool chip) {
    PinLook look;
    look.activeLow = name.ends_with("_N");
    look.clock = ClockName(name);
    if (!kind) {
        return look;
    }
    if (!chip) {
        const bool power =
            *kind == PinKind::Power || name.starts_with("VCC") || name.starts_with("GND");
        look.mark = power ? PinMark::Power : PinMark::Passive;
        return look;
    }
    switch (*kind) {
    case PinKind::Input:
        look.mark = PinMark::In;
        break;
    case PinKind::Output:
        look.mark = PinMark::Out;
        break;
    case PinKind::OpenCollector:
        look.mark = PinMark::OpenCollector;
        break;
    case PinKind::Bidirectional:
    case PinKind::PullUp:
        look.mark = PinMark::Both;
        break;
    case PinKind::Power:
        look.mark = PinMark::Power;
        break;
    case PinKind::NoConnect:
        look.mark = PinMark::NoConnect;
        break;
    case PinKind::Switched:
    case PinKind::Joined:
        look.mark = PinMark::Passive;
        break;
    }
    return look;
}

std::vector<std::size_t> WorksWith(std::span<const NamedPins> units,
                                   std::span<const std::string> names,
                                   std::span<const std::optional<PinKind>> kinds, std::size_t pin) {
    assert(names.size() == kinds.size());
    if (pin >= names.size() || !Marked(kinds[pin]) || units.empty()) {
        return {};
    }
    const auto in = [](const NamedPins& unit, std::string_view name) {
        return std::ranges::find(unit.pins, name) != unit.pins.end();
    };
    const auto inAny = [&](std::string_view name) {
        return std::ranges::any_of(units, [&](const NamedPins& unit) { return in(unit, name); });
    };
    const std::string& mine = names[pin];
    const bool shared = !inAny(mine);
    std::vector<std::size_t> with;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (!Marked(kinds[i])) {
            continue;
        }
        // A Unit's pin: its Units' pins and the shared ones; a shared pin: every Unit's.
        const bool joined =
            shared ? i == pin || inAny(names[i])
                   : !inAny(names[i]) || std::ranges::any_of(units, [&](const NamedPins& unit) {
                         return in(unit, mine) && in(unit, names[i]);
                     });
        if (joined) {
            with.push_back(i);
        }
    }
    return with;
}

std::vector<std::size_t> GroupOfPin(std::span<const NamedPins> groups,
                                    std::span<const std::string> names, std::size_t pin) {
    std::vector<std::size_t> pins;
    if (pin >= names.size()) {
        return pins;
    }
    for (const NamedPins& group : groups) {
        if (std::ranges::find(group.pins, names[pin]) == group.pins.end()) {
            continue;
        }
        for (const std::string& member : group.pins) {
            if (const auto at = std::ranges::find(names, member); at != names.end()) {
                pins.push_back(static_cast<std::size_t>(at - names.begin()));
            }
        }
        break;  // a pin is in one Pin Group at most
    }
    return pins;
}

}  // namespace bw
