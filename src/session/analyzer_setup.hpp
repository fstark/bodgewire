#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "instruments/logic_analyzer.hpp"
#include "parts/catalogue.hpp"
#include "runner/analyzer_consumer.hpp"
#include "session/leads.hpp"

namespace bw {

// Analyzer Channels read as one Bus value.
struct ChannelGroup {
    std::string name;                   // "U1 A0-A15"; hand-made: "group 1"
    std::vector<std::size_t> channels;  // bit 0 first
    bool hand = false;                  // made by GROUP, not from a Pin Group (P8l)
};

// One row of the analyzer's screen (P8i): a Channel Group, or a Clip in none.
struct AnalyzerRow {
    std::optional<std::size_t> group;  // index into groups()
    std::size_t channel = 0;           // a loose Clip's Channel; a group's first in the order
};

struct ClipResult {
    std::size_t first;                 // the Channel of the set's first pin (bit 0)
    std::optional<std::size_t> group;  // its Channel Group; nullopt for one pin
};

// The Logic Analyzer as the player set it up (Session::analyzer()): its Clips, Channel Groups and
// settings, kept across rebuilds; each build's AnalyzerConsumer configured from them. Without a
// Machine, nothing can be clipped.
class AnalyzerSetup {
public:
    explicit AnalyzerSetup(const SessionBuild& build) : build_(&build) {}

    // The Pin Group holding the pin (by number or name), named as its Datasheet names it (P8l,
    // P8m: setNames), its pins by number in bit order; the pin alone (name "") when in none, on a
    // passive Part or with no names set. nullopt: no Machine, or no such pin.
    std::optional<PinSet> pinGroupOf(std::string_view reference, std::string_view pin) const;
    // The set's pins (P8m), each to the lowest free Channel in order; several make one Channel
    // Group named "REF name", those clipped already moved into it. A new Clip arms (P8i): its
    // lane is empty until a Capture has it. Errors (reason text): no Machine or an unknown pin,
    // not enough free Channels.
    std::expected<ClipResult, std::string> clip(const PinSet& set);
    // Clipped as the set names it: its one pin clipped; several, one Channel Group of exactly them.
    bool clipped(const PinSet& set) const;
    void unclip(const PinSet& set);       // each of its pins that is clipped
    void unclip(const AnalyzerRow& row);  // a Clip (leaving its group), or a group's every member
    std::optional<std::size_t> clipAt(std::string_view reference, std::string_view pin) const;
    std::span<const std::optional<PadLead>, kChannels> clips() const { return clips_; }
    std::optional<NetId> net(std::size_t channel) const { return config_.nets[channel]; }
    // Hand grouping of at least 2 clipped Channels, taken out of their groups; in bit order when
    // all are one chip's pins of one Pin Group, else as given (first = most significant).
    // nullopt: fewer than 2, or a free Channel.
    std::optional<std::size_t> group(std::vector<std::size_t> channels);
    void ungroup(std::size_t group);  // members stay clipped with their conditions
    // Sets each member's condition from a bus pattern (ParseBusPattern); false: refused.
    bool setGroupTrigger(std::size_t group, std::string_view pattern);
    std::string groupTrigger(std::size_t group) const;  // FormatBusPattern of the members
    std::span<const ChannelGroup> groups() const { return groups_; }
    std::optional<std::size_t> groupOf(std::size_t channel) const;
    // The rows top to bottom (P8i): each clipped Channel in the order clipped (a Clip goes at the
    // bottom, an unclip closes its gap), a group's row where its first member is; kept across
    // rebuilds.
    std::vector<AnalyzerRow> rows() const;
    // The row at place `from` moved to place `to` (clamped), the others closing up; a group's
    // members move together.
    void move(std::size_t from, std::size_t to);
    const std::string& label(std::size_t channel) const;  // the Clip's label; "" if free
    // Whether `capture` recorded these Channels' present Clips: each one's label the same (P8i: a
    // Channel freed and clipped elsewhere is not what the Capture holds).
    bool inCapture(const Capture& capture, std::span<const std::size_t> channels) const;
    // A power-on (Session::powerOn, before the runner's): arms when something is clipped (P8i).
    void poweringOn();
    // The Datasheets' names of the Machine's Parts (P8m: their Pin Groups), by Part name; no Pin
    // Groups until set.
    void setNames(ChipNamesByPart names) { names_ = std::move(names); }

    void setSettings(const AnalyzerSettings& settings);
    const AnalyzerSettings& settings() const { return config_.settings; }
    void arm();
    AnalyzerPhase phase() const { return consumer_->phase(); }
    TripleBuffer<Capture>& captures() { return consumer_->captures(); }  // replaced on rebuild

private:
    friend class Session;                   // its builds
    void bind(AnalyzerConsumer& consumer);  // a new build: its consumer, configured
    void beforeRebuild();  // a finished Capture is not re-armed by the next consumer
    std::optional<PadLead> padLead(std::string_view reference, std::string_view pin) const;
    std::optional<std::size_t> clipOne(std::string_view reference, std::string_view pin);
    void unclipChannel(std::size_t channel);
    void configure();                      // config_ with this build's Nets, to the consumer
    void leaveGroup(std::size_t channel);  // a group left with one member is erased
    // The Pin Group holding `reference`'s pin `index` (pin number - 1) and the pin's bit in it;
    // nullopt for a passive Part, a pin in none, or no groups.
    struct GroupHit {
        const NamedPins* group;
        std::size_t bit;
    };
    std::optional<GroupHit> groupHit(std::string_view reference, PinIndex index) const;

    const SessionBuild* build_;
    AnalyzerConsumer* consumer_ = nullptr;
    std::array<std::optional<PadLead>, kChannels> clips_;
    std::vector<std::size_t> order_;    // the clipped Channels, top to bottom (P8i)
    std::vector<ChannelGroup> groups_;  // disjoint; erasing one renumbers the later ones
    AnalyzerConfig config_;             // nets filled per build
    ChipNamesByPart names_;             // P8m
};

}  // namespace bw
