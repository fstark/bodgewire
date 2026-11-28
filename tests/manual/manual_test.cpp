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

Names Pins(std::string_view bullet) {
    const Markdown doc = ParseMarkdown(bullet);
    REQUIRE(doc.blocks.size() == 1);
    return BulletPins(doc.blocks[0]);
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

TEST_CASE("manual: bullet pins and ranges", "[manual]") {
    CHECK(Pins("- `1A`\u2013`1D`: inputs") == Names{"1A", "1B", "1C", "1D"});
    CHECK(Pins("- `QA`\u2013`QD`: outputs") == Names{"QA", "QB", "QC", "QD"});
    CHECK(Pins("- `1A`\u2013`4A`: inputs") == Names{"1A", "2A", "3A", "4A"});
    CHECK(Pins("- `1Y` - `3Y`: outputs") == Names{"1Y", "2Y", "3Y"});
    CHECK(Pins("- `CLK`, `CLR_N`: clock and clear") == Names{"CLK", "CLR_N"});
    CHECK(Pins("- `1A`\u2013`2B`: odd") == Names{"1A", "2B"});
    CHECK(Pins("- `VCC`: +5 V, `GND` is not listed here") == Names{"VCC"});
}

TEST_CASE("manual: pin bullet", "[manual]") {
    const Markdown sheet = ParseMarkdown("# 74LS00 \u2014 quad NAND\n"
                                         "## Function\nNAND.\n"
                                         "## Pins\n"
                                         "- `1A`\u2013`4A`, `1B`\u2013`4B`: inputs\n"
                                         "- `1Y`\u2013`4Y`: outputs\n");
    const Block* bullet = PinBullet(sheet, "3B");
    REQUIRE(bullet != nullptr);
    CHECK(PlainText(bullet->spans).ends_with(": inputs"));
    CHECK(PinBullet(sheet, "2Y") != nullptr);
    CHECK(PinBullet(sheet, "VCC") == nullptr);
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

TEST_CASE("manual: ranges", "[manual]") {
    CHECK(ExpandRange("A0", "A15").size() == 16);
    CHECK(ExpandRange("A0", "A15")[10] == "A10");
    CHECK(ExpandRange("1A", "4A") == Names{"1A", "2A", "3A", "4A"});
    CHECK(ExpandRange("A", "D") == Names{"A", "B", "C", "D"});
    CHECK(ExpandRange("QA", "U9") == Names{"QA", "U9"});
    CHECK(ExpandRange("A15", "A0") == Names{"A15", "A0"});
}

TEST_CASE("manual: chip pins", "[manual]") {
    const auto design = Counter();
    const Markdown doc = ParseMarkdown("on `CLK`, load `A`\u2013`D`; `QE`, `U4`, `FFFC`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto clk = LinkAt(spans, 1, *design, LinkScope::Chip, "U5");
    REQUIRE(clk.has_value());
    CHECK(clk->references == Names{"U5"});
    CHECK(clk->pin == "2");
    CHECK(clk->pins == Names{"2"});
    const auto range = LinkAt(spans, 3, *design, LinkScope::Chip, "U5");
    REQUIRE(range.has_value());
    CHECK(range->spansUsed == 3);
    CHECK(range->pins == Names{"3", "4", "5", "6"});
    CHECK_FALSE(range->pin);
    CHECK_FALSE(LinkAt(spans, 7, *design, LinkScope::Chip, "U5"));   // QE: no such pin
    CHECK_FALSE(LinkAt(spans, 9, *design, LinkScope::Chip, "U5"));   // a part: never in a sheet
    CHECK_FALSE(LinkAt(spans, 11, *design, LinkScope::Chip, "U5"));  // a value
}

TEST_CASE("manual: a sheet never links a reference", "[manual]") {
    auto design = LoadNetlistFile(test::NetlistPath("led_computer"));
    REQUIRE(design.has_value());
    const Markdown doc = ParseMarkdown("`D0`\u2013`D7` carry data; `D7` and `U2`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto d7 = LinkAt(spans, 4, **design, LinkScope::Chip, "U1");  // the 6502
    REQUIRE(d7.has_value());
    CHECK(d7->references == Names{"U1"});  // its pin D7, not the LED D7
    const auto bus = LinkAt(spans, 0, **design, LinkScope::Chip, "U1");
    REQUIRE(bus.has_value());
    CHECK(bus->pins.size() == 8);
    CHECK_FALSE(LinkAt(spans, 6, **design, LinkScope::Chip, "U1"));
    // The same text in a Machine's manual: D7 is the LED.
    const auto led = LinkAt(spans, 4, **design, LinkScope::Machine);
    REQUIRE(led.has_value());
    CHECK(led->references == Names{"D7"});
}

TEST_CASE("manual: links", "[manual]") {
    const auto design = Counter();
    const Markdown doc = ParseMarkdown("check `U1` pin 15 (RCO): a pulse; `QA` and `CLK`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto link = LinkAt(spans, 1, *design, LinkScope::Machine);
    REQUIRE(link.has_value());
    CHECK(link->references == std::vector<std::string>{"U1"});
    CHECK(link->pin == "15");
    CHECK(link->pinChars == std::string(" pin 15").size());
    CHECK(spans[2].text.substr(link->pinChars) == " (RCO): a pulse; ");
    CHECK_FALSE(LinkAt(spans, 0, *design, LinkScope::Machine));
    CHECK_FALSE(LinkAt(spans, 3, *design, LinkScope::Machine));  // `QA`: a pin name alone
    // `CLK`: a Net in a Machine's manual, plain in a datasheet.
    const auto clk = LinkAt(spans, 5, *design, LinkScope::Machine);
    REQUIRE(clk.has_value());
    CHECK(clk->net == "CLK");
    CHECK(clk->references.empty());
    // In U1's sheet `CLK` is its pin, `U1` no link (a part: never in a sheet).
    const auto pin = LinkAt(spans, 5, *design, LinkScope::Chip, "U1");
    REQUIRE(pin.has_value());
    CHECK(pin->pin == "2");
    CHECK_FALSE(LinkAt(spans, 1, *design, LinkScope::Chip, "U1"));
}

TEST_CASE("manual: runs and pins by name", "[manual]") {
    const auto design = Counter();
    const Markdown doc =
        ParseMarkdown("`U2`\u2013`U4` count; `U2.ENT` and `U9.ENT`, `R1.X`, `UH1.bin`, `CARRY1`\n");
    const auto& spans = doc.blocks[0].spans;
    const auto run = LinkAt(spans, 0, *design, LinkScope::Machine);
    REQUIRE(run.has_value());
    CHECK(run->references == std::vector<std::string>{"U2", "U3", "U4"});
    CHECK(run->spansUsed == 3);
    // In a chip's sheet neither the run nor a part is a link.
    CHECK_FALSE(LinkAt(spans, 0, *design, LinkScope::Chip, "U2"));

    const auto ent = LinkAt(spans, 4, *design, LinkScope::Machine);
    REQUIRE(ent.has_value());
    CHECK(ent->references == std::vector<std::string>{"U2"});
    CHECK(ent->pin == "10");                                        // ENT
    CHECK_FALSE(LinkAt(spans, 4, *design, LinkScope::Chip, "U2"));  // a pin by name: a Machine's
    CHECK_FALSE(LinkAt(spans, 6, *design, LinkScope::Machine));     // U9: no such part
    CHECK_FALSE(LinkAt(spans, 8, *design, LinkScope::Machine));     // a resistor: no pin names
    const auto net = LinkAt(spans, 12, *design, LinkScope::Machine);
    REQUIRE(net.has_value());
    CHECK(net->net == "CARRY1");
}

TEST_CASE("manual: run and pin name checks", "[manual]") {
    const auto design = Counter();
    CHECK(Messages(CheckUserManual(
              ParseMarkdown(
                  "# Counter\n## What it does\n"
                  "`U5`\u2013`U1`; `U1`\u2013`R2`; `CARRY3`\u2013`CARRY1`; `R1`\u2013`CARRY3`\n"
                  "`U2.ENX`, `U9.ENT`, `UH1.bin`, `0.5`, `U2.ENT`\n"
                  "## How it works\n"),
              "u.md", *design)) ==
          std::vector<std::string>{"3: bad run U5\u2013U1", "3: bad run U1\u2013R2",
                                   "3: U2 has no pin ENX", "3: unknown reference 'U9'"});
}

TEST_CASE("manual: optional sections", "[manual]") {
    const auto design = Counter();
    const auto user = [&](std::string_view sections) {
        return Messages(
            CheckUserManual(ParseMarkdown("# Counter\n" + std::string(sections)), "u.md", *design));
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
        return Messages(CheckServiceManual(
            ParseMarkdown(std::string(kGoodService) + std::string(sections)), "s.md", *design));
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
                             "s.md", *design)
              .empty());
    CHECK(Messages(CheckServiceManual(ParseMarkdown("# S\n## How it works\n## Components\n"),
                                      "s.md", *design))
              .front() == "2: sections must be: Components, Test points, Troubleshooting");

    std::string service(kGoodService);
    const std::string u5 = "- `U5` counter: bits 16-19\n";
    service.replace(service.find(u5), u5.size(), "- `U3` again\n- `U9` x\n");
    service += "- `U1` pin 17 floats\n";
    service += kServiceTail;
    CHECK(Messages(CheckServiceManual(ParseMarkdown(service), "s.md", *design)) ==
          std::vector<std::string>{"12: unknown reference 'U9'", "14: U1 has no pin 17",
                                   "11: Components: U3 listed twice",
                                   "14: Components: U1 listed twice", "2: Components: missing U5"});
    CHECK(Messages(CheckServiceManual(
                       ParseMarkdown("# S\n## Components\nx\n" + std::string(kServiceTail)), "s.md",
                       *design))
              .front() == "3: Components: each bullet starts with a `REF`");

    CHECK(CheckUserManual(
              ParseMarkdown("# Counter\n## What it does\nConnect +5 V to `J1`.\n## How it works\n"),
              "u.md", *design)
              .empty());
    CHECK(Messages(CheckUserManual(
                       ParseMarkdown("# Counter\n## What it does\nCounts.\n## Connections\n- "
                                     "`J1`: power\n"),
                       "u.md", *design))
              .front() == "2: sections must be: What it does[, Using it], How it works");
    CHECK(Messages(CheckUserManual(ParseMarkdown("## What it does\nSee `J7`.\n## How it works\n"),
                                   "u.md", *design)) ==
          std::vector<std::string>{"1: must start with a # title", "2: unknown reference 'J7'"});

    const PartInfo& ls00 = *FindPart("74LS00");
    const std::string sheet =
        "# 74LS00 \u2014 quad 2-input NAND\n## Function\nNAND.\n## Pins\n"
        "- `1A`\u2013`4A`, `1B`\u2013`4B`: inputs\n- `1Y`\u2013`4Y`: outputs\n";
    const std::string groups = "## Groups\n- `1A`, `1B`: inputs of gate 1\n";
    CHECK(Messages(CheckDatasheet(ParseMarkdown(sheet + groups), "d.md", ls00)) ==
          std::vector<std::string>{"0: Pins: missing GND", "0: Pins: missing VCC"});
    CHECK(CheckDatasheet(ParseMarkdown(sheet + "- `VCC`, `GND`: power\n" + groups), "d.md", ls00)
              .empty());
    CHECK(Messages(CheckDatasheet(ParseMarkdown("# 74LS00X\n## Pins\n## Function\n"), "d.md", ls00))
              .front() == "2: sections must be: Function, Pins, Groups");
}

TEST_CASE("manual: Groups parsed", "[manual]") {
    const Markdown sheet = ParseMarkdown("# X\n## Function\nF.\n## Pins\n- `A`: a\n## Groups\n"
                                         "- `A0`\u2013`A3`: address, `A0` the lowest bit\n"
                                         "- `1A`, `1B`\n"
                                         "- `Y0_N`\u2013`Y9_N`, `Y10_N`\u2013`Y11_N`: outputs\n");
    const PinGroups groups = DatasheetGroups(sheet);
    REQUIRE(groups.size() == 3);
    CHECK(groups[0] == std::vector<std::string>{"A0", "A1", "A2", "A3"});
    CHECK(groups[1] == std::vector<std::string>{"1A", "1B"});
    REQUIRE(groups[2].size() == 12);
    CHECK(groups[2].front() == "Y0_N");
    CHECK(groups[2].back() == "Y11_N");
    CHECK(DatasheetGroups(ParseMarkdown("# X\n## Groups\nNone.\n")).empty());
    CHECK(DatasheetGroups(ParseMarkdown("# X\n## Pins\n- `A`: a\n")).empty());
}

TEST_CASE("manual: Groups checked", "[manual]") {
    const PartInfo& ls00 = *FindPart("74LS00");
    const std::string head = "# 74LS00 \u2014 quad 2-input NAND\n## Function\nNAND.\n## Pins\n"
                             "- `1A`\u2013`4A`, `1B`\u2013`4B`: inputs\n- `1Y`\u2013`4Y`: outputs\n"
                             "- `VCC`, `GND`: power\n## Groups\n";  // line 8
    const auto check = [&](const std::string& groups) {
        return Messages(CheckDatasheet(ParseMarkdown(head + groups), "d.md", ls00));
    };
    CHECK(check("None.\n").empty());
    CHECK(check("- `1A`, `1B`\n- `1Y`\u2013`4Y`\n").empty());
    CHECK(check("- `1A`, `1Q`\n") == std::vector<std::string>{"9: Groups: no pin 1Q"});
    CHECK(check("- `1A`\n") == std::vector<std::string>{"9: Groups: a group of one pin"});
    CHECK(check("- `1A`, `1B`\n- `1B`, `2B`\n") ==
          std::vector<std::string>{"10: Groups: 1B in two groups"});
    CHECK(check("None.\n- `1A`, `1B`\n") ==
          std::vector<std::string>{"9: Groups: bullets, or None."});
    const std::string missing = head.substr(0, head.find("## Groups"));
    CHECK(Messages(CheckDatasheet(ParseMarkdown(missing), "d.md", ls00)).front() ==
          "2: sections must be: Function, Pins, Groups");
}

TEST_CASE("manual: references in table cells", "[manual]") {
    const auto design = Counter();
    CHECK(Messages(CheckUserManual(ParseMarkdown("# Counter\n## What it does\n"
                                                 "| Probe | Reads |\n|---|---|\n"
                                                 "| `U1` pin 2 | pulsing |\n"
                                                 "| `U7` | `U1` pin 30 |\n"
                                                 "## How it works\n"),
                                   "u.md", *design)) ==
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
