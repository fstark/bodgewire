#include "ui/bench.hpp"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <optional>
#include <span>
#include <vector>

#include <imgui_internal.h>

#include "ui/shelf.hpp"

namespace bw {

namespace {

constexpr float kCloseSize = 22;  // the disc (P8f: 14, and faint until hovered)
constexpr float kCloseHit = 40;   // its item: the window's corner
constexpr ImU32 kCloseFaint = IM_COL32(215, 215, 215, 150);
constexpr ImU32 kCloseBright = IM_COL32(240, 240, 240, 230);
constexpr ImU32 kCloseDisc = IM_COL32(0, 0, 0, 120);

float aspect_ = 1;                     // read by the size callback during the next Begin
WindowsMode mode_ = WindowsMode::App;  // the run's (P8p), kept by ResetBench
Settings* settings_ = nullptr;         // the run's saved places (P8p)
std::array<std::optional<ImVec2>, kBenchObjects> at_{};        // its next position, once
std::array<std::optional<ImVec2>, kBenchObjects> size_{};      // its next size, once
std::array<std::optional<Area>, kBenchObjects> filledFrom_{};  // filling the bench: where it was
// P8p, per object: its next PlaceNext is a first show (false); where it was on the bench before it
// went to the desktop (bench offset, size); its window (FillOnDoubleClick) and the frame it was
// last seen; frames left before KeepPlaces watches it (the bench placed it); the area it had at
// the last KeepPlaces.
std::array<bool, kBenchObjects> shown_{};
std::array<std::optional<Area>, kBenchObjects> benchAt_{};
std::array<ImGuiID, kBenchObjects> window_{};
std::array<int, kBenchObjects> seenFrame_{};
std::array<int, kBenchObjects> settle_{};
std::array<std::optional<Area>, kBenchObjects> last_{};
std::vector<Area> placed_;  // put on the desktop this frame (PlaceOnDesktop)
// A fill or its undoing, or a switch, waits in at_: a double-click that asked for it has begun
// to move the window (ImGui, at that frame's end), and the move would put it back where it was.
bool letGo_ = false;

std::size_t Index(BenchObject object) { return static_cast<std::size_t>(object); }

// The objects whose window keeps its proportions (KeepAspect).
bool KeepsAspect(BenchObject object) {
    return object == BenchObject::Tv || object == BenchObject::Keyboard ||
           object == BenchObject::Knob;
}

Area AreaOf(const ImGuiWindow& window) {
    return {window.Pos.x, window.Pos.y, window.Size.x, window.Size.y};
}

Area Rounded(Area a) {
    return {std::round(a.x), std::round(a.y), std::round(a.width), std::round(a.height)};
}

// The object's window when it was drawn this frame (or, with `orLast`, the last).
ImGuiWindow* WindowOf(BenchObject object, bool orLast = false) {
    const std::size_t i = Index(object);
    if (window_[i] == 0 || (!orLast && seenFrame_[i] != ImGui::GetFrameCount())) {
        return nullptr;
    }
    return ImGui::FindWindowByID(window_[i]);
}

bool OnMainViewport(const ImGuiWindow& window) {
    return window.Viewport == nullptr || window.Viewport == ImGui::GetMainViewport();
}

void FillFrom(BenchObject object, Area from) {
    const BenchRect bench = BenchArea();
    const Extent room = bench.extent();
    const Extent size = FillBench(
        room, KeepsAspect(object) ? std::optional(from.height / from.width) : std::nullopt);
    filledFrom_[Index(object)] = from;
    letGo_ = true;
    size_[Index(object)] = ImVec2{size.width, size.height};
    at_[Index(object)] = ImVec2{bench.min.x + (room.width - size.width) / 2,
                                bench.min.y + (room.height - size.height) / 2};
}

// A first show (P8p): where it opens, into at_ and size_. `first` its first bench area (screen).
void FirstShow(BenchObject object, Area first) {
    const std::size_t i = Index(object);
    const BenchRect bench = BenchArea();
    if (!PoppedOut(object)) {
        if (benchAt_[i]) {  // back from the desktop: where it was on the bench (P6o's pop-in)
            const Extent fit = FitBench({benchAt_[i]->width, benchAt_[i]->height}, bench.extent());
            const Place at =
                ReturnPlace({benchAt_[i]->x, benchAt_[i]->y, 0, 0}, fit, bench.extent());
            at_[i] = ImVec2{bench.min.x + at.x, bench.min.y + at.y};
            size_[i] = ImVec2{fit.width, fit.height};
            benchAt_[i].reset();
        } else {
            at_[i] = ImVec2{first.x, first.y};
            size_[i] = ImVec2{first.width, first.height};
        }
        return;
    }
    // On the desktop: from where it was before it filled the bench (a switch), else from where it
    // is on the bench (it leaves it), else from its first place.
    Area from = first;
    if (benchAt_[i]) {
        from = {bench.min.x + benchAt_[i]->x, bench.min.y + benchAt_[i]->y, benchAt_[i]->width,
                benchAt_[i]->height};
    } else if (const ImGuiWindow* window = WindowOf(object, true);
               window != nullptr && OnMainViewport(*window)) {
        from = AreaOf(*window);
        benchAt_[i] = Area{from.x - bench.min.x, from.y - bench.min.y, from.width, from.height};
    }
    Area to;
    if (settings_ != nullptr && settings_->places[i]) {
        to = OnADisplay(*settings_->places[i], Displays());
        placed_.push_back(to);
    } else {
        to = PlaceOnDesktop(from);
    }
    at_[i] = ImVec2{to.x, to.y};
    size_[i] = ImVec2{to.width, to.height};
}

}  // namespace

Area MainArea() {
    const ImGuiViewport* main = ImGui::GetMainViewport();
    return {main->Pos.x, main->Pos.y, main->Size.x, main->Size.y};
}

std::vector<Area> Displays() {
    std::vector<Area> displays;
    for (const ImGuiPlatformMonitor& m : ImGui::GetPlatformIO().Monitors) {
        displays.push_back({m.WorkPos.x, m.WorkPos.y, m.WorkSize.x, m.WorkSize.y});
    }
    return displays;
}

std::vector<Area> DesktopAreas() {
    std::vector<Area> areas = placed_;
    for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
        constexpr ImGuiWindowFlags kNot =
            ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_Tooltip | ImGuiWindowFlags_Popup;
        if ((window->Flags & kNot) == 0 && (window->Active || window->WasActive) &&
            !OnMainViewport(*window)) {
            areas.push_back(AreaOf(*window));
        }
    }
    return areas;
}

