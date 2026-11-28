#include "manual/manual.hpp"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "parts/mos6530.hpp"
#include "parts/rom.hpp"
#include "sim/circuit.hpp"
#include "text/text.hpp"

namespace bw {

namespace {

constexpr std::string_view kPinWord = " pin ";

bool IsUpper(char c) { return c >= 'A' && c <= 'Z'; }

const LoadedPart* FindLoadedPart(const LoadedCircuit& design, std::string_view reference) {
    for (const LoadedPart& part : design.parts) {
        if (part.reference == reference) {
            return &part;
        }
    }
    return nullptr;
}

// "U12" → {"U", 12}; nullopt unless LooksLikeReference.
std::optional<std::pair<std::string_view, int>> SplitReference(std::string_view text) {
    if (!IsReference(text)) {
        return std::nullopt;
    }
    std::size_t letters = 0;
    while (IsUpper(text[letters])) {
        ++letters;
    }
    return std::pair{text.substr(0, letters), std::stoi(std::string(text.substr(letters)))};
}

constexpr std::string_view kEnDash = "\u2013";

// `A`–`B` at spans[i]: both parts? Then their letters and numbers.
struct RunEnds {
    std::string_view letters;
    int first, last;
};
std::optional<RunEnds> RunAt(std::span<const Span> spans, std::size_t i,
                             const LoadedCircuit& design);

// Pins named with upper case letters, digits and `_` (`ENT`, `CLR_N`, `1A`); Pin Groups' names
// also with `-` and `,` (`1Q-4Q`, `PB0-PB5,PB7`: P8m).
bool LooksLikePinName(std::string_view text) {
    return !text.empty() && std::ranges::all_of(text, [](char c) {
        return IsUpper(c) || IsDigit(c) || c == '_' || c == '-' || c == ',';
    });
}

// `REF.PIN` → {REF, PIN} when REF looks like a reference and PIN like a pin name.
std::optional<std::pair<std::string_view, std::string_view>> SplitPinName(std::string_view text) {
    const std::size_t dot = text.find('.');
    if (dot == std::string_view::npos || !IsReference(text.substr(0, dot)) ||
        !LooksLikePinName(text.substr(dot + 1))) {
        return std::nullopt;
    }
    return std::pair{text.substr(0, dot), text.substr(dot + 1)};
}

// The number (1-based) of the pin named `name` on a chip or connector; resistors have none.
std::optional<std::size_t> PinNumber(const LoadedCircuit& design, std::string_view reference,
                                     std::string_view name) {
    const auto it = design.components.find(reference);
    if (it == design.components.end()) {
        return std::nullopt;
    }
    const auto pins = it->second->pins();
    for (std::size_t p = 0; p < pins.size(); ++p) {
        if (pins[p].name == name) {
            return p + 1;
        }
    }
    return std::nullopt;
}

std::size_t PinCount(const LoadedCircuit& design, const LoadedPart& part) {
    if (const auto it = design.components.find(part.reference); it != design.components.end()) {
        return it->second->pins().size();
    }
    return 2;  // resistor
}

// Digits after " pin " at the start of `text`; nullopt if it does not start so.
std::optional<std::string> PinAfter(std::string_view text) {
    if (!text.starts_with(kPinWord)) {
        return std::nullopt;
    }
    std::size_t end = kPinWord.size();
    while (end < text.size() && IsDigit(text[end])) {
        ++end;
    }
    if (end == kPinWord.size()) {
        return std::nullopt;
    }
    return std::string(text.substr(kPinWord.size(), end - kPinWord.size()));
}

std::optional<RunEnds> RunAt(std::span<const Span> spans, std::size_t i,
                             const LoadedCircuit& design) {
    if (i + 2 >= spans.size() || spans[i].style != SpanStyle::Code ||
        spans[i + 1].style != SpanStyle::Text || spans[i + 1].text != kEnDash ||
        spans[i + 2].style != SpanStyle::Code || !FindLoadedPart(design, spans[i].text) ||
        !FindLoadedPart(design, spans[i + 2].text)) {
        return std::nullopt;
    }
    const auto a = SplitReference(spans[i].text);
    const auto b = SplitReference(spans[i + 2].text);
    if (!a || !b) {
        return std::nullopt;
    }
    if (a->first != b->first) {
        return RunEnds{{}, a->second, b->second};  // reported by the check: letters differ
    }
    return RunEnds{a->first, a->second, b->second};
}

// A code span, a dash alone, a code span at spans[i] (P8m): their texts; the caller decides
// whether both name pins, which makes it a range of pins, written as a group's name instead.
std::optional<std::pair<std::string_view, std::string_view>> DashAt(std::span<const Span> spans,
                                                                    std::size_t i) {
    if (i + 2 >= spans.size() || spans[i].style != SpanStyle::Code ||
        spans[i + 1].style != SpanStyle::Text || spans[i + 2].style != SpanStyle::Code) {
        return std::nullopt;
    }
    const std::string_view dash = Trim(spans[i + 1].text);
    if (dash != kEnDash && dash != "-") {
        return std::nullopt;
    }
    return std::pair<std::string_view, std::string_view>{spans[i].text, spans[i + 2].text};
}

class Problems {
public:
    explicit Problems(std::string_view file) : file_(file) {}

