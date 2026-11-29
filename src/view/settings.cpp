#include "view/settings.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <system_error>
#include <utility>
#include <vector>

#include "text/text.hpp"

namespace bw {

namespace {

constexpr std::array<std::pair<std::string_view, BenchObject>, 6> kObjects{{
    {"manual", BenchObject::Manual},
    {"tv", BenchObject::Tv},
    {"keyboard", BenchObject::Keyboard},
    {"knob", BenchObject::Knob},
    {"analyzer", BenchObject::Analyzer},
    {"scope", BenchObject::Scope},
}};

std::optional<int> Whole(std::string_view word) {
    int value = 0;
    const auto [end, error] = std::from_chars(word.data(), word.data() + word.size(), value);
    if (error != std::errc{} || end != word.data() + word.size()) {
        return std::nullopt;
    }
    return value;
}

int Rounded(float value) { return static_cast<int>(std::lround(value)); }

}  // namespace

std::optional<BenchObject> ObjectNamed(std::string_view name) {
    const auto it =
        std::ranges::find(kObjects, name, &std::pair<std::string_view, BenchObject>::first);
    return it != kObjects.end() ? std::optional(it->second) : std::nullopt;
}

std::string_view ObjectName(BenchObject object) {
    const auto it =
        std::ranges::find(kObjects, object, &std::pair<std::string_view, BenchObject>::second);
    return it != kObjects.end() ? it->first : std::string_view{};
}

std::string SettingsText(const Settings& settings) {
    std::string text =
        std::format("# Bodgewire settings\ntext-size {}\nwindows {}\n", settings.readingSize,
                    settings.windows == WindowsMode::Desktop ? "desktop" : "app");
    for (std::size_t i = 0; i < kBenchObjects; ++i) {
        const auto object = static_cast<BenchObject>(i);
        const std::optional<Area>& place = settings.places[i];
        if (place && !ObjectName(object).empty()) {
            text += std::format("place {} {} {} {} {}\n", ObjectName(object), Rounded(place->x),
                                Rounded(place->y), Rounded(place->width), Rounded(place->height));
        }
    }
    return text;
}

Settings ParseSettings(std::string_view text) {
    Settings settings;
    for (const std::string_view line : Split(text, '\n')) {
        const std::vector<std::string_view> words = SplitWords(Trim(line));
        if (words.empty() || words[0].starts_with('#')) {
            continue;
        }
        if (words[0] == "text-size" && words.size() == 2) {
            if (const auto size = Whole(words[1]); size && IsReadingSize(*size)) {
                settings.readingSize = *size;
            }
        } else if (words[0] == "windows" && words.size() == 2) {
            if (words[1] == "app") {
                settings.windows = WindowsMode::App;
            } else if (words[1] == "desktop") {
                settings.windows = WindowsMode::Desktop;
            }
        } else if (words[0] == "place" && words.size() == 6) {
            const auto object = ObjectNamed(words[1]);
            const auto x = Whole(words[2]), y = Whole(words[3]);
            const auto width = Whole(words[4]), height = Whole(words[5]);
            if (object && x && y && width && height && *width >= 1 && *height >= 1) {
                settings.places[static_cast<std::size_t>(*object)] =
                    Area{static_cast<float>(*x), static_cast<float>(*y), static_cast<float>(*width),
                         static_cast<float>(*height)};
            }
        }
    }
    return settings;
}

}  // namespace bw