Area PlaceOnDesktop(Area from) {
    const Area to = SideBySide(std::span(&from, 1), DesktopAreas(), MainArea(), Displays())[0];
    placed_.push_back(to);
    return to;
}

BenchRect BenchArea() {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImGuiStyle& style = ImGui::GetStyle();
    const ImVec2 min{viewport->WorkPos.x + style.WindowPadding.x,
                     viewport->WorkPos.y + style.WindowPadding.y};
    const ImVec2 max{viewport->WorkPos.x + viewport->WorkSize.x - style.WindowPadding.x,
                     viewport->WorkPos.y + viewport->WorkSize.y - style.WindowPadding.y -
                         kShelfHeight - style.ItemSpacing.y};
    return {min, max};
}

void PlaceNext(BenchObject object, ImVec2 first) {
    const BenchRect bench = BenchArea();
    const Place place = DefaultPlace(object, bench.extent());
    const std::size_t i = Index(object);
    ImVec2 firstAt{bench.min.x + place.x, bench.min.y + place.y};
    ImVec2 pivot{place.pivotX, place.pivotY};
    if (first.x > 0 && first.y > 0) {  // not a window that sizes itself (the brief)
        // On a bench smaller than it (P8f): shrunk in proportion, and moved in from its default
        // place as an object popped back in is.
        const Extent fit = FitBench({first.x, first.y}, bench.extent());
        first = {fit.width, fit.height};
        const Place in = ReturnPlace(
            {place.x - place.pivotX * fit.width, place.y - place.pivotY * fit.height, 0, 0}, fit,
            bench.extent());
        firstAt = {bench.min.x + in.x, bench.min.y + in.y};
        pivot = {0, 0};
    }
    if (!shown_[i] && LeavesBench(object)) {
        shown_[i] = true;
        settle_[i] = 2;
        FirstShow(object, {firstAt.x, firstAt.y, first.x, first.y});
    }
    if (PoppedOut(object)) {
        // Its own viewport even over the main window (ImGui's GetWindowAlwaysWantOwnViewport).
        ImGuiWindowClass own;
        own.ViewportFlagsOverrideSet = ImGuiViewportFlags_NoAutoMerge;
        ImGui::SetNextWindowClass(&own);
    } else {
        OnBench();
    }
    if (at_[i]) {
        if (letGo_ && ImGui::GetCurrentContext()->MovingWindow != nullptr) {
            ImGui::ClearActiveID();
            ImGui::StopMouseMovingWindow();
        }
        letGo_ = false;
        ImGui::SetNextWindowPos(*at_[i], ImGuiCond_Always);
        at_[i].reset();
    } else {
        ImGui::SetNextWindowPos(firstAt, ImGuiCond_FirstUseEver, pivot);
    }
    if (size_[i]) {
        ImGui::SetNextWindowSize(*size_[i], ImGuiCond_Always);
        size_[i].reset();
    } else {
        ImGui::SetNextWindowSize(first, ImGuiCond_FirstUseEver);
    }
}

