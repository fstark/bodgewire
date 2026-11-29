#include "view/settings.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace bw;

TEST_CASE("settings: the file's lines written and read back", "[view]") {
    Settings settings;
    settings.readingSize = 20;
    settings.windows = WindowsMode::Desktop;
    settings.places[static_cast<std::size_t>(BenchObject::Tv)] = Area{1456, 16, 440, 422};
    settings.places[static_cast<std::size_t>(BenchObject::Scope)] = Area{-1200, 40, 680, 520};
    const std::string text = SettingsText(settings);
    CHECK(text == "# Bodgewire settings\ntext-size 20\nwindows desktop\nplace tv 1456 16 440 422\n"
                  "place scope -1200 40 680 520\n");
    CHECK(ParseSettings(text) == settings);
    CHECK(ParseSettings("  text-size   24  \r\n  windows app\r\n").readingSize == 24);
    CHECK(SettingsText(Settings{}) == "# Bodgewire settings\ntext-size 16\nwindows app\n");
}

TEST_CASE("settings: unknown and bad lines skipped, the rest kept", "[view]") {
    const Settings settings = ParseSettings(
        "text-size 20\ntext-size 17\ntext-size 20px\ntext-size\nwindows desktop\n"
        "windows sideways\nplace brief 1 2 3 4\nplace tv 1 2 0 4\nplace tv 1 2 x 4\n"
        "place knob 10 20 140 184\nplace knob 1 2\ncolour red\n# place scope 1 2 3 4\n");
    CHECK(settings.readingSize == 20);
    CHECK(settings.windows == WindowsMode::Desktop);
    CHECK(settings.places[static_cast<std::size_t>(BenchObject::Knob)] == Area{10, 20, 140, 184});
    CHECK_FALSE(settings.places[static_cast<std::size_t>(BenchObject::Tv)].has_value());
    CHECK_FALSE(settings.places[static_cast<std::size_t>(BenchObject::Brief)].has_value());
    CHECK_FALSE(settings.places[static_cast<std::size_t>(BenchObject::Scope)].has_value());
}

TEST_CASE("settings: no file is the defaults", "[view]") {
    const Settings settings = ParseSettings("");
    CHECK(settings.readingSize == 16);
    CHECK(settings.windows == WindowsMode::App);
    CHECK(settings == Settings{});
    CHECK(ParseSettings("# Bodgewire settings\n") == Settings{});
}