    void add(std::uint32_t line, std::string message) {
        list_.push_back({file_, line, Severity::Warning, std::move(message)});
    }
    std::vector<Diagnostic> take() { return std::move(list_); }

private:
    std::string file_;
    std::vector<Diagnostic> list_;
};

struct SectionRule {
    std::string_view name;
    bool optional = false;
};

// A Title first, then the sections in order: each required one exactly once, each optional one
// at most once, in its place.
void CheckShape(const Markdown& doc, Problems& problems, std::span<const SectionRule> sections) {
    if (doc.blocks.empty() || doc.blocks.front().kind != BlockKind::Title) {
        problems.add(doc.blocks.empty() ? 0 : doc.blocks.front().line, "must start with a # title");
    }
    std::vector<std::pair<std::string, std::uint32_t>> headings;
    for (const Block& block : doc.blocks) {
        if (block.kind == BlockKind::Heading) {
            headings.emplace_back(PlainText(block.spans), block.line);
        }
    }
    std::string expected;
    for (const SectionRule& rule : sections) {
        const std::string comma = expected.empty() ? "" : ", ";
        expected += rule.optional ? "[" + comma + std::string(rule.name) + "]"
                                  : comma + std::string(rule.name);
    }
    std::size_t next = 0;  // the first heading not yet matched
    bool ok = true;
    for (const SectionRule& rule : sections) {
        if (next < headings.size() && headings[next].first == rule.name) {
            ++next;
        } else if (!rule.optional) {
            ok = false;
            break;
        }
    }
    if (!ok || next != headings.size()) {
        problems.add(headings.empty() ? 0 : headings.front().second,
                     "sections must be: " + expected);
    }
}

void CheckSpans(std::span<const Span> spans, std::uint32_t line, Problems& problems,
                const LoadedCircuit& design, const ChipNamesByPart& names) {
    for (std::size_t i = 0; i < spans.size(); ++i) {
        const Span& span = spans[i];
        if (span.style != SpanStyle::Code) {
            continue;
        }
        if (const auto run = RunAt(spans, i, design);
            run && (run->letters.empty() || run->first >= run->last)) {
            problems.add(line, "bad run " + span.text + std::string(kEnDash) + spans[i + 2].text);
        }
        // `U10.1Q`–`U10.4Q`: one part's pins as a range (P8m), its group's name instead.
        if (const auto dash = DashAt(spans, i)) {
            const auto a = SplitPinName(dash->first);
            const auto b = SplitPinName(dash->second);
            if (a && b && a->first == b->first && NameOnChip(design, names, a->first, a->second) &&
                NameOnChip(design, names, b->first, b->second)) {
                problems.add(line, "a range " + std::string(dash->first) + std::string(kEnDash) +
                                       std::string(dash->second) + ": name its group");
            }
        }
        if (const auto named = SplitPinName(span.text)) {
            const std::string reference(named->first);
            if (!FindLoadedPart(design, reference)) {
                problems.add(line, "unknown reference '" + reference + "'");
            } else if (!NameOnChip(design, names, reference, named->second)) {
                problems.add(line,
                             reference + " has no pin or group " + std::string(named->second));
            }
            continue;
        }
        if (!IsReference(span.text) || design.nets.contains(span.text)) {
            continue;
        }
        const LoadedPart* part = FindLoadedPart(design, span.text);
        if (!part) {
            problems.add(line, "unknown reference '" + span.text + "'");
            continue;
        }
        if (i + 1 >= spans.size() || spans[i + 1].style != SpanStyle::Text) {
            continue;
        }
        if (const auto pin = PinAfter(spans[i + 1].text)) {
            const std::size_t n = std::stoul(*pin);
            if (n == 0 || n > PinCount(design, *part)) {
                problems.add(line, span.text + " has no pin " + *pin);
            }
        }
    }
}

// Every Code span that looks like a reference (and is no Net name) names a Component, and a
// following " pin N" an existing pin; in paragraphs, bullets and table cells.
void CheckReferences(const Markdown& doc, Problems& problems, const LoadedCircuit& design,
                     const ChipNamesByPart& names) {
    for (const Block& block : doc.blocks) {
        CheckSpans(block.spans, block.line, problems, design, names);
        for (const auto& row : block.rows) {
            for (const auto& cell : row) {
                CheckSpans(cell, block.line, problems, design, names);
            }
        }
    }
}

}  // namespace

std::vector<Diagnostic> CheckUserManual(const Markdown& doc, std::string_view file,
                                        const LoadedCircuit& design, const ChipNamesByPart& names) {
    Problems problems(file);
    constexpr SectionRule kSections[] = {{"What it does"}, {"Using it", true}, {"How it works"}};
    CheckShape(doc, problems, kSections);
    CheckReferences(doc, problems, design, names);
    return problems.take();
}

std::vector<Diagnostic> CheckServiceManual(const Markdown& doc, std::string_view file,
                                           const LoadedCircuit& design,
                                           const ChipNamesByPart& names) {
    Problems problems(file);
    constexpr SectionRule kSections[] = {{"Components"}, {"Test points"}, {"Troubleshooting"}};
    CheckShape(doc, problems, kSections);
    CheckReferences(doc, problems, design, names);

    std::uint32_t headingLine = 0;
    for (const Block& block : doc.blocks) {
        if (block.kind == BlockKind::Heading && PlainText(block.spans) == "Components") {
            headingLine = block.line;
        }
    }
    std::set<std::string, std::less<>> listed;
    for (const Block& block : Section(doc, "Components")) {
        if (block.kind != BlockKind::Bullet || block.spans.empty() ||
            block.spans.front().style != SpanStyle::Code) {
            problems.add(block.line, "Components: each bullet starts with a `REF`");
            continue;
        }
        const std::string& reference = block.spans.front().text;
        if (!FindLoadedPart(design, reference)) {
            continue;  // reported by CheckReferences
        }
        if (!listed.insert(reference).second) {
            problems.add(block.line, "Components: " + reference + " listed twice");
        }
    }
    for (const LoadedPart& part : design.parts) {
        if (!listed.contains(part.reference)) {
            problems.add(headingLine, "Components: missing " + part.reference);
        }
    }
    return problems.take();
}

namespace {

// A `Groups` or `Units` bullet in its notation (P8m): `` `NAME` = `P` `Q`…: words `` (a Pin
// Group, `codeName`), `` name = `P` `Q`…: words `` (a Unit); only spaces between the members.
// nullopt when it is not so written.
std::optional<NamedPins> Declared(const Block& bullet, bool codeName) {
    const std::vector<Span>& spans = bullet.spans;
    NamedPins named;
    std::size_t i = 0;
    if (codeName) {
        if (spans.size() < 2 || spans[0].style != SpanStyle::Code ||
            spans[1].style != SpanStyle::Text || Trim(spans[1].text) != "=") {
            return std::nullopt;
        }
        named.name = spans[0].text;
        i = 2;
    } else {
        if (spans.empty() || spans[0].style != SpanStyle::Text) {
            return std::nullopt;
        }
        const std::string_view text = spans[0].text;
        const std::size_t equals = text.find('=');
        if (equals == std::string_view::npos || !Trim(text.substr(equals + 1)).empty()) {
            return std::nullopt;
        }
        named.name = std::string(Trim(text.substr(0, equals)));
        i = 1;
    }
    for (; i < spans.size(); ++i) {
        const Span& span = spans[i];
        if (span.style == SpanStyle::Code) {
            named.pins.push_back(span.text);
            continue;
        }
        const std::string_view text = Trim(span.text);
        if (span.style == SpanStyle::Text && text.starts_with(':')) {
            break;
        }
        if (span.style != SpanStyle::Text || !text.empty()) {
            return std::nullopt;  // a dash, a comma, words: not the notation
        }
    }
    if (named.name.empty() || named.pins.empty()) {
        return std::nullopt;
    }
    return named;
}

const NamedPins* FindNamed(std::span<const NamedPins> list, std::string_view name) {
    const auto it = std::ranges::find(list, name, &NamedPins::name);
    return it == list.end() ? nullptr : &*it;
}

// A Unit's members with each group's name replaced by its pins (P8m).
NamedPins Expanded(NamedPins unit, std::span<const NamedPins> groups) {
    std::vector<std::string> pins;
    for (std::string& member : unit.pins) {
        if (const NamedPins* group = FindNamed(groups, member)) {
            pins.insert(pins.end(), group->pins.begin(), group->pins.end());
        } else {
            pins.push_back(std::move(member));
        }
    }
    unit.pins = std::move(pins);
    return unit;
}

// A section of bullets, or the one paragraph `None.` (or nothing); else reported, false.
bool BulletsOrNone(std::span<const Block> section, std::string_view heading, Problems& problems) {
    const bool none = section.size() == 1 && section.front().kind == BlockKind::Paragraph &&
                      Trim(PlainText(section.front().spans)) == "None.";
    const bool bullets =
        std::ranges::all_of(section, [](const Block& b) { return b.kind == BlockKind::Bullet; });
    if (!section.empty() && !none && !bullets) {
        problems.add(section.front().line, std::string(heading) + ": bullets, or None.");
        return false;
    }
    return bullets;
}

// A sheet's names against its Part's pin names `pins` (P8m): `Groups` (each a name no pin has
// and no other group, two pins or more, none in two groups), `Units` (each named once, its
// members pins or groups' names, two pins or more), every `Pins` bullet name a pin or a group,
// every pin in `Pins`, and nowhere a range between two names or one span of several names.
// `pins` empty (a Part with no Component: R, C): the sections' notation only.
void CheckNames(const Markdown& doc, std::span<const std::string> pins, Problems& problems) {
    const bool known = !pins.empty();
    const auto isPin = [&](std::string_view name) {
        return std::ranges::find(pins, name) != pins.end();
    };
    std::vector<NamedPins> groups;
    const std::span<const Block> groupBlocks = Section(doc, "Groups");
    if (BulletsOrNone(groupBlocks, "Groups", problems)) {
        std::set<std::string, std::less<>> seen;
        for (const Block& bullet : groupBlocks) {
            auto declared = Declared(bullet, true);
            if (!declared) {
                problems.add(bullet.line, "Groups: write `NAME` = `P` `Q`...");
                continue;
            }
            if (known && isPin(declared->name)) {
                problems.add(bullet.line, "Groups: " + declared->name + " is a pin");
            }
            if (FindNamed(groups, declared->name)) {
                problems.add(bullet.line, "Groups: " + declared->name + " twice");
            }
            if (declared->pins.size() < 2) {
                problems.add(bullet.line, "Groups: a group of one pin");
            }
            for (const std::string& pin : declared->pins) {
                if (known && !isPin(pin)) {
                    problems.add(bullet.line, "Groups: no pin " + pin);
                } else if (!seen.insert(pin).second) {
                    problems.add(bullet.line, "Groups: " + pin + " in two groups");
                }
            }
            groups.push_back(std::move(*declared));
        }
    }
    const std::span<const Block> unitBlocks = Section(doc, "Units");
    if (BulletsOrNone(unitBlocks, "Units", problems)) {
        std::set<std::string, std::less<>> named;
        for (const Block& bullet : unitBlocks) {
            const auto declared = Declared(bullet, false);
            if (!declared) {
                problems.add(bullet.line, "Units: write name = `P` `Q`...");
                continue;
            }
            if (!named.insert(declared->name).second) {
                problems.add(bullet.line, "Units: " + declared->name + " twice");
            }
            std::size_t count = 0;
            for (const std::string& member : declared->pins) {
                if (const NamedPins* group = FindNamed(groups, member)) {
                    count += group->pins.size();
                } else if (!known || isPin(member)) {
                    ++count;
                } else {
                    problems.add(bullet.line, "Units: " + member + " names nothing");
                }
            }
            if (count < 2) {
                problems.add(bullet.line, "Units: a unit of one pin");
            }
        }
    }
    if (!known) {
        return;
    }
    std::set<std::string, std::less<>> covered;
    for (const Block& block : Section(doc, "Pins")) {
        if (block.kind != BlockKind::Bullet) {
            continue;
        }
        for (const std::string& name : BulletNames(block)) {
            if (isPin(name)) {
                covered.insert(name);
            } else if (const NamedPins* group = FindNamed(groups, name)) {
                covered.insert(group->pins.begin(), group->pins.end());
            } else {
                problems.add(block.line, "Pins: " + name + " names nothing");
            }
        }
    }
    for (const std::string& pin : pins) {
        if (!covered.contains(pin)) {
            problems.add(0, "Pins: missing " + pin);
        }
    }
    const auto names = [&](std::string_view name) {
        return isPin(name) || FindNamed(groups, name) != nullptr;
    };
    const auto spansCheck = [&](std::span<const Span> spans, std::uint32_t line) {
        for (std::size_t i = 0; i < spans.size(); ++i) {
            if (const auto dash = DashAt(spans, i);
                dash && names(dash->first) && names(dash->second)) {
                problems.add(line, "a range " + std::string(dash->first) + std::string(kEnDash) +
                                       std::string(dash->second) +
                                       ": name its group or write the pins out");
            }
            if (spans[i].style != SpanStyle::Code) {
                continue;
            }
            const auto words = SplitWords(spans[i].text);
            if (words.size() > 1 && std::ranges::all_of(words, names)) {
                problems.add(line, spans[i].text + ": one name a span");
            }
        }
    };
    for (const Block& block : doc.blocks) {
        spansCheck(block.spans, block.line);
        for (const auto& row : block.rows) {
            for (const auto& cell : row) {
                spansCheck(cell, block.line);
            }
        }
    }
}

}  // namespace

std::vector<Diagnostic> CheckDatasheet(const Markdown& doc, std::string_view file,
                                       const PartInfo& part) {
    Problems problems(file);
    constexpr SectionRule kSections[] = {{"Function"}, {"Pins"}, {"Groups"}, {"Units"}};
    CheckShape(doc, problems, kSections);
    const std::string title = Title(doc);
    if (!title.starts_with(part.name) ||
        (title.size() > part.name.size() && title[part.name.size()] != ' ')) {
        problems.add(doc.blocks.empty() ? 0 : doc.blocks.front().line,
                     "title must start with " + std::string(part.name));
    }
    CheckNames(doc, PartPinNames(part), problems);
    return problems.take();
}

std::vector<Diagnostic> CheckOnePinNets(const LoadedCircuit& design, const Markdown* user,
                                        const Markdown* service) {
    std::map<std::string_view, std::size_t> pins;
    for (const Connection& c : design.connections) {
        ++pins[c.net];
    }
    std::set<std::string, std::less<>> named;
    const auto collect = [&](std::span<const Span> spans) {
        for (const Span& span : spans) {
            if (span.style == SpanStyle::Code) {
                named.insert(span.text);
            }
        }
    };
    for (const Markdown* doc : {user, service}) {
        for (const Block& block : doc ? std::span(doc->blocks) : std::span<const Block>()) {
            collect(block.spans);
            for (const auto& row : block.rows) {
                for (const auto& cell : row) {
                    collect(cell);
                }
            }
        }
    }
    std::vector<Diagnostic> problems;
    for (const auto& [net, count] : pins) {
        if (count == 1 && !named.contains(net)) {
            problems.push_back(
                {"netlist", 0, Severity::Warning,
                 "net " + std::string(net) + " reaches one pin and no manual names it"});
        }
    }
    return problems;
}

std::vector<IndexEntry> DatasheetIndex(const LoadedCircuit& design) {
    std::vector<IndexEntry> index;
    for (const LoadedPart& part : design.parts) {
        if (part.info == nullptr) {
            continue;
        }
        const auto entry = std::ranges::find(index, part.info->name, &IndexEntry::part);
        if (entry == index.end()) {
            index.push_back({std::string(part.info->name), {part.reference}});
        } else {
            entry->references.push_back(part.reference);
        }
    }
    return index;
}

std::optional<std::vector<Span>> ComponentRoleSpans(const Markdown& service,
                                                    std::string_view reference) {
    for (const Block& block : Section(service, "Components")) {
        if (block.kind != BlockKind::Bullet || block.spans.empty() ||
            block.spans.front().style != SpanStyle::Code || block.spans.front().text != reference) {
            continue;
        }
        std::vector<Span> spans(block.spans.begin() + 1, block.spans.end());
        if (!spans.empty() && spans.front().style == SpanStyle::Text) {
            std::string& text = spans.front().text;
            text.erase(0, text.find_first_not_of(' '));
            if (text.empty()) {
                spans.erase(spans.begin());
            }
        }
        if (!spans.empty() && spans.front().style == SpanStyle::Text) {
            char& first = spans.front().text.front();
            if (first >= 'a' && first <= 'z') {
                first = static_cast<char>(first - 'a' + 'A');
            }
        }
        return spans;
    }
    return std::nullopt;
}

std::vector<std::string> BulletNames(const Block& bullet) {
    std::vector<std::string> names;
    for (const Span& span : bullet.spans) {
        if (span.style == SpanStyle::Text && span.text.find(':') != std::string::npos) {
            break;
        }
        if (span.style == SpanStyle::Code) {
            names.push_back(span.text);
        }
    }
    return names;
}

ChipNames DatasheetNames(const Markdown& datasheet) {
    ChipNames names;
    for (const Block& block : Section(datasheet, "Groups")) {
        if (block.kind == BlockKind::Bullet) {
            if (auto group = Declared(block, true)) {
                names.groups.push_back(std::move(*group));
            }
        }
    }
    for (const Block& block : Section(datasheet, "Units")) {
        if (block.kind == BlockKind::Bullet) {
            if (auto unit = Declared(block, false)) {
                names.units.push_back(Expanded(std::move(*unit), names.groups));
            }
        }
    }
    return names;
}

const Block* PinBullet(const Markdown& datasheet, const ChipNames& names, std::string_view pin) {
    for (const Block& block : Section(datasheet, "Pins")) {
        if (block.kind != BlockKind::Bullet) {
            continue;
        }
        for (const std::string& name : BulletNames(block)) {
            const NamedPins* group = FindNamed(names.groups, name);
            if (name == pin ||
                (group && std::ranges::find(group->pins, pin) != group->pins.end())) {
                return &block;
            }
        }
    }
    return nullptr;
}

std::optional<PinSet> NameOnChip(const LoadedCircuit& design, const ChipNamesByPart& names,
                                 std::string_view reference, std::string_view name) {
    if (const auto number = PinNumber(design, reference, name)) {
        return PinSet{std::string(reference), {std::to_string(*number)}, ""};
    }
    const LoadedPart* part = FindLoadedPart(design, reference);
    if (part == nullptr || part->info == nullptr) {
        return std::nullopt;
    }
    const auto chip = names.find(part->info->name);
    const NamedPins* group = chip == names.end() ? nullptr : FindNamed(chip->second.groups, name);
    if (group == nullptr) {
        return std::nullopt;
    }
    PinSet set{std::string(reference), {}, group->name};
    for (const std::string& pin : group->pins) {
        const auto number = PinNumber(design, reference, pin);
        if (!number) {
            return std::nullopt;  // a member the Part lacks: the sheet's check reports it
        }
        set.pins.push_back(std::to_string(*number));
    }
    return set;
}

std::optional<ManualLink> LinkAt(std::span<const Span> spans, std::size_t i,
                                 const LinkContext& context) {
    if (i >= spans.size() || spans[i].style != SpanStyle::Code) {
        return std::nullopt;
    }
    const LoadedCircuit& design = context.design;
    const std::string& text = spans[i].text;
    if (context.scope == LinkScope::Chip) {
        auto set = NameOnChip(design, context.names, context.chip, text);
        if (!set) {
            return std::nullopt;
        }
        ManualLink link;
        link.references = {std::string(context.chip)};
        link.set = std::move(set);
        return link;
    }
    if (const auto run = RunAt(spans, i, design);
        run && !run->letters.empty() && run->first < run->last) {
        ManualLink link;
        for (const LoadedPart& part : design.parts) {
            const auto split = SplitReference(part.reference);
            if (split && split->first == run->letters && split->second >= run->first &&
                split->second <= run->last) {
                link.references.push_back(part.reference);
            }
        }
        link.spansUsed = 3;
        return link;
    }
    if (FindLoadedPart(design, text)) {
        ManualLink link;
        link.references = {text};
        if (i + 1 < spans.size() && spans[i + 1].style == SpanStyle::Text) {
            if (auto pin = PinAfter(spans[i + 1].text)) {
                link.pinChars = kPinWord.size() + pin->size();
                link.set = PinSet{text, {std::move(*pin)}, ""};
            }
        }
        return link;
    }
    if (const auto named = SplitPinName(text)) {
        const std::string reference(named->first);
        if (!FindLoadedPart(design, reference)) {
            return std::nullopt;
        }
        auto set = NameOnChip(design, context.names, reference, named->second);
        if (!set) {
            return std::nullopt;
        }
        ManualLink link;
        link.references = {reference};
        link.set = std::move(set);
        return link;
    }
    if (design.nets.contains(text)) {
        ManualLink link;
        link.net = text;
        return link;
    }
    return std::nullopt;
}

std::filesystem::path DatasheetDir(const std::filesystem::path& machineDir) {
    return std::filesystem::absolute(machineDir).parent_path().parent_path() / "datasheets";
}

LoadedManuals LoadManuals(const std::filesystem::path& dir, const std::filesystem::path& datasheets,
                          const LoadedCircuit& design) {
    LoadedManuals loaded;
    // `shown`: the file's name in problems ("manuals/user.md").
    const auto load = [&](const std::filesystem::path& path,
                          const std::string& shown) -> std::optional<Markdown> {
        if (!std::filesystem::exists(path)) {
            return std::nullopt;
        }
        const auto text = ReadTextFile(path);
        if (!text) {
            loaded.problems.push_back({shown, 0, Severity::Warning, "cannot read file"});
            return std::nullopt;
        }
        return ParseMarkdown(*text);
    };
    const auto report = [&](std::vector<Diagnostic> problems) {
        loaded.problems.insert(loaded.problems.end(), std::make_move_iterator(problems.begin()),
                               std::make_move_iterator(problems.end()));
    };

    // The sheets first: the manuals' `REF.NAME` may be a group's name (P8m).
    for (const LoadedPart& part : design.parts) {
        const std::string name(part.info->name);
        if (loaded.manuals.datasheets.contains(name)) {
            continue;
        }
        const std::string shown = "datasheets/" + name + ".md";
        if (auto doc = load(datasheets / (name + ".md"), shown)) {
            report(CheckDatasheet(*doc, shown, *part.info));
            loaded.manuals.names.emplace(name, DatasheetNames(*doc));
            loaded.manuals.datasheets.emplace(name, std::move(*doc));
        }
    }
    const ChipNamesByPart& names = loaded.manuals.names;
    if ((loaded.manuals.user = load(dir / "manuals" / "user.md", "manuals/user.md"))) {
        report(CheckUserManual(*loaded.manuals.user, "manuals/user.md", design, names));
    }
    if ((loaded.manuals.service = load(dir / "manuals" / "service.md", "manuals/service.md"))) {
        report(CheckServiceManual(*loaded.manuals.service, "manuals/service.md", design, names));
    }
    report(CheckOnePinNets(design, loaded.manuals.user ? &*loaded.manuals.user : nullptr,
                           loaded.manuals.service ? &*loaded.manuals.service : nullptr));
    return loaded;
}

}  // namespace bw