void KeepAspect(float aspect, float minWidth) {
    aspect_ = aspect;
    ImGui::SetNextWindowSizeConstraints(
        {minWidth, minWidth * aspect}, {FLT_MAX, FLT_MAX},
        [](ImGuiSizeCallbackData* data) {
            data->DesiredSize.y = data->DesiredSize.x * *static_cast<const float*>(data->UserData);
        },
        &aspect_);
}

void FillOnDoubleClick(BenchObject object) {
    const std::size_t i = Index(object);
    window_[i] = ImGui::GetCurrentWindow()->ID;
    seenFrame_[i] = ImGui::GetFrameCount();
    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() &&
        !ImGui::IsAnyItemHovered()) {
        ToggleFill(object, ImGui::GetCurrentWindow()->Name);
    }
}

void FillBenchWith(BenchObject object) {
    const ImVec2 pos = ImGui::GetWindowPos();
    const ImVec2 size = ImGui::GetWindowSize();
    FillFrom(object, {pos.x, pos.y, size.x, size.y});
}

void Unfill(BenchObject object, std::optional<Extent> size) {
    const std::size_t i = Index(object);
    if (!filledFrom_[i]) {
        return;
    }
    const Area from = *filledFrom_[i];
    filledFrom_[i].reset();
    letGo_ = true;
    // As an object popped back in: inside the bench as it is now.
    const BenchRect bench = BenchArea();
    const Extent fit = FitBench(size ? *size : Extent{from.width, from.height}, bench.extent());
    size_[i] = ImVec2{fit.width, fit.height};
    const Place at =
        ReturnPlace({from.x - bench.min.x, from.y - bench.min.y, 0, 0}, fit, bench.extent());
    at_[i] = ImVec2{bench.min.x + at.x, bench.min.y + at.y};
}

bool Filled(BenchObject object) { return filledFrom_[Index(object)].has_value(); }

void ToggleFill(BenchObject object, const char* window) {
    if (WindowsModeNow() != WindowsMode::App) {
        return;  // on the desktop a double-click does nothing (P8p)
    }
    if (Filled(object)) {
        Unfill(object);
    } else if (const ImGuiWindow* found =
                   window != nullptr ? ImGui::FindWindowByName(window) : nullptr) {
        FillFrom(object, AreaOf(*found));
    }
}

