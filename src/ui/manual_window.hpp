#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <imgui.h>

#include "manual/manual.hpp"
#include "ui/board_view.hpp"
#include "ui/chip_panel.hpp"
#include "ui/contents_page.hpp"
#include "ui/controls.hpp"
#include "ui/manual_view.hpp"
#include "ui/sheet_window.hpp"
#include "view/binder.hpp"

namespace bw {

// The binder's window ID, for the shelf to bring it to the front.
inline constexpr const char* kManualWindowName = "###manuals";

// The manuals binder (P6e): a drawn ring binder with four dividers, the User Manual, the Service
// Manual, the Datasheets (the hovered or selected chip's page, else an index of the Machine's
// Parts) and the Repairs log; a fifth, Contents, once a memory chip's window was clicked (P6p);
// a sixth, Give up, on a Random fault's bench (P8d): its page shows the Fault once asked.
// Out at the User Manual; a chip selected while it is out turns it to that chip's page.
class ManualWindows {
public:
    // `machine`: the Contents page's words; null without a Machine (no Board, no Contents).
    // `fault`: a Random fault's `fault …` line, for the Give up page; null on any other bench.
    void draw(bool& open, const Manuals& manuals, BoardView& board, const LoadedCircuit& design,
              std::span<const std::string> log, const Machine* machine,
              const std::string* fault = nullptr);
    void showFault() { faultShown_ = true; }  // --show-fault: the Give up page as after its button
    void show(Divider divider) { binder_.show(divider); }  // --manual: the divider it comes out at
    // --binder-height: its first height for its width, 1 its proportions (P6o: resized freely).
    void setStretch(float stretch) { stretch_ = stretch; }
    // A memory chip's window clicked, or --contents (P6p): the Contents divider at that chip, at
    // `view` (else the chip's default the first time, then the player's last).
    void openContents(const BoardScene& scene, std::size_t component,
                      std::optional<ContentsView> view = std::nullopt);
    // Called with the new size when the aA key changes the reading size, to keep it.
    void setReadingSizeSaver(std::function<void(int)> save) { saveReadingSize_ = std::move(save); }
    void setContentsDefaults(ContentsDefaults defaults) {
        contents_.setDefaults(std::move(defaults));
    }
    // --sheets (P8o): `chip`'s page pinned on a tab, before the binder comes out.
    void pin(std::size_t chip) { binder_.pin(chip); }
    // --sheets REF:out (P8o): `chip`'s page torn out, on the bench's right half.
    // The Settings card's switch (P8p): every torn-out page placed again at its next draw.
    void switchWindows() {
        for (SheetWindow& sheet : torn_) {
            sheet.again();
        }
    }
    void tearOutAtStart(std::size_t chip) {
        torn_.emplace_back(chip, std::nullopt, kFirstPage, static_cast<int>(torn_.size()));
    }

private:
    // The tabs (P8o: the pinned sheets' and the dashed slot among them), dragged and dropped.
    void tabs(BoardView& board, bool giveUp);
    // How many tabs show: the binder's least height keeps them kMinTabStep apart (P8o).
    std::size_t tabCount(bool board, bool giveUp) const;
    bool slotShown(bool board) const { return board && !binder_.full(); }
    // A chip's tab dropped off the binder at `at` (P8o): its page torn out there, `page` large; one
    // already torn out comes to the front.
    void tearOut(std::size_t chip, ImVec2 at, ImVec2 page);
    void readingSizeKey();
    void giveUp(const std::string& fault);
    void datasheets(const Manuals& manuals, BoardView& board, const LoadedCircuit& design);
    // The page drawn: its divider, and the chip a chip page shows (the hovered, else the
    // selected one; nullopt: the list) or Contents' chip (P8j).
    BinderPlace shownPage(const BoardView& board) const;
    // Back or Forward (P8j), its key or the mouse's button: the Board and the page follow.
    void visit(BoardView& board, std::optional<Binder::Visit> place);
    void navigationKeys(BoardView& board, bool chip);
    TargetHits index(const BoardScene* scene);

    Binder binder_;
    ManualView user_, service_;
    ChipPanel chip_;
    ContentsPage contents_;
    std::vector<IndexEntry> index_;
    bool indexed_ = false;
    std::optional<std::size_t> offered_;  // the selection last looked at for its Contents
    DragScroll pageScroll_;               // a drag on the page scrolls it (P8f)
    std::optional<float> scrollOnce_;     // Back: the page's scroll at the next frame (P8j)
    float stretch_ = 1;
    std::function<void(int)> saveReadingSize_;
    // A tab pressed (P8o): the Datasheets tab on a chip's page, or a pinned one; `moving` once
    // past the slop, then its release is a drop, not a click.
    struct Dragging {
        std::optional<std::size_t> sheet;  // the pinned tab's index; nullopt: Datasheets
        std::size_t chip = 0;
        ImVec2 pressAt;
        bool moving = false;
    };
    std::optional<Dragging> dragging_;
    std::vector<SheetWindow> torn_;  // the torn-out pages (P8o), on the bench while the bench lasts
    static constexpr ImVec2 kFirstPage{438, 400};  // a torn-out page's at start: a first binder's
    bool faultShown_ = false;   // the Give up page's button pressed: for the bench
    bool faultCopied_ = false;  // its line clicked
};

}  // namespace bw
