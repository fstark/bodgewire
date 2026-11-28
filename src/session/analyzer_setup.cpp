#include "session/analyzer_setup.hpp"

#include <algorithm>
#include <format>
#include <string>
#include <utility>

namespace bw {

std::optional<AnalyzerSetup::GroupHit> AnalyzerSetup::groupHit(std::string_view reference,
                                                               PinIndex index) const {
    if (build_->machine == nullptr) {
        return std::nullopt;
    }
    const LoadedCircuit& design = build_->machine->designCircuit();
    const auto part = std::ranges::find(design.parts, reference, &LoadedPart::reference);
    const auto component = design.components.find(reference);
    if (part == design.parts.end() || component == design.components.end()) {
        return std::nullopt;
    }
    const auto names = names_.find(part->info->name);
    if (names == names_.end()) {
        return std::nullopt;
    }
    const std::string& name = component->second->pins()[index].name;
    for (const NamedPins& group : names->second.groups) {
        if (const auto bit = std::ranges::find(group.pins, name); bit != group.pins.end()) {
            return GroupHit{&group, static_cast<std::size_t>(bit - group.pins.begin())};
        }
    }
    return std::nullopt;
}

std::optional<PadLead> AnalyzerSetup::padLead(std::string_view reference,
                                              std::string_view pin) const {
    return build_->machine ? PadLeadOf(*build_->machine, reference, pin) : std::nullopt;
}

void AnalyzerSetup::bind(AnalyzerConsumer& consumer) {
    consumer_ = &consumer;
    configure();
}

void AnalyzerSetup::beforeRebuild() {
    const AnalyzerPhase now = phase();
    if (now != AnalyzerPhase::Armed && now != AnalyzerPhase::Filling) {
        config_.armed = false;  // the new consumer would re-arm a finished Capture
    }
}

void AnalyzerSetup::configure() {
    if (build_->machine == nullptr || consumer_ == nullptr) {
        return;
    }
    for (std::size_t c = 0; c < kChannels; ++c) {
        config_.nets[c] = clips_[c] ? PinNet(*build_->circuit, clips_[c]->reference, clips_[c]->pin)
                                    : std::nullopt;
        config_.labels[c] = clips_[c] ? clips_[c]->label : "";
    }
    consumer_->configure(*build_->runner, config_);
}

std::optional<std::size_t> AnalyzerSetup::clipOne(std::string_view reference,
                                                  std::string_view pin) {
    auto lead = padLead(reference, pin);
    if (!lead) {
        return std::nullopt;
    }
    if (const auto channel = clipAt(reference, lead->pin)) {
        return channel;
    }
    const auto free = std::ranges::find_if(clips_, [](const auto& c) { return !c; });
    if (free == clips_.end()) {
        return std::nullopt;
    }
    *free = std::move(*lead);
    const auto channel = static_cast<std::size_t>(free - clips_.begin());
    order_.push_back(channel);
    arm();
    return channel;
}

void AnalyzerSetup::unclipChannel(std::size_t channel) {
    leaveGroup(channel);
    clips_[channel].reset();
    std::erase(order_, channel);
    config_.settings.trigger[channel] = TriggerCondition::Any;  // a free Channel reads X
    configure();
}

std::optional<std::size_t> AnalyzerSetup::clipAt(std::string_view reference,
                                                 std::string_view pin) const {
    for (std::size_t c = 0; c < kChannels; ++c) {
        if (clips_[c] && clips_[c]->reference == reference && clips_[c]->pin == pin) {
            return c;
        }
    }
    return std::nullopt;
}

std::optional<PinSet> AnalyzerSetup::pinGroupOf(std::string_view reference,
                                                std::string_view pin) const {
    const auto lead = padLead(reference, pin);
    if (!lead) {
        return std::nullopt;
    }
    PinSet set{std::string(reference), {}, ""};
    // A resistor's, a capacitor's pad, or a pin in no Pin Group: the pin alone.
    if (const auto hit = lead->chip ? groupHit(reference, lead->index) : std::nullopt) {
        const auto component = build_->machine->designCircuit().components.find(reference);
        const auto pins = component->second->pins();
        for (const std::string& name : hit->group->pins) {
            // A name the Part lacks (a Datasheet failing its check): skipped.
            if (const auto p = std::ranges::find(pins, name, &PinSpec::name); p != pins.end()) {
                set.pins.push_back(std::to_string(p - pins.begin() + 1));
            }
        }
        if (set.pins.size() >= 2) {
            set.name = hit->group->name;
            return set;
        }
    }
    set.pins = {lead->pin};
    return set;
}

std::expected<ClipResult, std::string> AnalyzerSetup::clip(const PinSet& set) {
    std::vector<std::string> numbers;  // the set's pins by number, bit 0 first
    for (const std::string& pin : set.pins) {
        const auto lead = padLead(set.reference, pin);
        if (!lead) {
            return std::unexpected("no such pin");
        }
        numbers.push_back(lead->pin);
    }
    if (numbers.empty()) {
        return std::unexpected("no such pin");
    }
    if (numbers.size() == 1) {
        const auto channel = clipOne(set.reference, numbers.front());
        if (!channel) {
            return std::unexpected(std::format("all {} channels used", kChannels));
        }
        return ClipResult{*channel, std::nullopt};
    }
    std::string name = set.name.empty() ? set.reference : set.reference + " " + set.name;
    const auto needed = static_cast<std::size_t>(std::ranges::count_if(
        numbers, [&](const std::string& n) { return !clipAt(set.reference, n).has_value(); }));
    const auto free =
        static_cast<std::size_t>(std::ranges::count_if(clips_, [](const auto& c) { return !c; }));
    if (needed > free) {
        return std::unexpected(
            std::format("group {} needs {} channels, {} free", name, needed, free));
    }
    std::vector<std::size_t> channels;
    for (const std::string& number : numbers) {
        channels.push_back(*clipOne(set.reference, number));
    }
    for (const std::size_t channel : channels) {
        leaveGroup(channel);
    }
    const std::size_t first = channels.front();
    groups_.push_back({std::move(name), std::move(channels)});
    return ClipResult{first, groups_.size() - 1};
}

bool AnalyzerSetup::clipped(const PinSet& set) const {
    std::vector<std::size_t> channels;
    for (const std::string& pin : set.pins) {
        const auto lead = padLead(set.reference, pin);
        const auto channel = lead ? clipAt(set.reference, lead->pin) : std::nullopt;
        if (!channel) {
            return false;
        }
        channels.push_back(*channel);
    }
    if (channels.size() <= 1) {
        return channels.size() == 1;
    }
    const auto group = groupOf(channels.front());
    if (!group || groups_[*group].channels.size() != channels.size()) {
        return false;
    }
    const auto& members = groups_[*group].channels;
    return std::ranges::all_of(
        channels, [&](std::size_t c) { return std::ranges::find(members, c) != members.end(); });
}

void AnalyzerSetup::unclip(const PinSet& set) {
    for (const std::string& pin : set.pins) {
        const auto lead = padLead(set.reference, pin);
        if (const auto channel = lead ? clipAt(set.reference, lead->pin) : std::nullopt) {
            unclipChannel(*channel);
        }
    }
}

void AnalyzerSetup::unclip(const AnalyzerRow& row) {
    if (!row.group) {
        unclipChannel(row.channel);
        return;
    }
    const std::vector<std::size_t> channels = std::move(groups_[*row.group].channels);
    groups_.erase(groups_.begin() + static_cast<std::ptrdiff_t>(*row.group));
    for (const std::size_t channel : channels) {
        clips_[channel].reset();
        std::erase(order_, channel);
        config_.settings.trigger[channel] = TriggerCondition::Any;
    }
    configure();
}

std::optional<std::size_t> AnalyzerSetup::group(std::vector<std::size_t> channels) {
    if (channels.size() < 2) {
        return std::nullopt;
    }
    std::vector<std::pair<std::size_t, std::size_t>> bits;  // bit in the Pin Group, Channel
    const NamedPins* shared = nullptr;                      // the one Pin Group, if all share it
    bool one = true;
    for (const std::size_t channel : channels) {
        if (channel >= kChannels || !clips_[channel] ||
            std::ranges::count(channels, channel) != 1) {
            return std::nullopt;
        }
        const PadLead& clip = *clips_[channel];
        const auto hit = clip.chip ? groupHit(clip.reference, clip.index) : std::nullopt;
        one = one && hit && (shared == nullptr || hit->group == shared) &&
              clip.reference == clips_[channels.front()]->reference;
        if (hit) {
            shared = hit->group;
            bits.emplace_back(hit->bit, channel);
        }
    }
    if (one) {
        std::ranges::sort(bits);
        channels.clear();
        for (const auto& [bit, channel] : bits) {
            channels.push_back(channel);
        }
    } else {
        std::ranges::reverse(channels);  // given most significant first
    }
    for (const std::size_t channel : channels) {
        leaveGroup(channel);
    }
    int n = 1;
    while (std::ranges::any_of(
        groups_, [&](const ChannelGroup& g) { return g.name == std::format("group {}", n); })) {
        ++n;
    }
    groups_.push_back({std::format("group {}", n), std::move(channels), true});
    return groups_.size() - 1;
}

void AnalyzerSetup::ungroup(std::size_t group) {
    groups_.erase(groups_.begin() + static_cast<std::ptrdiff_t>(group));
}

bool AnalyzerSetup::setGroupTrigger(std::size_t group, std::string_view pattern) {
    const auto& channels = groups_[group].channels;
    const auto conditions = ParseBusPattern(pattern, channels.size());
    if (!conditions) {
        return false;
    }
    for (std::size_t b = 0; b < channels.size(); ++b) {
        config_.settings.trigger[channels[b]] = (*conditions)[b];
    }
    configure();
    return true;
}

std::string AnalyzerSetup::groupTrigger(std::size_t group) const {
    std::vector<TriggerCondition> conditions;
    for (const std::size_t channel : groups_[group].channels) {
        conditions.push_back(config_.settings.trigger[channel]);
    }
    return FormatBusPattern(conditions);
}

std::optional<std::size_t> AnalyzerSetup::groupOf(std::size_t channel) const {
    for (std::size_t g = 0; g < groups_.size(); ++g) {
        if (std::ranges::contains(groups_[g].channels, channel)) {
            return g;
        }
    }
    return std::nullopt;
}

void AnalyzerSetup::leaveGroup(std::size_t channel) {
    const auto group = groupOf(channel);
    if (!group) {
        return;
    }
    std::erase(groups_[*group].channels, channel);
    if (groups_[*group].channels.size() < 2) {
        groups_.erase(groups_.begin() + static_cast<std::ptrdiff_t>(*group));
    }
}

void AnalyzerSetup::setSettings(const AnalyzerSettings& settings) {
    config_.settings = settings;
    configure();
}

void AnalyzerSetup::arm() {
    ++config_.arms;
    config_.armed = true;
    configure();
}

void AnalyzerSetup::poweringOn() {
    if (!order_.empty()) {
        arm();
    }
}

std::vector<AnalyzerRow> AnalyzerSetup::rows() const {
    std::vector<AnalyzerRow> rows;
    std::vector<bool> met(groups_.size(), false);
    for (const std::size_t channel : order_) {
        const auto group = groupOf(channel);
        if (!group) {
            rows.push_back({std::nullopt, channel});
        } else if (!met[*group]) {
            met[*group] = true;
            rows.push_back({group, channel});
        }
    }
    return rows;
}

void AnalyzerSetup::move(std::size_t from, std::size_t to) {
    const std::vector<AnalyzerRow> before = rows();
    if (from >= before.size()) {
        return;
    }
    to = std::min(to, before.size() - 1);
    if (from == to) {
        return;
    }
    const auto channelsOf = [&](const AnalyzerRow& row) {
        return row.group ? groups_[*row.group].channels : std::vector{row.channel};
    };
    std::vector<std::vector<std::size_t>> blocks;  // each row's Channels in their order
    for (const AnalyzerRow& row : before) {
        std::vector<std::size_t> block;
        const std::vector<std::size_t> members = channelsOf(row);
        for (const std::size_t channel : order_) {
            if (std::ranges::contains(members, channel)) {
                block.push_back(channel);
            }
        }
        blocks.push_back(std::move(block));
    }
    std::vector<std::size_t> moved = std::move(blocks[from]);
    blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(from));
    blocks.insert(blocks.begin() + static_cast<std::ptrdiff_t>(to), std::move(moved));
    order_.clear();
    for (const auto& block : blocks) {
        order_.insert(order_.end(), block.begin(), block.end());
    }
}

const std::string& AnalyzerSetup::label(std::size_t channel) const {
    static const std::string kNone;
    return clips_[channel] ? clips_[channel]->label : kNone;
}

bool AnalyzerSetup::inCapture(const Capture& capture, std::span<const std::size_t> channels) const {
    return std::ranges::all_of(channels, [&](std::size_t c) {
        return clips_[c] && capture.labels[c] == clips_[c]->label;
    });
}

}  // namespace bw
