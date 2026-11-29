#include "ui/sheet_window.hpp"

#include <algorithm>
#include <array>
#include <cfloat>
#include <string>

#include "ui/bench.hpp"
#include "ui/page_fonts.hpp"
#include "ui/paper.hpp"

namespace bw {

namespace {

// The window's own margins round its page: a drag there moves it. Left, the torn edge and the
// holes; top, the ×'s corner (CaseClose's 40 px); bottom, the grip's (CornerGrip).
constexpr float kLeft = 32;
constexpr float kTop = 40;
constexpr float kRight = 12;
constexpr float kBottom = 28;
constexpr float kTooth = 3;      // the torn edge: a zigzag of teeth this deep,
constexpr float kToothStep = 6;  // this far apart
constexpr float kCascade = 30;
constexpr float kMinHeight = 220;
constexpr ImU32 kShadow = IM_COL32(0, 0, 0, 60);

// The paper, its left edge torn out of the binder's rings, and the three punched holes.
void DrawTornPaper(ImDrawList& list, ImVec2 min, ImVec2 max) {
    list.AddRectFilled({min.x + kTooth + 3, min.y + 3}, {max.x + 3, max.y + 3}, kShadow, 2.0f);
    list.AddRectFilled({min.x + kTooth, min.y}, max, kPaper, 2.0f, ImDrawFlags_RoundCornersRight);
    for (float y = min.y; y < max.y; y += kToothStep) {
        const float end = std::min(y + kToothStep, max.y);
        list.AddTriangleFilled({min.x + kTooth, y}, {min.x, (y + end) / 2}, {min.x + kTooth, end},
                               kPaper);
    }
    for (const float share : {0.2f, 0.5f, 0.8f}) {
        list.AddCircleFilled({min.x + 16, min.y + (max.y - min.y) * share}, 5, kHole);
    }
}

}  // namespace

SheetWindow::SheetWindow(std::size_t chip, std::optional<ImVec2> at, ImVec2 page, int cascade)
    : chip_(chip), at_(at), page_(page), cascade_(cascade) {}

bool SheetWindow::draw(const Manuals& manuals, BoardView& board, const LoadedCircuit& design) {
    const BoardScene* scene = board.scene();
    if (scene == nullptr) {
        return false;
    }
    const std::string& reference = scene->board().components[chip_].reference;
    const ImVec2 least{kPageMinWidth + kLeft + kRight, kMinHeight};
    OnBench();
    if (first_) {
        first_ = false;
        const BenchRect bench = BenchArea();
        const ImVec2 room = {bench.max.x - bench.min.x, bench.max.y - bench.min.y};
        const ImVec2 size{std::min(page_.x + kLeft + kRight, room.x),
                          std::min(page_.y + kTop + kBottom, room.y)};
        const float step = kCascade * static_cast<float>(cascade_);
        ImVec2 at = at_.value_or(ImVec2{bench.min.x + room.x / 2 + step, bench.min.y + 40 + step});
        at.x = std::clamp(at.x, bench.min.x, std::max(bench.min.x, bench.max.x - size.x));
        at.y = std::clamp(at.y, bench.min.y, std::max(bench.min.y, bench.max.y - size.y));
        ImGui::SetNextWindowPos(at, ImGuiCond_Always);
        ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    }
    if (front_) {
        front_ = false;
        ImGui::SetNextWindowFocus();
    }
    ImGui::SetNextWindowSizeConstraints(least, {FLT_MAX, FLT_MAX});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
    const std::string name = "###sheet " + reference;
    const bool visible =
        ImGui::Begin(name.c_str(), nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                         ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    if (!visible) {
        ImGui::End();
        return true;
    }
    const ImVec2 at = ImGui::GetWindowPos();
    const ImVec2 size = ImGui::GetWindowSize();
    DrawTornPaper(*ImGui::GetWindowDrawList(), at, {at.x + size.x, at.y + size.y});
    ImGui::SetCursorScreenPos({at.x + kLeft, at.y + kTop});
    PushPaper();
    PushPageFont(PageFace::Text);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    // A drag on the page scrolls it (P8f); the margins move the window.
    if (ImGui::BeginChild("page", {size.x - kLeft - kRight, size.y - kTop - kBottom},
                          ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove)) {
        ImGui::PushID("chip");
        board.route(panel_.draw(*scene, chip_, manuals, design));
        ImGui::PopID();
        scroll_.update();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopFont();
    PopPaper();
    const bool keep = !CaseClose();
    CornerGrip();
    PinchResize(scroll_.scrolled());
    ImGui::End();
    return keep;
}

}  // namespace bw
