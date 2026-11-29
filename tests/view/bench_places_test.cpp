#include "view/bench_places.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace bw;

namespace {

// 1280 × 800: the main window's content above the shelf (padding 8, the shelf 64, spacing 4).
constexpr Extent kBench{1264, 716};

struct Box {
    float left, top, right, bottom;
};

Box Placed(BenchObject object, Extent size) {
    const Place place = DefaultPlace(object, kBench);
    const float left = place.x - place.pivotX * size.width;
    const float top = place.y - place.pivotY * size.height;
    return {left, top, left + size.width, top + size.height};
}

bool Inside(const Box& box) {
    return box.left >= 0 && box.top >= 0 && box.right <= kBench.width &&
           box.bottom <= kBench.height;
}

}  // namespace

TEST_CASE("bench places: every object at its first size lies inside the bench", "[view]") {
    for (const BenchObject instrument : {BenchObject::Analyzer, BenchObject::Scope}) {
        CHECK(Inside(Placed(instrument, NormalSize(instrument))));
        CHECK(Inside(Placed(instrument, MinimalSize(instrument))));
    }
    CHECK(Inside(Placed(BenchObject::Tv, FirstSize(BenchObject::Tv, kBench))));
    CHECK(Inside(Placed(BenchObject::Knob, FirstSize(BenchObject::Knob, kBench, 1, 2))));
    // The BW-2001's chiclets, the typewriter's keys, the ZX80's membrane.
    for (const float aspect : {0.36f, 0.43f, 0.54f}) {
        CHECK(Inside(
            Placed(BenchObject::Keyboard, FirstSize(BenchObject::Keyboard, kBench, aspect))));
    }
    for (const BenchObject window : {BenchObject::Manual, BenchObject::Brief, BenchObject::Debug}) {
        CHECK(Inside(Placed(window, FirstSize(window, kBench))));
    }
}

TEST_CASE(
    "bench places: the TV top right, the keyboard under it, the instruments along the bottom, "
    "the view buttons' lane left free",
    "[view]") {
    const Box tv = Placed(BenchObject::Tv, FirstSize(BenchObject::Tv, kBench));
    CHECK(tv.right == Catch::Approx(kBench.width - kBenchMargin));
    CHECK(tv.top == Catch::Approx(kBenchMargin));
    const Box keyboard =
        Placed(BenchObject::Keyboard, FirstSize(BenchObject::Keyboard, kBench, 0.36f));
    CHECK(keyboard.top > tv.bottom);
    CHECK(keyboard.right == Catch::Approx(tv.right - kViewLane));

    const Box scope = Placed(BenchObject::Scope, MinimalSize(BenchObject::Scope));
    CHECK((scope.left + scope.right) / 2 == Catch::Approx(kBench.width / 2));
    const Box analyzer = Placed(BenchObject::Analyzer, NormalSize(BenchObject::Analyzer));
    CHECK(analyzer.left == Catch::Approx(kBenchMargin));
    CHECK(analyzer.bottom == Catch::Approx(kBench.height - kBenchMargin));

    // The brief at the top centre clear of the TV.
    const Box brief = Placed(BenchObject::Brief, FirstSize(BenchObject::Brief, kBench));
    CHECK((brief.left + brief.right) / 2 == Catch::Approx(kBench.width / 2));
    CHECK(brief.right < tv.left);

    const Box knob = Placed(BenchObject::Knob, FirstSize(BenchObject::Knob, kBench, 1, 1));
    CHECK(knob.left == Catch::Approx(kBenchMargin));
    CHECK(knob.top == Catch::Approx(kBenchMargin));
}

TEST_CASE("bench places: a keyboard keeps its first width when it fits, narrows when not",
          "[view]") {
    CHECK(FirstSize(BenchObject::Keyboard, kBench, 0.36f).width ==
          Catch::Approx(kKeyboardFirstWidth));
    const Extent membrane = FirstSize(BenchObject::Keyboard, kBench, 0.54f);
    CHECK(membrane.width < kKeyboardFirstWidth);
    CHECK(membrane.height == Catch::Approx(membrane.width * 0.54f));
}

TEST_CASE("bench places: the size button goes to the preset further away", "[view]") {
    const Extent minimal{240, 150}, normal{320, 200};
    const auto same = [](Extent a, Extent b) { return a.width == b.width && a.height == b.height; };
    CHECK(same(NextPreset(normal, minimal, normal), minimal));
    CHECK(same(NextPreset(minimal, minimal, normal), normal));
    CHECK(same(NextPreset({310, 190}, minimal, normal), minimal));  // near normal
    CHECK(same(NextPreset({250, 150}, minimal, normal), normal));   // near minimal
    CHECK(same(NextPreset({600, 400}, minimal, normal), minimal));  // larger than both
}

