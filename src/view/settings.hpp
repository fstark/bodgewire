#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "view/bench_places.hpp"
#include "view/reading_size.hpp"

namespace bw {

// Where the bench's objects open (P8p): on the bench, or each in a desktop window of its own.
enum class WindowsMode : std::uint8_t { App, Desktop };

// The player's settings (settings.txt beside the Progress; localStorage["bodgewire.settings"] on
// the web): the pages' reading size (2026-11-27), where the bench's objects open (P8p), and each
// object's saved desktop place (P8p), in desktop logical px; none for the Brief and Debug.
struct Settings {
    int readingSize = kReadingSizes.front();
    WindowsMode windows = WindowsMode::App;
    std::array<std::optional<Area>, kBenchObjects> places{};
    bool operator==(const Settings&) const = default;
};

// "# Bodgewire settings", "text-size 20", "windows desktop", then one "place tv 1456 16 440 422"
// a saved place (x y width height, whole px), objects in BenchObject order.
std::string SettingsText(const Settings& settings);
// Never fails: blank and '#' lines, unknown lines, and a bad value skipped (that line only: the
// default stays, or the place unsaved); the last of a repeated line wins.
Settings ParseSettings(std::string_view text);

// The objects' names in the file and on the command line (`--away`): manual, tv, keyboard, knob,
// analyzer, scope. nullopt for another name.
std::optional<BenchObject> ObjectNamed(std::string_view name);
std::string_view ObjectName(BenchObject object);  // "" for the Brief and Debug

}  // namespace bw
