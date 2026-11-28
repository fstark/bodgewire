#include "view/pin_marks.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "../paths.hpp"
#include "manual/manual.hpp"
#include "parts/catalogue.hpp"
#include "sim/circuit.hpp"
#include "sim/component.hpp"
#include "text/text.hpp"

using namespace bw;

namespace {

// A Part's pin names and kinds in pin order, from a sample built as PartPinNames builds it.
struct Pins {
    std::vector<std::string> names;
    std::vector<std::optional<PinKind>> kinds;
    std::vector<NamedPins> units, groups;  // its Datasheet's (P8m)

    std::size_t at(std::string_view name) const {
        const auto it = std::ranges::find(names, name);
        REQUIRE(it != names.end());
        return static_cast<std::size_t>(it - names.begin());
    }
    // The names of the Pin Group holding `name`, in bit order (P8n).
    std::vector<std::string> value(std::string_view name) const {
        std::vector<std::string> out;
        for (const std::size_t i : GroupOfPin(groups, names, at(name))) {
            out.push_back(names[i]);
        }
        return out;
    }
    // The names of what `name` works with, sorted.
    std::vector<std::string> with(std::string_view name) const {
        std::vector<std::string> out;
        for (const std::size_t i : WorksWith(units, names, kinds, at(name))) {
            out.push_back(names[i]);
        }
        std::ranges::sort(out);
        return out;
    }
};

Pins PinsOf(std::string_view part) {
    const PartInfo* info = FindPart(part);
    REQUIRE(info != nullptr);
    Circuit circuit;
    const auto component = info->create(circuit, "X", info->sample);
    REQUIRE(component.has_value());
    Pins pins;
    for (const PinSpec& spec : (*component)->pins()) {
        pins.names.push_back(spec.name);
        pins.kinds.emplace_back(spec.kind);
    }
    const auto sheet = ReadTextFile(test::RootDir() / "datasheets" / (std::string(part) + ".md"));
    REQUIRE(sheet.has_value());
    const ChipNames names = DatasheetNames(ParseMarkdown(*sheet));
    pins.units = names.units;
    pins.groups = names.groups;
    return pins;
}

std::vector<std::string> Sorted(std::vector<std::string> names) {
    std::ranges::sort(names);
    return names;
}

}  // namespace

TEST_CASE("pin marks: looks", "[view]") {
    CHECK(LookOf("A", PinKind::Input, true).mark == PinMark::In);
    CHECK(LookOf("Y", PinKind::Output, true).mark == PinMark::Out);
    CHECK(LookOf("Y", PinKind::OpenCollector, true).mark == PinMark::OpenCollector);
    CHECK(LookOf("D0", PinKind::Bidirectional, true).mark == PinMark::Both);
    CHECK(LookOf("PA0", PinKind::PullUp, true).mark == PinMark::Both);  // a port
    CHECK(LookOf("VCC", PinKind::Power, true).mark == PinMark::Power);
    CHECK(LookOf("NC1", PinKind::NoConnect, true).mark == PinMark::NoConnect);
    CHECK(LookOf("1", std::nullopt, false).mark == PinMark::Passive);  // a resistor
    // Not a chip: a switch's pins are Outputs, a connector's Inputs; both drawn plain.
    CHECK(LookOf("1", PinKind::Output, false).mark == PinMark::Passive);
    CHECK(LookOf("DATA", PinKind::Input, false).mark == PinMark::Passive);
    CHECK(LookOf("GND", PinKind::Input, false).mark == PinMark::Power);
    CHECK(LookOf("GND4", PinKind::Input, false).mark == PinMark::Power);

    CHECK(LookOf("CLR_N", PinKind::Input, true).activeLow);
    CHECK_FALSE(LookOf("CLK", PinKind::Input, true).activeLow);
    for (const char* clock : {"CLK", "CLK1", "1CLK", "CKA", "CKB", "PHI", "PHI0", "PHI2"}) {
        INFO(clock);
        CHECK(LookOf(clock, PinKind::Input, true).clock);
    }
    for (const char* other : {"CA1", "CB1", "LE", "OUT", "PHIX", "PHI12", "CLKX", "CK"}) {
        INFO(other);
        CHECK_FALSE(LookOf(other, PinKind::Input, true).clock);
    }
}

TEST_CASE("pin marks: gates", "[view]") {
    const Pins pins = PinsOf("74LS00");
    CHECK(pins.with("1Y") == Sorted({"1A", "1B", "1Y"}));
    CHECK(pins.with("3A") == Sorted({"3A", "3B", "3Y"}));
    CHECK(pins.with("VCC").empty());
    CHECK(pins.with("GND").empty());
}

