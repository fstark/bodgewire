#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace bw {

// The objects bw_ui places on the bench (P6d): the equipment, and the brief and Debug windows.
enum class BenchObject : std::uint8_t {
    Tv,
    Keyboard,
    Knob,
    Analyzer,
    Scope,
    Manual,
    Brief,
    Debug
};
inline constexpr std::size_t kBenchObjects = static_cast<std::size_t>(BenchObject::Debug) + 1;

struct Extent {
    float width = 0, height = 0;
};

// The window's pivot (0..1 of its size) goes to (x, y): pivot (1, 0) puts its top-right corner
// there. Logical px in the bench area (the work area above the shelf), origin at its top left.
struct Place {
    float x = 0, y = 0, pivotX = 0, pivotY = 0;
};

inline constexpr float kBenchMargin = 16;
// The Board's view buttons stand in a column at the bench's bottom right (P8f): the objects whose
// place is on that side (the keyboard) leave its lane free.
inline constexpr float kViewLane = 52;
// The TV case's height for its width: a small 1970s monitor's, near square (P6f).
inline constexpr float kTvAspect = 0.96f;
inline constexpr float kTvFirstWidth = 440;
inline constexpr float kKeyboardFirstWidth = 640;
inline constexpr Extent kKnobBox{140, 184};  // one paddle controller, its keys printed (P6g)

// Where an object comes out, every time (UX_DESIGN: muscle memory).
Place DefaultPlace(BenchObject object, Extent bench);
// The first size of an object that is not an instrument: the TV's and the knob's (`count`
// paddles side by side) from their constants; the keyboard kKeyboardFirstWidth wide, narrowed
// until it fits between its place and the bench's bottom margin (`aspect`: height / width); the
// manuals, brief and Debug windows' fixed sizes.
Extent FirstSize(BenchObject object, Extent bench, float aspect = 1, int count = 1);
// The instruments' two presets (Analyzer, Scope); the first size is the normal one.
Extent NormalSize(BenchObject instrument);
Extent MinimalSize(BenchObject instrument);
// The size button of an instrument in its own desktop window: the preset further from `current`
// (by the two sides' distances summed).
Extent NextPreset(Extent current, Extent minimal, Extent normal);
// The size button on the bench (P8f): the preset after the one nearest `current`, round minimal,
// normal, full (the bench's).
Extent NextPreset(Extent current, Extent minimal, Extent normal, Extent full);
// What fills the bench (P8f): the bench itself; with `aspect` (height / width, an object that
// keeps its proportions) the largest of that shape inside it.
Extent FillBench(Extent bench, std::optional<float> aspect = std::nullopt);

// A rectangle in desktop logical px (ImGui's coordinates with viewports on), top left (P6j).
struct Area {
    float x = 0, y = 0, width = 0, height = 0;
    bool operator==(const Area&) const = default;
};
// Where an object popped out of the main window goes (P6j): right of `main` with kBenchMargin
// between, else left of it, on the first display (each its work area) that holds the whole
// object there; on a display further away, at its edge nearest the main window; its top where it
// was, moved to fit that display's height. nullopt when neither side fits any display (it stays
// where it was).
std::optional<Area> BesidePlace(Area object, Area main, std::span<const Area> displays);
// Whether `object` can be in a desktop window (P8p): every object but the Brief and Debug.
bool LeavesBench(BenchObject object);
// Where objects going to the desktop with no saved place go (P8p; BesidePlace for one), in the
// order given, beside the main window side by side outward: right of `main`, kBenchMargin past
// it and past the last placed on that side, on the first display from there (by x) that holds
// the whole object; else left of `main` the same way, mirrored; its top kept, moved to fit that
// display's height. An object neither side fits stays where it is (its own area). `already`:
// the desktop windows out; those right of `main` (x at least its right edge) or left of it
// (right edge at most its x) push the first place out on that side. `displays`: work areas.
// One result per object.
std::vector<Area> SideBySide(std::span<const Area> objects, std::span<const Area> already,
                             Area main, std::span<const Area> displays);
// A saved place as it will be shown (P8p): as is when one display holds it whole; else on the
// display holding most of it, else (on none: a display unplugged) the nearest display by the
// centres' distance; shrunk in proportion to fit that display, then moved just enough to lie
// inside it. As is when there are no displays.
Area OnADisplay(Area place, std::span<const Area> displays);
// A size back on the bench: as is when it fits `bench`, else shrunk in proportion to fit.
Extent FitBench(Extent size, Extent bench);
// Where an object popped back in goes (P6o): its top left at `offset` (x, y; no pivot), where it
// was on the bench before it popped out, moved just enough that `size` lies inside `bench` at
// least kBenchMargin from its edges; centred on a side where it is too large for that margin.
Place ReturnPlace(Place offset, Extent size, Extent bench);

}  // namespace bw
