#include "manual/manual.hpp"

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "../paths.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace bw;

namespace {

using Names = std::vector<std::string>;

std::unique_ptr<LoadedCircuit> Counter() {
    auto design = LoadNetlistFile(test::NetlistPath("counter"));
    REQUIRE(design.has_value());
    return std::move(*design);
}

Names BulletNamesOf(std::string_view bullet) {
    const Markdown doc = ParseMarkdown(bullet);
    REQUIRE(doc.blocks.size() == 1);
    return BulletNames(doc.blocks[0]);
}

// The Counter's 74LS161 as its sheet names it (P8m): its data inputs and outputs.
const ChipNamesByPart kCounterNames{
    {"74LS161", {{{"A-D", {"A", "B", "C", "D"}}, {"QA-QD", {"QA", "QB", "QC", "QD"}}}, {}}}};

LinkContext Chip(const LoadedCircuit& design, std::string_view chip,
                 const ChipNamesByPart& names = kCounterNames) {
    return {design, names, LinkScope::Chip, chip};
}
LinkContext Machine(const LoadedCircuit& design, const ChipNamesByPart& names = kCounterNames) {
    return {design, names, LinkScope::Machine};
}

std::vector<std::string> Messages(const std::vector<Diagnostic>& problems) {
    std::vector<std::string> messages;
    for (const Diagnostic& d : problems) {
        CHECK(d.severity == Severity::Warning);
        messages.push_back(std::to_string(d.line) + ": " + d.message);
    }
    return messages;
}

constexpr std::string_view kGoodService = "# Counter \u2014 Service Manual\n"
                                          "## Components\n"
                                          "- `X1` clock: 1 MHz\n"
                                          "- `J1` power\n"
                                          "- `R1` pull-up: holds RESET_N high\n"
                                          "- `R2` LED resistor\n"
                                          "- `U1` counter: bits 0-3\n"
                                          "- `U2` counter: bits 4-7\n"
                                          "- `U3` counter: bits 8-11\n"
                                          "- `U4` counter: bits 12-15\n"
                                          "- `U5` counter: bits 16-19\n"
                                          "- `D1` LED: lit while C19 is low\n";
constexpr std::string_view kServiceTail = "## Test points\nx\n## Troubleshooting\nx\n";

}  // namespace

TEST_CASE("manual: bullet names", "[manual]") {
    CHECK(BulletNamesOf("- `1A-1D`: inputs") == Names{"1A-1D"});
    CHECK(BulletNamesOf("- `CLK`, `CLR_N`: clock and clear") == Names{"CLK", "CLR_N"});
    CHECK(BulletNamesOf("- `VCC`: +5 V, `GND` is not listed here") == Names{"VCC"});
}

TEST_CASE("manual: pin bullet", "[manual]") {
    const Markdown sheet = ParseMarkdown("# 74LS00 \u2014 quad NAND\n"
                                         "## Function\nNAND.\n"
                                         "## Pins\n"
                                         "- `1A-1B`, `2A-2B`, `3A-3B`, `4A-4B`: inputs\n"
                                         "- `1Y`, `2Y`, `3Y`, `4Y`: outputs\n"
                                         "## Groups\n"
                                         "- `1A-1B` = `1A` `1B`\n- `2A-2B` = `2A` `2B`\n"
                                         "- `3A-3B` = `3A` `3B`\n- `4A-4B` = `4A` `4B`\n");
    const ChipNames names = DatasheetNames(sheet);
    const Block* bullet = PinBullet(sheet, names, "3B");  // by its group's name
    REQUIRE(bullet != nullptr);
    CHECK(PlainText(bullet->spans).ends_with(": inputs"));
    CHECK(PinBullet(sheet, names, "2Y") != nullptr);
    CHECK(PinBullet(sheet, names, "VCC") == nullptr);
}

