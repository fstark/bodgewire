#pragma once

#include <imgui.h>

namespace bw {

// The binder's paper (P6e), shared with a torn-out page (P8o): its colours and its ink.
inline constexpr ImU32 kPaper = IM_COL32(246, 242, 228, 255);
inline constexpr ImU32 kInk = IM_COL32(30, 30, 35, 255);
inline constexpr ImU32 kHole = IM_COL32(200, 195, 180, 255);  // a punched hole
// A binder page's least width (P8o): its first width; a pinout's longest rows are cut at their
// cell's edge, their tooltip showing them whole.
inline constexpr float kPageMinWidth = 438;

// The page's colours, pushed around its child window, then popped.
void PushPaper();
void PopPaper();

}  // namespace bw