TEST_CASE("bench places: on the bench the size button goes round minimal, normal, full", "[view]") {
    const Extent minimal{240, 150}, normal{320, 220};
    const auto same = [](Extent a, Extent b) { return a.width == b.width && a.height == b.height; };
    CHECK(same(NextPreset(minimal, minimal, normal, kBench), normal));
    CHECK(same(NextPreset(normal, minimal, normal, kBench), kBench));
    CHECK(same(NextPreset(kBench, minimal, normal, kBench), minimal));
    // From a size between two: as from the nearer one.
    CHECK(same(NextPreset({300, 200}, minimal, normal, kBench), kBench));
    CHECK(same(NextPreset({900, 600}, minimal, normal, kBench), minimal));
}

TEST_CASE("bench places: an object fills the bench, one that keeps its proportions inside it",
          "[view]") {
    const Extent free = FillBench(kBench);
    CHECK(free.width == Catch::Approx(kBench.width));
    CHECK(free.height == Catch::Approx(kBench.height));
    const Extent tv = FillBench(kBench, kTvAspect);  // by the height
    CHECK(tv.height == Catch::Approx(kBench.height));
    CHECK(tv.width == Catch::Approx(kBench.height / kTvAspect));
    const Extent keyboard = FillBench(kBench, 0.36f);  // by the width
    CHECK(keyboard.width == Catch::Approx(kBench.width));
    CHECK(keyboard.height == Catch::Approx(kBench.width * 0.36f));
}

TEST_CASE("bench places: a popped-out object goes right of the main window, its top kept",
          "[view]") {
    const Area display{0, 25, 2560, 1390};
    const Area main{200, 100, 1280, 800};
    const auto place = BesidePlace({300, 400, 600, 500}, main, std::span(&display, 1));
    REQUIRE(place);
    CHECK(place->x == Catch::Approx(200 + 1280 + kBenchMargin));
    CHECK(place->y == Catch::Approx(400));
    CHECK(place->width == Catch::Approx(600));
    CHECK(place->height == Catch::Approx(500));
}

TEST_CASE("bench places: left of the main window when the right has no room", "[view]") {
    const Area display{0, 25, 2560, 1390};
    const auto place =
        BesidePlace({1500, 200, 600, 500}, {1000, 100, 1280, 800}, std::span(&display, 1));
    REQUIRE(place);
    CHECK(place->x == Catch::Approx(1000 - kBenchMargin - 600));
    CHECK(place->y == Catch::Approx(200));
}

TEST_CASE("bench places: no room either side, the object stays where it was", "[view]") {
    const Area display{0, 25, 1512, 957};
    CHECK_FALSE(BesidePlace({300, 200, 600, 500}, {100, 60, 1280, 800}, std::span(&display, 1)));
    // Too tall for the display beside it.
    const Area wide{0, 0, 3000, 400};
    CHECK_FALSE(BesidePlace({300, 0, 600, 500}, {100, 0, 1280, 400}, std::span(&wide, 1)));
}

TEST_CASE("bench places: a popped-out object goes on a second display right of the first",
          "[view]") {
    const Area displays[] = {{0, 25, 1512, 957}, {1512, 0, 1920, 1080}};
    const auto place = BesidePlace({300, 200, 600, 500}, {100, 60, 1400, 800}, displays);
    REQUIRE(place);
    CHECK(place->x == Catch::Approx(100 + 1400 + kBenchMargin));
    CHECK(place->y == Catch::Approx(200));
}

namespace {

// P8p: A holds the main window, B to its right.
constexpr Area kA{0, 0, 1440, 900};
constexpr Area kB{1440, 0, 1920, 1080};
constexpr Area kMain{0, 25, 1440, 875};
constexpr Area kTv{1000, 16, 440, 422};
constexpr Area kBinder{20, 210, 600, 500};
constexpr Area kKeyboard{500, 470, 640, 230};

}  // namespace

TEST_CASE("bench places: side by side outward, 16 px apart, tops kept", "[view]") {
    const Area displays[] = {kA, kB};
    const Area objects[] = {kTv, kBinder, kKeyboard};
    const std::vector<Area> placed = SideBySide(objects, {}, kMain, displays);
    REQUIRE(placed.size() == 3);
    CHECK(placed[0] == Area{1456, 16, 440, 422});
    CHECK(placed[1] == Area{1912, 210, 600, 500});
    CHECK(placed[2] == Area{2528, 470, 640, 230});
}

TEST_CASE("bench places: one that does not fit goes on the next display", "[view]") {
    const Area displays[] = {{2440, 0, 1920, 1080}, kA, {1440, 0, 1000, 1080}};  // any order
    const Area objects[] = {kTv, kBinder, kKeyboard};
    const std::vector<Area> placed = SideBySide(objects, {}, kMain, displays);
    CHECK(placed[0].x == 1456);
    CHECK(placed[1].x == 2440);  // past B's edge at 2512
    CHECK(placed[2].x == 3056);
}

TEST_CASE("bench places: left of the main window when the right is full", "[view]") {
    const Area displays[] = {kA, {-1920, 0, 1920, 1080}};
    const Area objects[] = {kTv, kBinder};
    const std::vector<Area> placed = SideBySide(objects, {}, kMain, displays);
    CHECK(placed[0] == Area{-456, 16, 440, 422});
    CHECK(placed[1] == Area{-1072, 210, 600, 500});
}

