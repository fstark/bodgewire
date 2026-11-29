#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace bw {

// The manuals binder's dividers, front to back (P6e); Contents once a memory chip's window was
// clicked (P6p); GiveUp on a Random fault's bench only (P8d); Sheet a pinned chip's page, on its
// own tab after Datasheets (P8o).
enum class Divider : std::uint8_t { User, Service, Datasheets, Repairs, Contents, GiveUp, Sheet };

// At most this many pinned sheets (P8o): with the four usual tabs, Contents and Give up, nine tabs.
inline constexpr std::size_t kPinnedSheets = 3;

// The top of each of `count` tabs down the binder's edge, the first at `top`: `step` apart, closer
// when the last, `tabHeight` tall, would end past `bottom` (overlapping in a binder too short for
// them all). Only the tabs that show are counted: a hidden one leaves no gap.
std::vector<float> TabTops(std::size_t count, float top, float bottom, float tabHeight, float step);
// The least distance between two tabs' tops (P8o): a two-line label shows whole.
inline constexpr float kMinTabStep = 40;
// The least `bottom` for TabTops to keep `count` tabs kMinTabStep apart (the binder's least height
// grows with its tabs).
float TabsBottom(std::size_t count, float top, float tabHeight);

// The binder's height for its width (1: its proportions), the range a drag or --binder-height
// may stretch it to.
inline constexpr float kMinStretch = 0.7f, kMaxStretch = 2.5f;

// Where the binder is open (P8j): a divider and, on Datasheets, the selected chip (nullopt: the
// list); on Contents, its chip; on a Sheet, the pinned chip (P8o). Compared without the scroll.
struct BinderPlace {
    Divider divider = Divider::User;
    std::optional<std::size_t> chip;
    bool operator==(const BinderPlace& o) const { return divider == o.divider && chip == o.chip; }
};

// At most this many places to go back to (P8j).
inline constexpr std::size_t kHistory = 32;

// Which divider is open, and the places it was open at before (Back and Forward, P8j).
class Binder {
public:
    // Every frame, before drawing, out or away: `out` its window shown this frame, `selected`
    // the Board's selected Component. Coming out: the divider `show` asked for, else the User
    // Manual, the selection taken as seen (no turn). Out, a selection different from the last
    // frame's (not a deselection) turns to Datasheets. Away, the selection is only remembered.
    // `hasContents` (the selected Component is a memory chip): a new selection also makes the
    // Contents divider show it, its tab there without the chip's small window clicked, and turns
    // nothing more (P8f). Out, a change of here() by a selection is a move: the place left is
    // kept for back() (U5 → U7 on Datasheets too); coming out is none.
    void frame(bool out, std::optional<std::size_t> selected, bool hasContents = false);
    Divider divider() const { return divider_; }
    void turn(Divider divider);                       // its tab clicked: a move
    void show(Divider divider) { shown_ = divider; }  // --manual: the next coming out
    BinderPlace here() const;
    // The page drawn this frame and its scroll, kept per place for back(): only the page drawn
    // writes its place's (a hovered chip's page never writes the selected one's).
    void scrolled(const BinderPlace& page, float y);
    bool canGoBack() const { return !history_.empty(); }
    bool canGoForward() const { return !ahead_.empty(); }
    // Back, as a browser's: the last place left, taken off the history, with its scroll; the
    // place it leaves goes ahead, for forward(). Forward: the last place gone back from, the one
    // it leaves back on the history. Any other move clears what is ahead. The binder is there at
    // once (its divider, its chip as the selection seen or as Contents' chip: the next frame()
    // sees no new selection); the caller makes the Board's selection match (select or deselect,
    // never framing) and scrolls the page once. nullopt with nowhere to go. A pinned sheet's place
    // whose tab is gone: Datasheets at that chip (P8o).
    struct Visit {
        BinderPlace place;
        float scroll = 0;
    };
    std::optional<Visit> back();
    std::optional<Visit> forward();
    // All chips: the Datasheets list, a move; the caller deselects the Board.
    void showList();
    // A memory chip's window clicked (P6p): the Contents divider shows it, at once if the binder
    // is out, else when it comes out (the click brings it out); a later coming out from the shelf
    // is at the User Manual again.
    void openContents(std::size_t component);
    std::optional<std::size_t> contents() const { return contents_; }  // its tab shows once set

    // Pinned sheets (P8o): the chips, in their tabs' order. Out, a new selection on a Sheet is
    // only remembered: the pinned page stays, the Datasheets tab shows it when clicked.
    std::span<const std::size_t> sheets() const { return sheets_; }
    bool full() const { return sheets_.size() == kPinnedSheets; }
    // `chip` pinned after the last; out, its tab opened too (a move); away (--sheets before the
    // binder comes out), only pinned: no turn, nothing recorded. A chip already pinned: its tab
    // opened (out). False, nothing changed, when full and `chip` is not pinned.
    bool pin(std::size_t chip);
    void openSheet(std::size_t index);  // its tab clicked: a move
    // Its × or torn out: the tab gone; the open one turns the binder to Datasheets (a move).
    void unpin(std::size_t index);
    // Dragged to `to` (0 … sheets().size() - 1), the others closing up; the open one stays open.
    void moveSheet(std::size_t from, std::size_t to);
    // The open pinned chip, on Divider::Sheet.
    std::optional<std::size_t> sheet() const;

private:
    void record(const BinderPlace& from);  // a move: kept for back(), but a repeat of the last
    Visit go(std::vector<BinderPlace>& from, std::vector<BinderPlace>& to);

    std::vector<BinderPlace> history_;
    std::vector<BinderPlace> ahead_;  // gone back from, the latest last
    std::map<std::pair<Divider, std::optional<std::size_t>>, float> scrolls_;
    Divider divider_ = Divider::User;
    std::optional<Divider> shown_;
    std::optional<std::size_t> selected_;
    std::optional<std::size_t> contents_;
    std::vector<std::size_t> sheets_;
    std::size_t sheet_ = 0;  // the open one's chip, while divider_ == Sheet
    bool out_ = false;
};

}  // namespace bw
