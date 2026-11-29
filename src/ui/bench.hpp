#pragma once

#include <optional>
#include <vector>

#include <imgui.h>

#include "view/bench_places.hpp"
#include "view/settings.hpp"

namespace bw {

// The gold of what has the focus: the tool or instrument a click on a pin goes to (P6c); only
// that (P6o: the keys always go to the Machine).
inline constexpr ImU32 kFocusGold = IM_COL32(255, 196, 40, 255);

// The bench in screen coordinates: the main window's content above the shelf, where the Board is
// drawn and the equipment comes out (P6d).
struct BenchRect {
    ImVec2 min, max;
    Extent extent() const { return {max.x - min.x, max.y - min.y}; }
};
BenchRect BenchArea();

// Before Begin: on the bench (locked to the main window, clipped at its edge) or, On the desktop
// (P8p), in its own desktop window. Its first show on a bench, or after a switch: in the app
// where it was on the bench before it left it, else at its default place and `first` its size,
// shrunk in proportion on a bench smaller than it (P8f); on the desktop at its saved place kept on
// a display, else beside the main window (PlaceOnDesktop). After that where and as large as the
// player left it, unless a fill moved it.
void PlaceNext(BenchObject object, ImVec2 first);
// Before Begin: height = width * aspect, at least `minWidth` wide (a case keeps its proportions).
void KeepAspect(float aspect, float minWidth);
// A case's put-away mark, last before End: a circled × in the window's top-right corner, always
// seen, brighter when hovered; its item the corner's 40 px (P8f). True when clicked.
bool CaseClose(float inset = 6);
// Inside a window, before drawing with a font other than the current one straight into a draw
// list (the keycap legends): baked at the window's pixel density, as PushFont does for the current
// font, else ImGui bakes it at 1x and a Retina display shows it blurred (P6l).
void SharpFont(ImFont* font);

// Where the bench's objects open (P8p), for the run (a fresh bench keeps it). WindowsModeNow is
// App, whatever was set, where there are no desktop windows (ImGuiConfigFlags_ViewportsEnable
// off: the web build, --one-window, Wayland, where ImGui clears it at the first NewFrame).
void SetWindowsMode(WindowsMode mode);
WindowsMode WindowsModeNow();
// The run's saved desktop places, read at an object's first show and written by KeepPlaces; set
// after each ResetBench.
void SetSettings(Settings* settings);
// The Settings card's change (P8p): SetWindowsMode(mode), and every object comes to its first
// show again (PlaceNext): one out at once from the next frame, one away when it next comes out.
void SwitchWindows(WindowsMode mode);
// Last in the frame, before Render: a desktop window the player moved or resized (no mouse button
// down, not placed by the bench in its last two frames) has its place copied into the settings.
// True when one changed (the caller saves).
bool KeepPlaces();
// The windows on the desktop now, outside the main window (the objects, torn-out pages; not
// tooltips, popups or children), and those placed there for the next frame.
std::vector<Area> DesktopAreas();
// Where a window going to the desktop with no saved place goes (SideBySide past DesktopAreas),
// counted in DesktopAreas from then on. `from`: its area on the bench, screen px.
Area PlaceOnDesktop(Area from);
// The main window's area and the displays' work areas, desktop px.
Area MainArea();
std::vector<Area> Displays();

// P6j, P8p: true while `object` is in its own desktop window (On the desktop, LeavesBench).
bool PoppedOut(BenchObject object);
// In the app: the bench filled with `object`, or back where it was (P8f; P8p on every build).
// On the desktop: nothing. `window`: its Begin name.
void ToggleFill(BenchObject object, const char* window);
// Inside a window, last before End: a double-click on its drag zone (its title bar, or its own
// body off every control: where a drag moves it; not inside a child, a binder's page) fills the
// bench, or back, as a double-click on its shelf drawing does. Every object that LeavesBench
// calls it each frame: it also tells the bench which window is the object's.
void FillOnDoubleClick(BenchObject object);
// Inside `object`'s window: it fills the bench from the next frame (an Instrument's full size).
void FillBenchWith(BenchObject object);
// Back where it was before it filled the bench, `size` its size there (nullopt: the one it
// had); nothing for an object that does not fill it.
void Unfill(BenchObject object, std::optional<Extent> size = std::nullopt);
bool Filled(BenchObject object);
// Before Begin of a window that never leaves the bench (the main one, the brief).
void OnBench();
// A fresh bench (P7a): nothing popped out, no place remembered; first in each bench.
void ResetBench();

}  // namespace bw
