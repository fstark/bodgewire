#pragma once

#include <cstddef>
#include <optional>

#include <imgui.h>

#include "manual/manual.hpp"
#include "ui/board_view.hpp"
#include "ui/chip_panel.hpp"
#include "ui/controls.hpp"

namespace bw {

// A torn-out page (P8o): one chip's page on the bench, out of the binder, on the binder's paper
// with a torn left edge and its punched holes. Moved by its margins, its text scrolled by a drag
// (P8f), resized by its grip or a pinch, thrown away by its ×; never popped out, never filling
// the bench. It acts on the Board as the binder's chip page does.
class SheetWindow {
public:
    // `at`: its top left, clamped onto the bench; nullopt (--sheets REF:out): at the bench's right
    // half, `cascade` × 30 px down and right, placed at its first draw (once the bench is known).
    // `page`: its page's size, the margins added.
    SheetWindow(std::size_t chip, std::optional<ImVec2> at, ImVec2 page, int cascade = 0);
    std::size_t chip() const { return chip_; }
    void front() { front_ = true; }  // torn out again: brought to the front
    // False once its × is clicked: the caller drops it.
    bool draw(const Manuals& manuals, BoardView& board, const LoadedCircuit& design);

private:
    std::size_t chip_;
    std::optional<ImVec2> at_;
    ImVec2 page_;
    int cascade_ = 0;
    bool first_ = true;
    bool front_ = false;
    ChipPanel panel_;  // its own: drawn the same frame as the binder's page
    DragScroll scroll_;
};

}  // namespace bw
