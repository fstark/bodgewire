#include "ui/paper.hpp"

namespace bw {

namespace {

constexpr int kPaperColours = 20;

}  // namespace

void PushPaper() {
    constexpr ImVec4 kTan{0.88f, 0.83f, 0.71f, 1}, kTanHover{0.84f, 0.78f, 0.63f, 1},
        kTanActive{0.80f, 0.73f, 0.57f, 1};
    ImGui::PushStyleColor(ImGuiCol_Text, kInk);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, IM_COL32(120, 115, 105, 255));
    ImGui::PushStyleColor(ImGuiCol_Header, kTan);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kTanHover);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, kTanActive);
    ImGui::PushStyleColor(ImGuiCol_Button, kTan);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kTanHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, kTanActive);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, IM_COL32(190, 180, 160, 255));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, IM_COL32(170, 160, 140, 255));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, IM_COL32(150, 140, 120, 255));
    ImGui::PushStyleColor(ImGuiCol_Separator, IM_COL32(200, 190, 170, 255));
    // The Contents page's fields and sliders (P6p): ink on a lighter paper.
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(252, 249, 240, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(255, 253, 246, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(255, 255, 255, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, IM_COL32(170, 160, 140, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, IM_COL32(140, 130, 110, 255));
    ImGui::PushStyleColor(ImGuiCol_CheckMark, kInk);
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, IM_COL32(150, 185, 235, 160));
}

void PopPaper() { ImGui::PopStyleColor(kPaperColours); }

}  // namespace bw