TEST_CASE("manual: role spans", "[manual]") {
    const Markdown service = ParseMarkdown(kGoodService);
    const auto role = ComponentRoleSpans(service, "R1");
    REQUIRE(role.has_value());
    CHECK(PlainText(*role) == "Pull-up: holds RESET_N high");
    const auto power = ComponentRoleSpans(service, "J1");
    REQUIRE(power.has_value());
    CHECK(PlainText(*power) == "Power");
    CHECK_FALSE(ComponentRoleSpans(service, "U9"));
    // Its links stay spans: the Counter's own Service Manual, U5's bullet.
    const auto counter = ParseMarkdown("## Components\n"
                                       "- `U5` counter bits 16\u201319: counts when `U4` "
                                       "carries; `C19` drives `D1`\n");
    const auto u5 = ComponentRoleSpans(counter, "U5");
    REQUIRE(u5.has_value());
    REQUIRE(u5->size() >= 2);
    CHECK((*u5)[0].text == "Counter bits 16\u201319: counts when ");
    CHECK((*u5)[1].style == SpanStyle::Code);
    CHECK((*u5)[1].text == "U4");
}

TEST_CASE("manual: chip pins", "[manual]") {
    const auto design = Counter();
    const Markdown doc = ParseMarkdown("on `CLK`, load `A-D`; `QE`, `U4`, `FFFC`, `A`\u2013`D`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto clk = LinkAt(spans, 1, Chip(*design, "U5"));
    REQUIRE(clk.has_value());
    CHECK(clk->references == Names{"U5"});
    REQUIRE(clk->set.has_value());
    CHECK(*clk->set == PinSet{"U5", {"2"}, ""});
    const auto group = LinkAt(spans, 3, Chip(*design, "U5"));  // a group by its name
    REQUIRE(group.has_value());
    CHECK(group->spansUsed == 1);
    CHECK(*group->set == PinSet{"U5", {"3", "4", "5", "6"}, "A-D"});
    CHECK_FALSE(LinkAt(spans, 5, Chip(*design, "U5")));  // QE: no such pin
    CHECK_FALSE(LinkAt(spans, 7, Chip(*design, "U5")));  // a part: never in a sheet
    CHECK_FALSE(LinkAt(spans, 9, Chip(*design, "U5")));  // a value
    // A range is never read: its ends are two pins.
    CHECK(LinkAt(spans, 11, Chip(*design, "U5"))->set->pins == Names{"3"});
    CHECK_FALSE(LinkAt(spans, 3, Chip(*design, "U5", {})));  // no names: no group
}

TEST_CASE("manual: names on a chip", "[manual]") {
    const auto design = Counter();
    CHECK(NameOnChip(*design, kCounterNames, "U2", "ENT") == PinSet{"U2", {"10"}, ""});
    CHECK(NameOnChip(*design, kCounterNames, "U2", "QA-QD") ==
          PinSet{"U2", {"14", "13", "12", "11"}, "QA-QD"});
    CHECK_FALSE(NameOnChip(*design, kCounterNames, "U2", "Q"));
    CHECK_FALSE(NameOnChip(*design, kCounterNames, "U9", "QA"));
    CHECK_FALSE(NameOnChip(*design, kCounterNames, "R1", "1"));  // a resistor: no pin names
}

TEST_CASE("manual: a sheet never links a reference", "[manual]") {
    auto design = LoadNetlistFile(test::NetlistPath("led_computer"));
    REQUIRE(design.has_value());
    const ChipNamesByPart names{
        {"6502", {{{"D0-D7", {"D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7"}}}, {}}}};
    const Markdown doc = ParseMarkdown("`D0-D7` carry data; `D7` and `U2`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto d7 = LinkAt(spans, 2, Chip(**design, "U1", names));  // the 6502
    REQUIRE(d7.has_value());
    CHECK(d7->references == Names{"U1"});  // its pin D7, not the LED D7
    const auto bus = LinkAt(spans, 0, Chip(**design, "U1", names));
    REQUIRE(bus.has_value());
    CHECK(bus->set->pins.size() == 8);
    CHECK(bus->set->name == "D0-D7");
    CHECK_FALSE(LinkAt(spans, 4, Chip(**design, "U1", names)));
    // The same text in a Machine's manual: D7 is the LED.
    const auto led = LinkAt(spans, 2, Machine(**design, names));
    REQUIRE(led.has_value());
    CHECK(led->references == Names{"D7"});
}

TEST_CASE("manual: links", "[manual]") {
    const auto design = Counter();
    const Markdown doc = ParseMarkdown("check `U1` pin 15 (RCO): a pulse; `QA` and `CLK`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto link = LinkAt(spans, 1, Machine(*design));
    REQUIRE(link.has_value());
    CHECK(link->references == std::vector<std::string>{"U1"});
    CHECK(link->set == PinSet{"U1", {"15"}, ""});
    CHECK(link->pinChars == std::string(" pin 15").size());
    CHECK(spans[2].text.substr(link->pinChars) == " (RCO): a pulse; ");
    CHECK_FALSE(LinkAt(spans, 0, Machine(*design)));
    CHECK_FALSE(LinkAt(spans, 3, Machine(*design)));  // `QA`: a pin name alone
    // `CLK`: a Net in a Machine's manual, plain in a datasheet.
    const auto clk = LinkAt(spans, 5, Machine(*design));
    REQUIRE(clk.has_value());
    CHECK(clk->net == "CLK");
    CHECK(clk->references.empty());
    // In U1's sheet `CLK` is its pin, `U1` no link (a part: never in a sheet).
    const auto pin = LinkAt(spans, 5, Chip(*design, "U1"));
    REQUIRE(pin.has_value());
    CHECK(pin->set->pins == Names{"2"});
    CHECK_FALSE(LinkAt(spans, 1, Chip(*design, "U1")));
}

TEST_CASE("manual: runs and pins by name", "[manual]") {
    const auto design = Counter();
    const Markdown doc =
        ParseMarkdown("`U2`\u2013`U4` count; `U2.ENT` and `U9.ENT`, `R1.X`, `UH1.bin`, `CARRY1`, "
                      "`U3.QA-QD`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto run = LinkAt(spans, 0, Machine(*design));
    REQUIRE(run.has_value());
    CHECK(run->references == std::vector<std::string>{"U2", "U3", "U4"});
    CHECK(run->spansUsed == 3);
    // In a chip's sheet neither the run nor a part is a link.
    CHECK_FALSE(LinkAt(spans, 0, Chip(*design, "U2")));

    const auto ent = LinkAt(spans, 4, Machine(*design));
    REQUIRE(ent.has_value());
    CHECK(ent->references == std::vector<std::string>{"U2"});
    CHECK(ent->set == PinSet{"U2", {"10"}, ""});         // ENT
    CHECK_FALSE(LinkAt(spans, 4, Chip(*design, "U2")));  // a pin by name: a Machine's
    CHECK_FALSE(LinkAt(spans, 6, Machine(*design)));     // U9: no such part
    CHECK_FALSE(LinkAt(spans, 8, Machine(*design)));     // a resistor: no pin names
    const auto net = LinkAt(spans, 12, Machine(*design));
    REQUIRE(net.has_value());
    CHECK(net->net == "CARRY1");
    const auto group = LinkAt(spans, 14, Machine(*design));  // a Pin Group by name (P8m)
    REQUIRE(group.has_value());
    CHECK(group->references == std::vector<std::string>{"U3"});
    CHECK(group->set == PinSet{"U3", {"14", "13", "12", "11"}, "QA-QD"});
}

TEST_CASE("manual: run and pin name checks", "[manual]") {
    const auto design = Counter();
    CHECK(Messages(CheckUserManual(
              ParseMarkdown(
                  "# Counter\n## What it does\n"
                  "`U5`\u2013`U1`; `U1`\u2013`R2`; `CARRY3`\u2013`CARRY1`; `R1`\u2013`CARRY3`\n"
                  "`U2.ENX`, `U9.ENT`, `UH1.bin`, `0.5`, `U2.ENT`, `U2.QA-QD`, `U2.QA-QE`\n"
                  "`U2.QA`\u2013`U2.QD`, `U2.QA` to `U2.QD`, `U2.QA`\u2013`U3.QD`\n"
                  "## How it works\n"),
              "u.md", *design, kCounterNames)) ==
          std::vector<std::string>{"3: bad run U5\u2013U1", "3: bad run U1\u2013R2",
                                   "3: U2 has no pin or group ENX", "3: unknown reference 'U9'",
                                   "3: U2 has no pin or group QA-QE",
                                   "3: a range U2.QA\u2013U2.QD: name its group"});
}

TEST_CASE("manual: optional sections", "[manual]") {
    const auto design = Counter();
    const auto user = [&](std::string_view sections) {
        return Messages(CheckUserManual(ParseMarkdown("# Counter\n" + std::string(sections)),
                                        "u.md", *design, kCounterNames));
    };
    CHECK(user("## What it does\n").front() ==
          "2: sections must be: What it does[, Using it], How it works");
    CHECK(user("## What it does\n## How it works\n").empty());
    CHECK(user("## What it does\n## Using it\n## How it works\n").empty());
    CHECK(user("## What it does\n## How it works\n## Using it\n").front() ==
          "2: sections must be: What it does[, Using it], How it works");
    CHECK(user("## What it does\n## How it works\n## How it works\n").size() == 1);
    CHECK(user("## How it works\n").size() == 1);
    const auto service = [&](std::string_view sections) {
        return Messages(
            CheckServiceManual(ParseMarkdown(std::string(kGoodService) + std::string(sections)),
                               "s.md", *design, kCounterNames));
    };
    CHECK(service(kServiceTail).empty());
    CHECK(service("## Troubleshooting\n").front() ==
          "2: sections must be: Components, Test points, Troubleshooting");
    CHECK(service("## Test points\n").size() == 1);
}

TEST_CASE("manual: part pin names", "[manual]") {
    const Names ls161 = PartPinNames(*FindPart("74LS161"));
    CHECK(ls161.size() == 16);
    CHECK(std::ranges::find(ls161, "CLR_N") != ls161.end());
    CHECK(PartPinNames(*FindPart("OSC")).size() == 14);
    CHECK(PartPinNames(*FindPart("PADDLE")).size() == 4);
    CHECK(PartPinNames(*FindPart("POR")).size() == 8);
    CHECK(PartPinNames(*FindPart("KEYBOARD")).size() == 10);
    const Names riot = PartPinNames(*FindPart("6530"));
    CHECK(riot.size() == 40);
    CHECK(std::ranges::find(riot, "CS1") != riot.end());
    CHECK(PartPinNames(*FindPart("R")).empty());
}

TEST_CASE("manual: one-pin Nets", "[manual]") {
    const auto design = LoadNetlist("part U1 74LS04\nnet A U1.1 U1.4\nnet LONE U1.2\n"
                                    "net VCC U1.14 U1.3\nnet GND U1.7 U1.5\n",
                                    "t.bwn");
    REQUIRE(design.has_value());
    const auto warned = CheckOnePinNets(**design, nullptr, nullptr);
    REQUIRE(warned.size() == 1);
    CHECK(warned[0].message == "net LONE reaches one pin and no manual names it");
    CHECK(warned[0].severity == Severity::Warning);
    const Markdown service = ParseMarkdown("## Test points\n| pin | Net |\n|---|---|\n"
                                           "| `U1.2` | `LONE` |\n");
    CHECK(CheckOnePinNets(**design, nullptr, &service).empty());
    const Markdown user = ParseMarkdown("`LONE` is a test point.\n");
    CHECK(CheckOnePinNets(**design, &user, nullptr).empty());
}

TEST_CASE("manual: checks", "[manual]") {
    const auto design = Counter();
    CHECK(CheckServiceManual(ParseMarkdown(std::string(kGoodService) + std::string(kServiceTail)),
                             "s.md", *design, kCounterNames)
              .empty());
    CHECK(Messages(CheckServiceManual(ParseMarkdown("# S\n## How it works\n## Components\n"),
                                      "s.md", *design, kCounterNames))
              .front() == "2: sections must be: Components, Test points, Troubleshooting");

    std::string service(kGoodService);
    const std::string u5 = "- `U5` counter: bits 16-19\n";
    service.replace(service.find(u5), u5.size(), "- `U3` again\n- `U9` x\n");
    service += "- `U1` pin 17 floats\n";
    service += kServiceTail;
    CHECK(Messages(CheckServiceManual(ParseMarkdown(service), "s.md", *design, kCounterNames)) ==
          std::vector<std::string>{"12: unknown reference 'U9'", "14: U1 has no pin 17",
                                   "11: Components: U3 listed twice",
                                   "14: Components: U1 listed twice", "2: Components: missing U5"});
    CHECK(Messages(CheckServiceManual(
                       ParseMarkdown("# S\n## Components\nx\n" + std::string(kServiceTail)), "s.md",
                       *design, kCounterNames))
              .front() == "3: Components: each bullet starts with a `REF`");

    CHECK(CheckUserManual(
              ParseMarkdown("# Counter\n## What it does\nConnect +5 V to `J1`.\n## How it works\n"),
              "u.md", *design, kCounterNames)
              .empty());
    CHECK(Messages(CheckUserManual(
                       ParseMarkdown("# Counter\n## What it does\nCounts.\n## Connections\n- "
                                     "`J1`: power\n"),
                       "u.md", *design, kCounterNames))
              .front() == "2: sections must be: What it does[, Using it], How it works");
    CHECK(Messages(CheckUserManual(ParseMarkdown("## What it does\nSee `J7`.\n## How it works\n"),
                                   "u.md", *design, kCounterNames)) ==
          std::vector<std::string>{"1: must start with a # title", "2: unknown reference 'J7'"});

    const PartInfo& ls00 = *FindPart("74LS00");
    const std::string sheet = "# 74LS00 \u2014 quad 2-input NAND\n## Function\nNAND.\n## Pins\n"
                              "- `1A`, `2A`, `3A`, `4A`, `1B`, `2B`, `3B`, `4B`: inputs\n- `1Y`, "
                              "`2Y`, `3Y`, `4Y`: outputs\n";
    const std::string groups =
        "## Groups\n- `1A-1B` = `1A` `1B`: inputs of gate 1\n## Units\nNone.\n";
    CHECK(Messages(CheckDatasheet(ParseMarkdown(sheet + groups), "d.md", ls00)) ==
          std::vector<std::string>{"0: Pins: missing GND", "0: Pins: missing VCC"});
    CHECK(CheckDatasheet(ParseMarkdown(sheet + "- `VCC`, `GND`: power\n" + groups), "d.md", ls00)
              .empty());
    CHECK(Messages(CheckDatasheet(ParseMarkdown("# 74LS00X\n## Pins\n## Function\n"), "d.md", ls00))
              .front() == "2: sections must be: Function, Pins, Groups, Units");
}

TEST_CASE("manual: Groups parsed", "[manual]") {
    const Markdown sheet =
        ParseMarkdown("# X\n## Function\nF.\n## Pins\n- `A`: a\n## Groups\n"
                      "- `A0-A3` = `A0` `A1` `A2` `A3`: address, `A0` the lowest\n"
                      "- `1A-1B` = `1A` `1B`\n"
                      "- `PB0-PB1,PB3` = `PB0` `PB1` `PB3`: port B\n"
                      "- `A`\u2013`D`: the old notation, not read\n");
    const ChipNames names = DatasheetNames(sheet);
    REQUIRE(names.groups.size() == 3);
    CHECK(names.groups[0].name == "A0-A3");
    CHECK(names.groups[0].pins == Names{"A0", "A1", "A2", "A3"});
    CHECK(names.groups[1].pins == Names{"1A", "1B"});
    CHECK(names.groups[2].name == "PB0-PB1,PB3");
    CHECK(names.groups[2].pins == Names{"PB0", "PB1", "PB3"});
    CHECK(names.units.empty());
    CHECK(DatasheetNames(ParseMarkdown("# X\n## Groups\nNone.\n")).groups.empty());
    CHECK(DatasheetNames(ParseMarkdown("# X\n## Pins\n- `A`: a\n")).groups.empty());
}

TEST_CASE("manual: Groups checked", "[manual]") {
    const PartInfo& ls00 = *FindPart("74LS00");
    const std::string head = "# 74LS00 \u2014 quad 2-input NAND\n## Function\nNAND.\n## Pins\n"
                             "- `1A`, `2A`, `3A`, `4A`, `1B`, `2B`, `3B`, `4B`: inputs\n"
                             "- `1Y`, `2Y`, `3Y`, `4Y`: outputs\n"
                             "- `VCC`, `GND`: power\n## Groups\n";  // line 8
    const auto check = [&](const std::string& groups) {
        return Messages(
            CheckDatasheet(ParseMarkdown(head + groups + "## Units\nNone.\n"), "d.md", ls00));
    };
    CHECK(check("None.\n").empty());
    CHECK(check("- `1A-1B` = `1A` `1B`\n- `1Y-4Y` = `1Y` `2Y` `3Y` `4Y`: outputs\n").empty());
    CHECK(check("- `1A-1Q` = `1A` `1Q`\n") == std::vector<std::string>{"9: Groups: no pin 1Q"});
    CHECK(check("- `1A-1A` = `1A`\n") == std::vector<std::string>{"9: Groups: a group of one pin"});
    CHECK(check("- `1A-1B` = `1A` `1B`\n- `1B-2B` = `1B` `2B`\n") ==
          std::vector<std::string>{"10: Groups: 1B in two groups"});
    CHECK(check("- `1A` = `1A` `1B`\n") == std::vector<std::string>{"9: Groups: 1A is a pin"});
    CHECK(check("- `G` = `1A` `1B`\n- `G` = `2A` `2B`\n") ==
          std::vector<std::string>{"10: Groups: G twice"});
    CHECK(check("- `1A`, `1B`\n") ==
          std::vector<std::string>{"9: Groups: write `NAME` = `P` `Q`..."});
    CHECK(check("- `G` = `1A`, `1B`\n") ==
          std::vector<std::string>{"9: Groups: write `NAME` = `P` `Q`..."});
    CHECK(check("None.\n- `1A-1B` = `1A` `1B`\n") ==
          std::vector<std::string>{"9: Groups: bullets, or None."});
    const std::string missing = head.substr(0, head.find("## Groups"));
    CHECK(Messages(CheckDatasheet(ParseMarkdown(missing), "d.md", ls00)).front() ==
          "2: sections must be: Function, Pins, Groups, Units");
}

TEST_CASE("manual: Units parsed", "[manual]") {
    const ChipNames names = DatasheetNames(ParseMarkdown(
        "# X\n## Groups\n- `PA0-PA2` = `PA0` `PA1` `PA2`\n## Units\n"
        "- port A = `PA0-PA2` `CA1`\n- gate 2 = `2A` `2Y`: the second\n- `x` = `A`\n"));
    REQUIRE(names.units.size() == 2);  // a code span for a name: not a Unit's notation
    CHECK(names.units[0].name == "port A");
    CHECK(names.units[0].pins == Names{"PA0", "PA1", "PA2", "CA1"});  // the group's pins
    CHECK(names.units[1].name == "gate 2");
    CHECK(names.units[1].pins == Names{"2A", "2Y"});
    CHECK(DatasheetNames(ParseMarkdown("# X\n## Units\nNone.\n")).units.empty());
}

TEST_CASE("manual: Units checked", "[manual]") {
    const PartInfo& ls00 = *FindPart("74LS00");
    const std::string head = "# 74LS00 \u2014 q\n## Function\nN.\n## Pins\n"
                             "- `1A-1B`, `2A`, `3A`, `4A`, `2B`, `3B`, `4B`: inputs\n"
                             "- `1Y`, `2Y`, `3Y`, `4Y`: outputs\n- `VCC`, `GND`: power\n"
                             "## Groups\n- `1A-1B` = `1A` `1B`\n## Units\n";  // line 10
    const auto check = [&](const std::string& units) {
        return Messages(CheckDatasheet(ParseMarkdown(head + units), "d.md", ls00));
    };
    CHECK(check("None.\n").empty());
    CHECK(check("- gate 1 = `1A-1B` `1Y`\n- gate 2 = `2A` `2B` `2Y`\n").empty());
    CHECK(check("- gate 1 = `1A` `1Q`\n") ==
          std::vector<std::string>{"11: Units: 1Q names nothing", "11: Units: a unit of one pin"});
    CHECK(check("- g = `1A` `1Y`\n- g = `2A` `2Y`\n") ==
          std::vector<std::string>{"12: Units: g twice"});
    CHECK(check("- gate 1 = `1A`, `1Y`\n") ==
          std::vector<std::string>{"11: Units: write name = `P` `Q`..."});
    CHECK(check("- `1A` = `1A` `1Y`\n") ==
          std::vector<std::string>{"11: Units: write name = `P` `Q`..."});
}

TEST_CASE("manual: Pins name pins or groups", "[manual]") {
    const PartInfo& ls00 = *FindPart("74LS00");
    const std::string tail = "- `VCC`, `GND`: power\n## Groups\n"
                             "- `1A-1B` = `1A` `1B`\n- `2A-2B` = `2A` `2B`\n"
                             "- `3A-3B` = `3A` `3B`\n- `4A-4B` = `4A` `4B`\n## Units\nNone.\n";
    const auto check = [&](const std::string& pins) {
        return Messages(CheckDatasheet(
            ParseMarkdown("# 74LS00 \u2014 q\n## Function\nN.\n## Pins\n" + pins + tail), "d.md",
            ls00));
    };
    CHECK(check("- `1A-1B`, `2A-2B`, `3A-3B`, `4A-4B`: inputs\n- `1Y`, `2Y`, `3Y`, `4Y`: out\n")
              .empty());
    CHECK(check("- `1A-1B`, `2A-2B`, `3A-3B`, `4A-4B`, `5A`: inputs\n"
                "- `1Y`, `2Y`, `3Y`, `4Y`: out\n") ==
          std::vector<std::string>{"5: Pins: 5A names nothing"});
    CHECK(check("- `1A-1B`, `2A-2B`, `3A-3B`: inputs\n- `1Y`, `2Y`, `3Y`, `4Y`: out\n") ==
          std::vector<std::string>{"0: Pins: missing 4A", "0: Pins: missing 4B"});
}

TEST_CASE("manual: no range, one name a span", "[manual]") {
    const PartInfo& ls00 = *FindPart("74LS00");
    const std::string sheet = "# 74LS00 \u2014 q\n## Function\n";
    const std::string rest = "## Pins\n- `1A`, `2A`, `3A`, `4A`, `1B`, `2B`, `3B`, `4B`: in\n"
                             "- `1Y`, `2Y`, `3Y`, `4Y`: out\n- `VCC`, `GND`: power\n"
                             "## Groups\n- `1Y-4Y` = `1Y` `2Y` `3Y` `4Y`\n## Units\nNone.\n";
    const auto check = [&](const std::string& function) {
        return Messages(CheckDatasheet(ParseMarkdown(sheet + function + rest), "d.md", ls00));
    };
    CHECK(check("`1A` to `4A`, `1Y-4Y`; values `00`\u2013`FF`, `A`\u2013`D`.\n").empty());
    CHECK(check("`1A`\u2013`4A` in.\n") ==
          std::vector<std::string>{"3: a range 1A\u20134A: name its group or write the pins out"});
    CHECK(
        check("`1A` - `1Y-4Y`.\n") ==
        std::vector<std::string>{"3: a range 1A\u20131Y-4Y: name its group or write the pins out"});
    CHECK(check("`1A 1B` = 0.\n") == std::vector<std::string>{"3: 1A 1B: one name a span"});
    CHECK(check("| x |\n|---|\n| `1A`\u2013`2A` |\n") ==
          std::vector<std::string>{"3: a range 1A\u20132A: name its group or write the pins out"});
    CHECK(check("`N \u00d7 P`, `A B`.\n").empty());  // words naming no pin
}

TEST_CASE("manual: a Part without pin names", "[manual]") {
    // R has no Component: its sheet's names are not checked, only its sections' notation.
    const PartInfo& r = *FindPart("R");
    CHECK(CheckDatasheet(ParseMarkdown("# R \u2014 resistor\n## Function\nR.\n## Pins\n"
                                       "- `1`, `2`: the ends\n## Groups\nNone.\n## Units\nNone.\n"),
                         "d.md", r)
              .empty());
}

TEST_CASE("manual: references in table cells", "[manual]") {
    const auto design = Counter();
    CHECK(Messages(CheckUserManual(ParseMarkdown("# Counter\n## What it does\n"
                                                 "| Probe | Reads |\n|---|---|\n"
                                                 "| `U1` pin 2 | pulsing |\n"
                                                 "| `U7` | `U1` pin 30 |\n"
                                                 "## How it works\n"),
                                   "u.md", *design, kCounterNames)) ==
          std::vector<std::string>{"3: unknown reference 'U7'", "3: U1 has no pin 30"});
}

TEST_CASE("manual: load with missing files", "[manual]") {
    const auto design = Counter();
    const auto root = std::filesystem::temp_directory_path() / "bw_manuals_empty";
    std::filesystem::create_directories(root);
    const LoadedManuals loaded = LoadManuals(root, root / "datasheets", *design);
    CHECK(loaded.problems.empty());
    CHECK_FALSE(loaded.manuals.user);
    CHECK_FALSE(loaded.manuals.service);
    CHECK(loaded.manuals.datasheets.empty());
    std::filesystem::remove_all(root);
}

TEST_CASE("manual: datasheet index", "[manual]") {
    const auto design = Counter();
    const std::vector<IndexEntry> index = DatasheetIndex(*design);
    Names parts;
    for (const IndexEntry& entry : index) {
        parts.push_back(entry.part);
    }
    CHECK(parts == Names{"OSC", "POWER", "R", "74LS161", "LED"});
    CHECK(index[2].references == Names{"R1", "R2"});
    CHECK(index[3].references == Names{"U1", "U2", "U3", "U4", "U5"});
    CHECK(index[4].references == Names{"D1"});
}
