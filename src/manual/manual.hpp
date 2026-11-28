#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "manual/markdown.hpp"
#include "netlist/builder.hpp"
#include "netlist/diagnostic.hpp"
#include "parts/catalogue.hpp"

namespace bw {

struct Manuals {
    std::optional<Markdown> user, service;
    std::map<std::string, Markdown, std::less<>> datasheets;  // by Part name, Parts on the Machine
    ChipNamesByPart names;  // P8m: each loaded Datasheet's Groups and Units, by Part name
};

struct LoadedManuals {
    Manuals manuals;
    std::vector<Diagnostic> problems;  // Severity::Warning: unreadable or failing a check
};

// dir/manuals/{user,service}.md (`dir` the Machine's directory) and datasheets/<Part>.md for the
// design's Parts, the sheets first: the manuals are checked against their names (P8m). Missing
// files are not problems.
LoadedManuals LoadManuals(const std::filesystem::path& dir, const std::filesystem::path& datasheets,
                          const LoadedCircuit& design);

// The shared datasheets/ of a Machine's directory (machines/NNN-name): the repository's.
std::filesystem::path DatasheetDir(const std::filesystem::path& machineDir);

// Each returns all problems found, empty if fine.
// A manual's `REF.NAME` is a pin or a Pin Group of REF (`names`: the Datasheets', P8m).
std::vector<Diagnostic> CheckUserManual(const Markdown& doc, std::string_view file,
                                        const LoadedCircuit& design, const ChipNamesByPart& names);
std::vector<Diagnostic> CheckServiceManual(const Markdown& doc, std::string_view file,
                                           const LoadedCircuit& design,
                                           const ChipNamesByPart& names);
std::vector<Diagnostic> CheckDatasheet(const Markdown& doc, std::string_view file,
                                       const PartInfo& part);
// A Warning per Net of `design` reaching one pin that neither manual (null: none) names in a code
// span (P8j): a pin that goes nowhere has no Net name the player could meet but there.
std::vector<Diagnostic> CheckOnePinNets(const LoadedCircuit& design, const Markdown* user,
                                        const Markdown* service);

// The Parts on a Machine, in netlist order of first use, each with its references in netlist
// order (P6e: the binder's datasheet index).
struct IndexEntry {
    std::string part;  // PartInfo::name: the key of Manuals::datasheets
    std::vector<std::string> references;
};
std::vector<IndexEntry> DatasheetIndex(const LoadedCircuit& design);

// The Components bullet of `reference` after its leading code span ("- `U5` counter bits…"),
// the space after it dropped and its first letter upper-cased: a chip page's role sentence
// (P8j), its links drawn as the Service Manual's. nullopt if the bullet is absent.
std::optional<std::vector<Span>> ComponentRoleSpans(const Markdown& service,
                                                    std::string_view reference);

// A `Pins` bullet's names (P8m): its code spans before the first ':', pins or Pin Groups' names.
std::vector<std::string> BulletNames(const Block& bullet);
// A Datasheet's `Groups` and `Units` (P8m), a Unit's group names replaced by their pins. Empty for
// `None.`, a missing section or a bullet not in the notation (CheckDatasheet reports those).
ChipNames DatasheetNames(const Markdown& datasheet);
// The `Pins` bullet naming `pin`, by itself or by a group's name; nullptr if none.
const Block* PinBullet(const Markdown& datasheet, const ChipNames& names, std::string_view pin);

// What `name` stands for on chip `reference` (P8m): its pin of that name, else its Pin Group of
// that name (`names`: by Part name); looked up, never parsed. The pins by number, bit 0 first.
// nullopt: neither, or no such chip.
std::optional<PinSet> NameOnChip(const LoadedCircuit& design, const ChipNamesByPart& names,
                                 std::string_view reference, std::string_view name);

// Which links a page has: a chip's datasheet (shared by every Machine: its `CLK` or `D7` are pin
// names, never the LED D7) only that chip's pins and Pin Groups (P8j, P8m); a Machine's own manual
// parts, runs, pins and groups by name and Nets (P6i).
enum class LinkScope : std::uint8_t { Chip, Machine };

// What a page's links are read against (P8m: the Datasheets' names beside the design).
struct LinkContext {
    const LoadedCircuit& design;
    const ChipNamesByPart& names;
    LinkScope scope;
    std::string_view chip = {};  // the Chip scope's reference ("U5"); unused for Machine
};

// A link starting at spans[i]: in a Machine's manual a part (" pin N" after it), a run
// `U1`–`U5`, a pin or a Pin Group by name `U2.ENT`, `U10.1Q-4Q`, or a Net `C19`; in a chip's sheet
// one of its pins or Pin Groups.
struct ManualLink {
    std::vector<std::string> references;  // one part, or a run's parts in netlist order
    std::optional<PinSet> set;            // a pin or a Pin Group (P8m); references {its chip}
    std::optional<std::string> net;       // a Net link: no references
    std::size_t spansUsed = 1;            // a run: 3 (`U1`, "–", `U5`)
    std::size_t pinChars = 0;  // leading chars of spans[i + 1] that are " pin N"; rest is text
};
std::optional<ManualLink> LinkAt(std::span<const Span> spans, std::size_t i,
                                 const LinkContext& context);

}  // namespace bw