TEST_CASE("bench places: past the desktop windows already out", "[view]") {
    const Area displays[] = {kA, kB};
    const Area already[] = {{1456, 16, 440, 422}, {200, 300, 600, 500}};  // the second on the bench
    const Area scope{300, 180, 680, 520};
    const std::vector<Area> placed = SideBySide(std::span(&scope, 1), already, kMain, displays);
    CHECK(placed[0] == Area{1912, 180, 680, 520});
}

TEST_CASE("bench places: no room anywhere, it stays", "[view]") {
    const std::vector<Area> placed = SideBySide(std::span(&kTv, 1), {}, kMain, std::span(&kA, 1));
    CHECK(placed[0] == kTv);
    // Too tall for the display beside it.
    const Area wide{0, 0, 3000, 400};
    const Area tall{300, 0, 600, 500};
    CHECK(SideBySide(std::span(&tall, 1), {}, {100, 0, 1280, 400}, std::span(&wide, 1))[0] == tall);
}

TEST_CASE("bench places: beside, moved up to fit the display's bottom", "[view]") {
    const Area display{0, 25, 2560, 1390};
    const Area object{300, 1100, 600, 500};
    const auto placed =
        SideBySide(std::span(&object, 1), {}, {200, 100, 1280, 800}, std::span(&display, 1));
    CHECK(placed[0].x == Catch::Approx(200 + 1280 + kBenchMargin));
    CHECK(placed[0].y == Catch::Approx(25 + 1390 - 500));
}

TEST_CASE("bench places: a saved place on a display is kept", "[view]") {
    const Area displays[] = {kA, kB};
    CHECK(OnADisplay({2000, 100, 440, 422}, displays) == Area{2000, 100, 440, 422});
    CHECK(OnADisplay({2000, 100, 440, 422}, {}) == Area{2000, 100, 440, 422});  // none known
}

TEST_CASE("bench places: across two displays, on the one holding most of it", "[view]") {
    const Area displays[] = {kA, kB};
    CHECK(OnADisplay({1300, 100, 440, 422}, displays) == Area{1440, 100, 440, 422});
    CHECK(OnADisplay({1100, 100, 440, 422}, displays) == Area{1000, 100, 440, 422});
}

TEST_CASE("bench places: on a display gone, on the nearest", "[view]") {
    const Area displays[] = {kA, kB};
    CHECK(OnADisplay({4000, 100, 440, 422}, displays) == Area{2920, 100, 440, 422});
    CHECK(OnADisplay({-3000, 900, 440, 422}, displays) == Area{0, 478, 440, 422});
}

TEST_CASE("bench places: larger than its display, shrunk in proportion", "[view]") {
    const Area displays[] = {kA, kB};
    CHECK(OnADisplay({1440, 0, 2400, 1200}, displays) == Area{1440, 0, 1920, 960});
}

TEST_CASE("bench places: back on the bench, a size kept or shrunk in proportion", "[view]") {
    const Extent fits = FitBench({600, 500}, kBench);
    CHECK(fits.width == Catch::Approx(600));
    CHECK(fits.height == Catch::Approx(500));
    const Extent wide = FitBench({2000, 1000}, kBench);  // by the width
    CHECK(wide.width == Catch::Approx(1264));
    CHECK(wide.height == Catch::Approx(632));
    const Extent tall = FitBench({800, 1432}, kBench);  // by the height
    CHECK(tall.width == Catch::Approx(400));
    CHECK(tall.height == Catch::Approx(716));
}

TEST_CASE("bench places: on a display further left, at its edge nearest the main window",
          "[view]") {
    // The laptop's display, and one up and to the left whose right edge is the laptop's left.
    const Area displays[] = {{0, 33, 1512, 949}, {-3008, -1114, 3008, 1662}};
    const Area object{140, 331, 600, 500};
    const auto placed = SideBySide(std::span(&object, 1), {}, {116, 107, 1280, 800}, displays);
    CHECK(placed[0].x == Catch::Approx(-600));
    CHECK(placed[0].y == Catch::Approx(-1114 + 1662 - 500));
}

TEST_CASE("bench places: popped back in, where it was, moved inside the bench", "[view]") {
    const Place inside = ReturnPlace({300, 200}, {400, 300}, kBench);
    CHECK(inside.x == Catch::Approx(300));
    CHECK(inside.y == Catch::Approx(200));
    // Past the right and bottom edges (the bench shrank since): moved in to the margin.
    const Place past = ReturnPlace({1200, 700}, {400, 300}, kBench);
    CHECK(past.x == Catch::Approx(kBench.width - kBenchMargin - 400));
    CHECK(past.y == Catch::Approx(kBench.height - kBenchMargin - 300));
    const Place before = ReturnPlace({-50, 2}, {400, 300}, kBench);
    CHECK(before.x == Catch::Approx(kBenchMargin));
    CHECK(before.y == Catch::Approx(kBenchMargin));
    // As wide as the bench: centred on that side.
    const Place wide = ReturnPlace({500, 100}, {kBench.width, 300}, kBench);
    CHECK(wide.x == Catch::Approx(0));
    CHECK(wide.y == Catch::Approx(100));
}