bool PoppedOut(BenchObject object) {
    return WindowsModeNow() == WindowsMode::Desktop && LeavesBench(object);
}

void SetWindowsMode(WindowsMode mode) { mode_ = mode; }

WindowsMode WindowsModeNow() {
    return (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0 ? mode_
                                                                                : WindowsMode::App;
}

void SetSettings(Settings* settings) { settings_ = settings; }

void SwitchWindows(WindowsMode mode) {
    const WindowsMode before = WindowsModeNow();
    SetWindowsMode(mode);
    if (WindowsModeNow() == before) {
        return;
    }
    const BenchRect bench = BenchArea();
    for (std::size_t i = 0; i < kBenchObjects; ++i) {
        shown_[i] = false;
        at_[i].reset();
        size_[i].reset();
        if (filledFrom_[i]) {  // it goes from where it was before it filled the bench
            const Area& from = *filledFrom_[i];
            benchAt_[i] = Area{from.x - bench.min.x, from.y - bench.min.y, from.width, from.height};
            filledFrom_[i].reset();
        }
    }
    letGo_ = true;
}

bool KeepPlaces() {
    placed_.clear();
    if (settings_ == nullptr) {
        return false;
    }
    bool changed = false;
    for (std::size_t i = 0; i < kBenchObjects; ++i) {
        const auto object = static_cast<BenchObject>(i);
        const ImGuiWindow* window = WindowOf(object);
        if (!PoppedOut(object) || window == nullptr) {
            continue;
        }
        const Area area = Rounded(AreaOf(*window));
        if (settle_[i] > 0) {  // the bench placed it: not the player's
            --settle_[i];
            last_[i] = area;
            continue;
        }
        if (ImGui::IsAnyMouseDown() || area == last_[i]) {
            continue;
        }
        last_[i] = area;
        settings_->places[i] = area;
        changed = true;
    }
    return changed;
}

void ResetBench() {
    at_ = {};
    size_ = {};
    filledFrom_ = {};
    shown_ = {};
    benchAt_ = {};
    window_ = {};
    seenFrame_ = {};
    settle_ = {};
    last_ = {};
    placed_.clear();
    letGo_ = false;
}

void OnBench() { ImGui::SetNextWindowViewport(ImGui::GetMainViewport()->ID); }

void SharpFont(ImFont* font) {
    if (font != nullptr) {
        font->CurrentRasterizerDensity = ImGui::GetWindowViewport()->FramebufferScale.x;
    }
}

bool CaseClose(float inset) {
    const ImVec2 pos = ImGui::GetWindowPos();
    const ImVec2 min{pos.x + ImGui::GetWindowWidth() - inset - kCloseSize, pos.y + inset};
    // Its item is the window's top right corner, larger than the disc: found by a finger.
    ImGui::SetCursorScreenPos({pos.x + ImGui::GetWindowWidth() - kCloseHit, pos.y});
    const bool clicked = ImGui::InvisibleButton("##case close", {kCloseHit, kCloseHit});
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList& list = *ImGui::GetWindowDrawList();
    const ImVec2 c{min.x + kCloseSize / 2, min.y + kCloseSize / 2};
    const float r = kCloseSize / 2;
    list.AddCircleFilled(c, r, kCloseDisc);
    const ImU32 colour = hovered ? kCloseBright : kCloseFaint;
    list.AddCircle(c, r, colour, 0, 1.0f);
    const float d = r * 0.45f;
    list.AddLine({c.x - d, c.y - d}, {c.x + d, c.y + d}, colour, 1.5f);
    list.AddLine({c.x - d, c.y + d}, {c.x + d, c.y - d}, colour, 1.5f);
    if (hovered) {
        ImGui::SetTooltip("Put away");
    }
    return clicked;
}

}  // namespace bw
