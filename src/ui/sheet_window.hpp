#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include <imgui.h>

#include "manual/manual.hpp"
#include "ui/board_view.hpp"
#include "ui/chip_panel.hpp"
#include "ui/controls.hpp"
#include "view/bench_places.hpp"

namespace bw {

// A torn-out page (P8o): one chip's page on the bench, out of the binder, on the binder's paper
// with a torn left edge and its punched holes. Moved by its margins, its text scrolled by a drag
// (P8f), resized by its grip or a pinch, thrown away by its ×; never filling the bench. On the
// desktop (P8p) a desktop window of its own. It acts on the Board as the binder's chip page does.
class SheetWindow {
public:
    // `at`: its top left (screen px: on the desktop, anywhere), clamped onto the bench, or on the
    // desktop kept on a display; nullopt (--sheets REF:out): at the bench's right half, `cascade`
    // × 30 px down and right, or on the desktop beside the main window (PlaceOnDesktop); placed
    // at its first draw (once the bench is known). `page`: its page's size, the margins added.
    SheetWindow(std::size_t chip, std::optional<ImVec2> at, ImVec2 page, int cascade = 0);
    std::size_t chip() const { return chip_; }
    void front() { front_ = true; }  // torn out again: brought to the front
    // A switch between the app and the desktop (P8p): placed again at its next draw, back where it
    // was on the bench, or beside the main window.
    void again() {
        first_ = true;
        at_.reset();
    }
    // False once its × is clicked: the caller drops it.
    bool draw(const Manuals& manuals, BoardView& board, const LoadedCircuit& design);

private:
    void place(const std::string& name, bool desktop);  // its first draw's place (P8p)

    std::size_t chip_;
    std::optional<ImVec2> at_;
    ImVec2 page_;
    int cascade_ = 0;
    bool first_ = true;
    std::optional<Area> benchAt_;  // where it was on the bench before it went to the desktop
    bool front_ = false;
    ChipPanel panel_;  // its own: drawn the same frame as the binder's page
    DragScroll scroll_;
};

}  // namespace bw