TEST_CASE("pin marks: shared pins", "[view]") {
    const Pins ls273 = PinsOf("74LS273");
    CHECK(ls273.with("3Q") == Sorted({"3D", "3Q", "CLK", "CLR_N"}));
    std::vector<std::string> sections;
    for (int n = 1; n <= 8; ++n) {
        sections.push_back(std::to_string(n) + "D");
        sections.push_back(std::to_string(n) + "Q");
    }
    std::vector<std::string> clock = sections;
    clock.push_back("CLK");
    CHECK(ls273.with("CLK") == Sorted(clock));

    CHECK(PinsOf("74LS157").with("2Y") == Sorted({"2A", "2B", "2Y", "S", "G_N"}));
    CHECK(PinsOf("74LS74").with("1Q") == Sorted({"1D", "1CLK", "1PRE_N", "1CLR_N", "1Q", "1Q_N"}));
    CHECK(PinsOf("74LS244").with("1Y2") ==
          Sorted({"1A1", "1A2", "1A3", "1A4", "1Y1", "1Y2", "1Y3", "1Y4", "1OE_N"}));
    const Pins ls20 = PinsOf("74LS20");
    CHECK(ls20.with("NC3").empty());
    const auto y = ls20.with("1Y");
    CHECK(std::ranges::find(y, "NC3") == y.end());  // NC is no shared pin
}

TEST_CASE("pin marks: no units", "[view]") {
    const Pins ls161 = PinsOf("74LS161");  // Units: None.
    CHECK(ls161.with("QA").empty());
    CHECK(ls161.with("CLK").empty());
    const std::vector<std::string> resistor{"1", "2"};
    const std::vector<std::optional<PinKind>> none(2);
    CHECK(WorksWith({}, resistor, none, 0).empty());
    const std::vector<std::optional<PinKind>> button{PinKind::Output, PinKind::Output};
    CHECK(WorksWith({}, resistor, button, 0).empty());
}

TEST_CASE("pin marks: units at the end", "[view]") {
    // P8m: units the leading digit did not tell (`A3 Y3`), read from the sheet.
    const Pins ls365 = PinsOf("74LS365");
    CHECK(ls365.with("A3") == Sorted({"A3", "Y3", "G1_N", "G2_N"}));
    CHECK(ls365.with("G1_N").size() == 13);  // a shared pin: every buffer's, and itself
    CHECK(PinsOf("2518").with("IN3") == Sorted({"IN3", "OUT3", "REC", "CLK"}));
}

TEST_CASE("pin marks: a pin in several units", "[view]") {
    const Pins mc3446 = PinsOf("MC3446");
    CHECK(mc3446.with("DA") == Sorted({"DA", "BUSA", "RA", "ENABC_N"}));
    CHECK(mc3446.with("ENABC_N") ==
          Sorted({"DA", "BUSA", "RA", "DB", "BUSB", "RB", "DC", "BUSC", "RC", "ENABC_N"}));
    CHECK(mc3446.with("END_N") == Sorted({"DD", "BUSD", "RD", "END_N"}));
}

TEST_CASE("pin marks: two counters", "[view]") {
    const Pins ls90 = PinsOf("74LS90");
    CHECK(ls90.with("QA") == Sorted({"CKA", "QA", "R01", "R02", "R91", "R92"}));
    CHECK(ls90.with("QC") == Sorted({"CKB", "QB", "QC", "QD", "R01", "R02", "R91", "R92"}));
}

TEST_CASE("pin marks: a pin's Pin Group", "[view]") {
    // P8n: the rows a hover tints, the value the pin is part of.
    const Pins ls20 = PinsOf("74LS20");
    CHECK(ls20.value("2D") == std::vector<std::string>{"2A", "2B", "2C", "2D"});
    CHECK(ls20.value("2Y") == std::vector<std::string>{"1Y", "2Y"});
    CHECK(ls20.value("VCC").empty());
    CHECK(PinsOf("74LS157").value("2A") == std::vector<std::string>{"1A", "2A", "3A", "4A"});
    CHECK(PinsOf("74LS157").value("S").empty());  // in no group
    CHECK(PinsOf("74LS161").value("QA") == std::vector<std::string>{"QA", "QB", "QC", "QD"});
    CHECK(GroupOfPin({}, std::vector<std::string>{"1", "2"}, 0).empty());  // a resistor
}
