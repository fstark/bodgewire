#include "ui/manual_window.hpp"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <numbers>
#include <string_view>

#include <imgui.h>
#include <imgui_internal.h>

#include "ui/bench.hpp"
#include "ui/controls.hpp"
#include "ui/page_fonts.hpp"
#include "ui/touch.hpp"
#include "view/bench_places.hpp"
#include "view/case_strip.hpp"
#include "view/fingers.hpp"
#include "view/reading_size.hpp"

namespace bw {

namespace {

constexpr float kAspect = 500.0f / 600.0f;  // FirstSize(Manual): height / width
// Its first width (FirstSize): a page 438 px wide. A pinout's longest rows (a video counter's
// "LOAD_N  FRAME_END_N") are cut at their cell's edge; their tooltip shows them whole.
constexpr float kMinWidth = 600;
constexpr float kSpine = 34;      // the cover left of the page, the rings' strip
constexpr float kTabStrip = 96;   // right of the page: the tabs and the cover's edge
constexpr float kCoverEdge = 12;  // the cover above, below and right of everything
constexpr float kTabTop = 30;
constexpr float kTabHeight = 44;
constexpr float kTabStep = 50;
constexpr float kTabSetBack = 6;
// The aA key (the reading size): on the cover under the tabs, level with the page's foot, left of
// the corner grip's 44 px.
constexpr float kSizeKeyWidth = 40;
constexpr float kSizeKeyHeight = 32;
constexpr float kSizeKeyRight = 48;                      // its right edge from the cover's
constexpr float kTabLabelScale = 14.0f / kPageFontSize;  // "Datasheets" in a tab
constexpr float kTitleScale = 1.3f;
constexpr float kPi = std::numbers::pi_v<float>;

constexpr ImU32 kCover = IM_COL32(36, 60, 115, 255);
constexpr ImU32 kCoverEdgeLight = IM_COL32(70, 100, 160, 255);
constexpr ImU32 kPaper = IM_COL32(246, 242, 228, 255);
constexpr ImU32 kShadow = IM_COL32(0, 0, 0, 60);
constexpr ImU32 kHole = IM_COL32(200, 195, 180, 255);
constexpr ImU32 kRing = IM_COL32(190, 190, 198, 255);
constexpr ImU32 kRingDark = IM_COL32(110, 110, 120, 255);
constexpr ImU32 kInk = IM_COL32(30, 30, 35, 255);
constexpr ImU32 kTabRule = IM_COL32(0, 0, 0, 50);
constexpr ImU32 kSizeKeyFill = IM_COL32(46, 74, 135, 255);  // the cover, raised
constexpr ImU32 kSizeKeyInk = IM_COL32(235, 232, 220, 255);
constexpr ImU32 kSizeKeyPip = IM_COL32(110, 135, 185, 255);

struct Tab {
    Divider divider;
    const char* label;
    ImU32 colour;
};
constexpr std::array<Tab, 6> kTabs{{
    {Divider::User, "User\nManual", IM_COL32(240, 225, 140, 255)},
    {Divider::Service, "Service\nManual", IM_COL32(170, 215, 160, 255)},
    {Divider::Datasheets, "Datasheets", IM_COL32(165, 195, 235, 255)},
    {Divider::Repairs, "Repairs", IM_COL32(235, 175, 190, 255)},
    {Divider::Contents, "Contents", IM_COL32(200, 185, 235, 255)},  // P6p: once opened
    {Divider::GiveUp, "Give up", IM_COL32(225, 222, 212, 255)},     // P8d: a Random fault's
}};

// A pinned sheet's tab (P8o): Datasheets' blue, lighter.
constexpr ImU32 kSheetTab = IM_COL32(200, 220, 245, 255);

// A slot down the tab strip (P8o): a divider's tab, a pinned sheet's, or the dashed slot.
struct Slot {
    enum class Kind : std::uint8_t { Tab, Sheet, Drop } kind;
    std::size_t index;  // the kTabs entry, or the sheet's
    Box box;            // its visible part: from its top to the next one's (the last, whole)
};

// Where something can be dropped (P8o): a rectangle's outline in dashes.
void DashedRect(ImDrawList& list, ImVec2 min, ImVec2 max, ImU32 colour) {
    constexpr float kDash = 5, kGap = 4;
    const auto dashes = [&](ImVec2 a, ImVec2 b) {
        const float length = std::hypot(b.x - a.x, b.y - a.y);
        const ImVec2 d{(b.x - a.x) / length, (b.y - a.y) / length};
        for (float s = 0; s < length; s += kDash + kGap) {
            const float e = std::min(s + kDash, length);
            list.AddLine({a.x + d.x * s, a.y + d.y * s}, {a.x + d.x * e, a.y + d.y * e}, colour,
                         1.5f);
        }
    };
    dashes(min, {max.x, min.y});
    dashes({max.x, min.y}, max);
    dashes(max, {min.x, max.y});
    dashes({min.x, max.y}, min);
}

// A pinned sheet's label (P8o), centred between `left` and `right` in a tab at `top`: its
// reference over its Part, the Part shrunk to fit.
void DrawSheetLabel(ImDrawList& list, const BoardScene& scene, std::size_t chip, float left,
                    float right, float top) {
    ImFont* font = ImGui::GetFont();
    const float size = ImGui::GetFontSize();
    const std::string& reference = scene.board().components[chip].reference;
    const std::string part(scene.partName(chip));
    const float room = right - left - 6;
    const float referenceWidth = ImGui::CalcTextSize(reference.c_str()).x;
    const float partWidth = ImGui::CalcTextSize(part.c_str()).x;
    const float partSize = partWidth > room ? size * room / partWidth : size;
    const float y = top + (kTabHeight - 2 * size) / 2;
    list.AddText(font, size, {left + (right - left - referenceWidth) / 2, y}, kInk,
                 reference.c_str());
    const float shrunk = partWidth * partSize / size;
    list.AddText(font, partSize,
                 {left + (right - left - shrunk) / 2, y + size + (size - partSize) / 2}, kInk,
                 part.c_str());
}

const char* PageId(Divider divider) {
    switch (divider) {
    case Divider::User:
        return "page user";
    case Divider::Service:
        return "page service";
    case Divider::Datasheets:
        return "page datasheets";
    case Divider::Repairs:
        return "page repairs";
    case Divider::Contents:
        return "page contents";
    case Divider::GiveUp:
        return "page give up";
    case Divider::Sheet:
        return "page sheet";
    }
    return "page";
}

ImU32 Scaled(ImU32 colour, float brightness, float alpha = 1) {
    ImVec4 c = ImGui::ColorConvertU32ToFloat4(colour);
    return ImGui::GetColorU32({c.x * brightness, c.y * brightness, c.z * brightness, c.w * alpha});
}

// The page's colours, pushed around its child window (kPaperColours of them).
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
constexpr int kPaperColours = 20;

void Title(const char* text) {
    PushPageFont(PageFace::Bold, kTitleScale);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

// The cover, the page with its punched holes, and the rings through them.
void DrawBinder(ImDrawList& list, ImVec2 at, float w, float h) {
    list.AddRect(at, {at.x + w, at.y + h}, kCoverEdgeLight, 6.0f, 0, 1.5f);
    const ImVec2 page{at.x + kSpine, at.y + kCoverEdge};
    const ImVec2 pageMax{at.x + w - kTabStrip, at.y + h - kCoverEdge};
    list.AddRectFilled({page.x + 2, page.y + 2}, {pageMax.x + 2, pageMax.y + 2}, kShadow, 2.0f);
    list.AddRectFilled(page, pageMax, kPaper, 2.0f);
    for (const float share : {0.2f, 0.5f, 0.8f}) {
        const float y = at.y + h * share;
        const ImVec2 hole{page.x + 12, y};
        list.AddCircleFilled(hole, 5, kHole);
        // An open ring from the spine to the hole: the upper half of an ellipse, seen from above.
        const ImVec2 centre{(at.x + 22 + hole.x) / 2, y};
        const float rx = (hole.x - (at.x + 22)) / 2;
        list.PathEllipticalArcTo(centre, {rx, 10}, 0, kPi, 2 * kPi);
        list.PathStroke(kRing, 0, 3.0f);
        list.PathEllipticalArcTo(centre, {rx - 1.5f, 8.5f}, 0, kPi, 2 * kPi);
        list.PathStroke(kRingDark, 0, 1.0f);
    }
}

}  // namespace

void ManualWindows::openContents(const BoardScene& scene, std::size_t component,
                                 std::optional<ContentsView> view) {
    binder_.openContents(component);
    if (view) {
        contents_.open(scene.board().components[component].reference, *view);
    }
}

void ManualWindows::draw(bool& open, const Manuals& manuals, BoardView& board,
                         const LoadedCircuit& design, std::span<const std::string> log,
                         const Machine* machine, const std::string* fault) {
    // A memory chip selected (P8f): its Contents tab is there without its small window clicked.
    const std::optional<std::size_t> selected = board.selected();
    bool hasContents = false;
    if (selected != offered_) {
        offered_ = selected;
        hasContents =
            selected && machine != nullptr && board.scene() != nullptr &&
            machine->contents(board.scene()->board().components[*selected].reference).has_value();
    }
    binder_.frame(open, selected, hasContents);
    if (!open) {
        return;
    }
    if (!indexed_) {
        index_ = DatasheetIndex(design);
        indexed_ = true;
    }
    PlaceNext(BenchObject::Manual, {600, 600 * kAspect * stretch_});
    // Resized freely, from any edge or corner (P6o): a taller or wider binder shows more.
    // At least tall enough for its tabs kMinTabStep apart (P8o): nine need more than six.
    const float tabsHeight =
        TabsBottom(tabCount(board.scene() != nullptr, fault != nullptr), kTabTop, kTabHeight) +
        kCoverEdge + kSizeKeyHeight + 6;
    ImGui::SetNextWindowSizeConstraints(
        {kMinWidth, std::max(kMinWidth * kAspect * kMinStretch, tabsHeight)}, {FLT_MAX, FLT_MAX});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kCover);
    const bool visible =
        ImGui::Begin(kManualWindowName, &open,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                         ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    if (!visible) {
        ImGui::End();
        return;
    }
    const ImVec2 at = ImGui::GetWindowPos();
    const float w = ImGui::GetWindowWidth();
    const float h = ImGui::GetWindowHeight();
    DrawBinder(*ImGui::GetWindowDrawList(), at, w, h);
    const BoardScene* scene = board.scene();
    if (binder_.divider() == Divider::Repairs && !scene) {
        binder_.turn(Divider::User);  // no Board, no repairs (--manual repairs on a netlist)
    }
    if (binder_.divider() == Divider::GiveUp && fault == nullptr) {
        binder_.turn(Divider::User);  // not a Random fault's bench
    }
    tabs(board, fault != nullptr);
    readingSizeKey();
    const Divider divider = binder_.divider();
    const ImVec2 page{at.x + kSpine + 24, at.y + kCoverEdge + 10};
    const ImVec2 size{w - kSpine - kTabStrip - 32, h - 2 * kCoverEdge - 20};
    ImGui::SetCursorScreenPos(page);
    PushPaper();
    PushPageFont(PageFace::Text);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    // Each chip's page is a child of its own (P8j): ImGui keeps each one's scroll.
    const BinderPlace shown = shownPage(board);
    std::string id = PageId(divider);
    if ((shown.divider == Divider::Datasheets || shown.divider == Divider::Sheet) && shown.chip &&
        scene) {
        id += " " + scene->board().components[*shown.chip].reference;
    }
    // Back, Forward (and on a chip's page All chips) above every page, fixed: never scrolled
    // away, the same place on every divider (P8j).
    navigationKeys(board, shown.divider == Divider::Datasheets && shown.chip && scene);
    const float keys = ImGui::GetCursorScreenPos().y - page.y;
    ImGui::SetCursorScreenPos({page.x, page.y + keys});
    if (scrollOnce_) {  // Back: the page where it was left
        ImGui::SetNextWindowScroll({0, *scrollOnce_});
        scrollOnce_.reset();
    }
    // A drag on the page scrolls it (P8f) and no longer moves the binder: its cover does.
    if (ImGui::BeginChild(id.c_str(), {size.x, size.y - keys}, ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove)) {
        switch (divider) {
        case Divider::User:
            if (manuals.user) {
                board.route(user_.draw(manuals.user->blocks, scene,
                                       {design, manuals.names, LinkScope::Machine}));
            } else {
                ImGui::TextDisabled("no user manual");
            }
            break;
        case Divider::Service:
            if (manuals.service) {
                board.route(service_.draw(manuals.service->blocks, scene,
                                          {design, manuals.names, LinkScope::Machine}));
            } else {
                ImGui::TextDisabled("no service manual");
            }
            break;
        case Divider::Datasheets:
            datasheets(manuals, board, design);
            break;
        case Divider::Contents:
            if (const auto chip = binder_.contents(); chip && scene && machine) {
                ImGui::PushID("contents");
                board.route(contents_.draw(board, *chip, *machine));
                ImGui::PopID();
            }
            break;
        case Divider::GiveUp:
            if (fault != nullptr) {
                giveUp(*fault);
            }
            break;
        case Divider::Sheet:  // a pinned chip's page (P8o): the Board's hovers do not change it
            if (const auto chip = binder_.sheet(); chip && scene) {
                ImGui::PushID("sheet");
                board.route(chip_.draw(*scene, *chip, manuals, design));
                ImGui::PopID();
            }
            break;
        case Divider::Repairs:
            Title("Repairs");
            if (log.empty()) {
                ImGui::TextDisabled("none yet");
            }
            for (const std::string& entry : log) {
                ImGui::TextUnformatted(entry.c_str());
            }
            break;
        }
        pageScroll_.update();
        binder_.scrolled(shown, ImGui::GetScrollY());
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopFont();
    ImGui::PopStyleColor(kPaperColours);
    if (CaseClose()) {
        open = false;
    }
#ifndef __EMSCRIPTEN__
    // A mouse's back and forward buttons over the binder (P8j); in a browser they are the
    // browser's.
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows)) {
        if (ImGui::IsMouseClicked(3)) {
            visit(board, binder_.back());
        } else if (ImGui::IsMouseClicked(4)) {
            visit(board, binder_.forward());
        }
    }
#endif
    PopOnDoubleClick(BenchObject::Manual);
    CornerGrip();
    PinchResize(pageScroll_.scrolled() || contents_.scrolled());  // two fingers scrolled the page
    ImGui::End();
}

// The Give up page (P8d): a question, then the Fault's line, copied by a click.
void ManualWindows::giveUp(const std::string& fault) {
    Title("Give up?");
    ImGui::Spacing();
    ImGui::PushTextWrapPos(0);
    if (!faultShown_) {
        ImGui::TextUnformatted("This board has one fault, picked at random. Nobody wrote it down, "
                               "but this page can tell you what it is.");
        ImGui::Spacing();
        ImGui::TextUnformatted("Once shown, it stays shown.");
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        ImGui::Spacing();
        if (ImGui::Button("Show the fault")) {
            faultShown_ = true;
        }
        return;
    }
    ImGui::TextUnformatted("The fault on this board:");
    ImGui::Spacing();
    PushPageFont(PageFace::Mono);
    if (ImGui::Selectable(fault.c_str(), false)) {
        ImGui::SetClipboardText(fault.c_str());
        faultCopied_ = true;
    }
    ImGui::PopFont();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", faultCopied_ ? "Copied." : "A click on the line copies it.");
    ImGui::Spacing();
    ImGui::TextUnformatted("The board can still be repaired.");
    ImGui::PopTextWrapPos();
}

std::size_t ManualWindows::tabCount(bool board, bool giveUp) const {
    return 4 + (binder_.contents() ? 1 : 0) + (giveUp ? 1 : 0) + binder_.sheets().size() +
           (slotShown(board) ? 1 : 0);
}

void ManualWindows::tabs(BoardView& board, bool giveUp) {
    const BoardScene* scene = board.scene();
    ImDrawList& list = *ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetWindowPos();
    const float w = ImGui::GetWindowWidth();
    const ImVec2 windowMax{at.x + w, at.y + ImGui::GetWindowHeight()};
    const float pageRight = at.x + w - kTabStrip;
    const float right = at.x + w - kCoverEdge - 2;
    // The slots that show, top to bottom: no gap for a hidden tab, closer in a short binder; the
    // pinned sheets and the dashed slot after Datasheets (P8o).
    std::vector<Slot> slots;
    for (std::size_t i = 0; i < kTabs.size(); ++i) {
        if (kTabs[i].divider == Divider::Contents && !binder_.contents()) {
            continue;  // no memory chip's window clicked yet
        }
        if (kTabs[i].divider == Divider::GiveUp && !giveUp) {
            continue;  // not a Random fault's bench
        }
        slots.push_back({Slot::Kind::Tab, i, {}});
        if (kTabs[i].divider == Divider::Datasheets) {
            for (std::size_t s = 0; s < binder_.sheets().size(); ++s) {
                slots.push_back({Slot::Kind::Sheet, s, {}});
            }
            if (slotShown(scene != nullptr)) {
                slots.push_back({Slot::Kind::Drop, 0, {}});
            }
        }
    }
    const std::vector<float> tops =
        TabTops(slots.size(), kTabTop, ImGui::GetWindowHeight() - kCoverEdge - kSizeKeyHeight - 6,
                kTabHeight, kTabStep);
    // Each slot's visible part: from its top to the next one's, the next drawn over it.
    for (std::size_t k = 0; k < slots.size(); ++k) {
        const float top = at.y + tops[k];
        const float bottom = k + 1 < slots.size() ? std::min(at.y + tops[k + 1], top + kTabHeight)
                                                  : top + kTabHeight;
        slots[k].box = {pageRight, top, right, bottom};
    }
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const auto slotAt = [&](Slot::Kind kind) -> const Slot* {
        const auto found = std::ranges::find(slots, kind, &Slot::kind);
        return found != slots.end() ? &*found : nullptr;
    };
    const Slot* drop = slotAt(Slot::Kind::Drop);
    const bool overDrop =
        dragging_ && dragging_->moving && drop && drop->box.contains(mouse.x, mouse.y);

    // A tab's press, drag and release (P8i's plates): true once it moved, its click then ignored.
    // `chip`: the chip it carries; `sheet`: a pinned tab's index.
    std::optional<std::pair<Dragging, ImVec2>> dropped;  // applied after the loop
    const auto drag = [&](std::optional<std::size_t> sheet, std::size_t chip) {
        if (ImGui::IsItemActivated()) {
            dragging_ = Dragging{sheet, chip, mouse, false};
        }
        if (!dragging_ || dragging_->sheet != sheet) {
            return false;
        }
        if (PressCancelled() || Touch().cancelled) {  // a second finger: no drag
            dragging_.reset();
            return true;
        }
        const float slop = FingerPointer() ? kTapSlop : 3.0f;
        if (ImGui::IsItemActive() && !dragging_->moving &&
            std::hypot(mouse.x - dragging_->pressAt.x, mouse.y - dragging_->pressAt.y) > slop) {
            dragging_->moving = true;
        }
        const bool moving = dragging_->moving;
        if (ImGui::IsItemDeactivated()) {
            if (moving) {
                dropped = std::pair{*dragging_, mouse};
            }
            dragging_.reset();
        }
        return moving;
    };

    std::optional<std::size_t> closed;  // a pinned tab's ×, applied after the loop
    const std::optional<std::size_t> datasheetsChip =
        binder_.divider() == Divider::Datasheets && scene ? board.pointedComponent() : std::nullopt;
    PushFixedPageFont(PageFace::Text, kTabLabelScale);
    for (const Slot& slot : slots) {
        const Box& box = slot.box;
        const ImVec2 min{pageRight + kTabSetBack, box.y0};
        const ImVec2 max{right, box.y0 + kTabHeight};
        if (slot.kind == Slot::Kind::Drop) {
            DashedRect(list, min, max, overDrop ? kFocusGold : kCoverEdgeLight);
            continue;
        }
        if (slot.kind == Slot::Kind::Sheet) {
            const std::size_t chip = binder_.sheets()[slot.index];
            const bool open = binder_.sheet() == chip;
            const float closeWidth = open ? kControl : 0;
            ImGui::PushID("sheet");
            ImGui::PushID(static_cast<int>(chip));
            ImGui::SetCursorScreenPos({pageRight, box.y0});
            const bool clicked =
                ImGui::InvisibleButton("##tab", {right - pageRight - closeWidth, box.height()});
            const bool hovered = ImGui::IsItemHovered();
            const bool moved = drag(slot.index, chip);
            if (clicked && !moved) {
                binder_.openSheet(slot.index);
            }
            bool closeHovered = false;
            if (open) {
                ImGui::SetCursorScreenPos({right - closeWidth, box.y0});
                if (ImGui::InvisibleButton("##close", {closeWidth, box.height()})) {
                    closed = slot.index;
                }
                closeHovered = ImGui::IsItemHovered();
                ImGui::SetItemTooltip("Close this page");
            }
            ImGui::PopID();
            ImGui::PopID();
            const ImVec2 tabMin{open ? pageRight - 2 : min.x, box.y0};
            const float brightness = open ? 1.0f : hovered ? 0.96f : 0.88f;
            list.AddRectFilled(tabMin, max, Scaled(kSheetTab, brightness), 6.0f,
                               ImDrawFlags_RoundCornersRight);
            list.AddRect(tabMin, max, kTabRule, 6.0f, ImDrawFlags_RoundCornersRight);
            DrawSheetLabel(list, *scene, chip, min.x, right - closeWidth, box.y0);
            if (open) {  // the ×: a cross 10 px wide, darker when hovered
                const ImVec2 c{right - closeWidth / 2 - 2, box.y0 + kTabHeight / 2};
                const ImU32 ink = Scaled(kInk, 1, closeHovered ? 1.0f : 0.55f);
                constexpr float kArm = 5;
                list.AddLine({c.x - kArm, c.y - kArm}, {c.x + kArm, c.y + kArm}, ink, 2.0f);
                list.AddLine({c.x - kArm, c.y + kArm}, {c.x + kArm, c.y - kArm}, ink, 2.0f);
            }
            continue;
        }
        const std::size_t i = slot.index;
        const Tab& tab = kTabs[i];
        const bool open = binder_.divider() == tab.divider;
        const bool enabled = tab.divider != Divider::Repairs || scene;
        ImGui::SetCursorScreenPos({pageRight, box.y0});
        ImGui::PushID(static_cast<int>(i));
        const bool clicked = ImGui::InvisibleButton("##tab", {right - pageRight, box.height()});
        ImGui::PopID();
        const bool pointed = ImGui::IsItemHovered();
        const bool hovered = enabled && pointed;
        // The Datasheets tab on a chip's page carries that chip (P8o).
        bool moved = false;
        if (tab.divider == Divider::Datasheets && (datasheetsChip || dragging_)) {
            moved = drag(std::nullopt, dragging_ ? dragging_->chip : *datasheetsChip);
        }
        if (clicked && enabled && !moved) {
            binder_.turn(tab.divider);
        }
        const float brightness = open ? 1.0f : hovered ? 0.96f : 0.88f;
        const ImVec2 tabMin{open ? pageRight - 2 : min.x, box.y0};
        list.AddRectFilled(tabMin, max, Scaled(tab.colour, brightness, enabled ? 1.0f : 0.4f), 6.0f,
                           ImDrawFlags_RoundCornersRight);
        list.AddRect(tabMin, max, kTabRule, 6.0f, ImDrawFlags_RoundCornersRight);
        const ImVec2 text = ImGui::CalcTextSize(tab.label);
        list.AddText({min.x + (right - min.x - text.x) / 2, box.y0 + (kTabHeight - text.y) / 2},
                     Scaled(kInk, 1, enabled ? 1.0f : 0.4f), tab.label);
        if (pointed && !enabled) {
            ImGui::SetTooltip("No Board: no repairs");
        }
    }
    // The tab dragged, at the pointer, over the bench (the main viewport's foreground).
    if (dragging_ && dragging_->moving && scene) {
        ImDrawList& ghost = *ImGui::GetForegroundDrawList(ImGui::GetMainViewport());
        const ImVec2 half{(right - pageRight - kTabSetBack) / 2, kTabHeight / 2};
        const ImVec2 gMin{mouse.x - half.x, mouse.y - half.y};
        const ImVec2 gMax{mouse.x + half.x, mouse.y + half.y};
        ghost.AddRectFilled(gMin, gMax, Scaled(kSheetTab, 1, 0.9f), 6.0f,
                            ImDrawFlags_RoundCornersRight);
        ghost.AddRect(gMin, gMax, kTabRule, 6.0f, ImDrawFlags_RoundCornersRight);
        DrawSheetLabel(ghost, *scene, dragging_->chip, gMin.x, gMax.x, gMin.y);
    }
    ImGui::PopFont();

    if (dropped && scene) {
        const auto& [from, p] = *dropped;
        const bool off = p.x < at.x || p.y < at.y || p.x >= windowMax.x || p.y >= windowMax.y;
        if (off) {
            // Torn out: P8o phase 3.
        } else if (!from.sheet) {
            if (drop && drop->box.contains(p.x, p.y)) {
                binder_.pin(from.chip);
            }
        } else {
            // Onto another pinned tab or the dashed slot: its place in the column.
            std::vector<Box> column;
            for (const Slot& slot : slots) {
                if (slot.kind != Slot::Kind::Tab) {
                    column.push_back(slot.box);
                }
            }
            if (!column.empty() && p.x >= pageRight && p.x < right && p.y >= column.front().y0 &&
                p.y < column.back().y1) {
                const std::size_t to = std::min(BandAt(column, p.y), binder_.sheets().size() - 1);
                binder_.moveSheet(*from.sheet, to);
            }
        }
    }
    if (closed) {
        binder_.unpin(*closed);
    }
}

// The aA key: a small "a" and a large "A" over a pip for each reading size, the current one lit;
// a click steps to the next size (view/reading_size.hpp), and the player keeps it.
void ManualWindows::readingSizeKey() {
    const ImVec2 at = ImGui::GetWindowPos();
    const float w = ImGui::GetWindowWidth();
    const float h = ImGui::GetWindowHeight();
    const ImVec2 min{at.x + w - kSizeKeyRight - kSizeKeyWidth,
                     at.y + h - kCoverEdge - kSizeKeyHeight};
    const ImVec2 max{min.x + kSizeKeyWidth, min.y + kSizeKeyHeight};
    // On the cover, no part of the window's content (as CornerGrip): its place restored after.
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    const ImVec2 cursor = window->DC.CursorPos;
    const ImVec2 cursorMax = window->DC.CursorMaxPos;
    const ImVec2 idealMax = window->DC.IdealMaxPos;
    ImGui::SetCursorScreenPos(min);
    const bool clicked = ImGui::InvisibleButton("##reading size", {kSizeKeyWidth, kSizeKeyHeight});
    window->DC.CursorPos = cursor;
    window->DC.CursorMaxPos = cursorMax;
    window->DC.IdealMaxPos = idealMax;
    const bool hovered = ImGui::IsItemHovered();
    if (clicked) {
        const int size = NextReadingSize(ReadingSize());
        SetReadingSize(size);
        if (saveReadingSize_) {
            saveReadingSize_(size);
        }
    }
    if (hovered) {
        ImGui::SetTooltip("Text size");
    }
    ImDrawList& list = *ImGui::GetWindowDrawList();
    list.AddRectFilled(min, max, Scaled(kSizeKeyFill, hovered ? 1.15f : 1.0f), 5.0f);
    list.AddRect(min, max, kCoverEdgeLight, 5.0f, 0, 1.0f);
    // "a" and "A" on one baseline.
    constexpr float kSmall = 12, kLarge = 19;
    const float baseline = min.y + 20;
    float x = min.x + (kSizeKeyWidth - 20) / 2;
    for (const auto& [letter, size] : {std::pair{"a", kSmall}, std::pair{"A", kLarge}}) {
        PushFixedPageFont(PageFace::Bold, size / kPageFontSize);
        const float ascent = ImGui::GetFontBaked()->Ascent;
        list.AddText({x, baseline - ascent}, kSizeKeyInk, letter);
        x += ImGui::CalcTextSize(letter).x + 1;
        ImGui::PopFont();
    }
    // A pip a size, the current one lit.
    const float step = 8;
    const float left =
        min.x + kSizeKeyWidth / 2 - step * static_cast<float>(kReadingSizes.size() - 1) / 2;
    for (std::size_t i = 0; i < kReadingSizes.size(); ++i) {
        const bool lit = kReadingSizes[i] == ReadingSize();
        list.AddCircleFilled({left + step * static_cast<float>(i), min.y + 26}, 2.0f,
                             lit ? kSizeKeyInk : kSizeKeyPip);
    }
}

BinderPlace ManualWindows::shownPage(const BoardView& board) const {
    const Divider divider = binder_.divider();
    if (divider == Divider::Datasheets) {
        return {divider, board.scene() ? board.pointedComponent() : std::nullopt};
    }
    if (divider == Divider::Sheet) {
        return {divider, binder_.sheet()};
    }
    return {divider, divider == Divider::Contents ? binder_.contents() : std::nullopt};
}

void ManualWindows::visit(BoardView& board, std::optional<Binder::Visit> place) {
    if (!place) {
        return;
    }
    if (place->place.divider == Divider::Datasheets) {
        if (place->place.chip) {
            board.select(*place->place.chip);  // the page follows; the Board does not move
        } else {
            board.deselect();
        }
    }
    scrollOnce_ = place->scroll;
}

// The binder's keys above its page (P8j): Back and Forward, arrows as a browser's, each dimmed with
// nowhere to go; on a chip's page the list, its sign left of its word. Each a control high.
void ManualWindows::navigationKeys(BoardView& board, bool chip) {
    const float height = ControlHeight();
    const float r = height * 0.4f;  // the drawn sign's half size
    const float padding = ImGui::GetStyle().FramePadding.x;
    // `word` after its sign, else (##id) the sign alone, centred in a square key.
    const auto key = [&](const char* word, const char* tip, bool enabled, auto draw) {
        ImGui::BeginDisabled(!enabled);
        const bool alone = word[0] == '#';
        const float width = alone ? height : 2 * r + ImGui::CalcTextSize(word).x + padding * 2;
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, {1, 0.5f});
        const bool clicked = ImGui::Button(word, {width, height});
        ImGui::PopStyleVar();
        if (tip) {
            ImGui::SetItemTooltip("%s", tip);
        }
        const ImVec2 min = ImGui::GetItemRectMin();
        const float x = alone ? min.x + height / 2 : min.x + padding + r;
        draw(*ImGui::GetWindowDrawList(), ImVec2{x, min.y + height / 2}, r,
             ImGui::GetColorU32(ImGuiCol_Text));
        ImGui::EndDisabled();
        return clicked;
    };
    // An arrow's head, its tip `side` (-1 left, 1 right) of the centre.
    const auto arrow = [](float side) {
        return [side](ImDrawList& list, ImVec2 at, float r, ImU32 ink) {
            list.AddTriangleFilled({at.x + side * r * 0.45f, at.y},
                                   {at.x - side * r * 0.45f, at.y - r * 0.65f},
                                   {at.x - side * r * 0.45f, at.y + r * 0.65f}, ink);
        };
    };
    if (key("##back", "Back", binder_.canGoBack(), arrow(-1))) {
        visit(board, binder_.back());
    }
    ImGui::SameLine(0, 2);
    if (key("##forward", "Forward", binder_.canGoForward(), arrow(1))) {
        visit(board, binder_.forward());
    }
    if (chip) {
        ImGui::SameLine();
        const bool list =
            key("All chips", nullptr, true, [](ImDrawList& draw, ImVec2 at, float r, ImU32 ink) {
                for (int i = -1; i <= 1; ++i) {
                    const float y = at.y + static_cast<float>(i) * r * 0.55f;
                    draw.AddCircleFilled({at.x - r * 0.65f, y}, 1.4f, ink);
                    draw.AddLine({at.x - r * 0.3f, y}, {at.x + r * 0.6f, y}, ink, 1.6f);
                }
            });
        if (list) {
            binder_.showList();
            board.deselect();
        }
    }
    ImGui::Spacing();
}

void ManualWindows::datasheets(const Manuals& manuals, BoardView& board,
                               const LoadedCircuit& design) {
    const BoardScene* scene = board.scene();
    if (const auto chip = scene ? board.pointedComponent() : std::nullopt) {
        ImGui::PushID("chip");
        board.route(chip_.draw(*scene, *chip, manuals, design));
        ImGui::PopID();
        return;
    }
    ImGui::PushID("index");
    board.route(index(scene));
    ImGui::PopID();
}

TargetHits ManualWindows::index(const BoardScene* scene) {
    TargetHits hits;
    Title("Datasheets");
    ImGui::TextDisabled(scene ? "hover or click a chip, or a reference below" : "no Board");
    ImGui::Spacing();
    for (const IndexEntry& entry : index_) {
        ImGui::PushID(entry.part.c_str());
        TextFlow flow;
        flow.text(entry.part + "  ", kPageCode, false);  // a chip's page only (P8j): no sheet alone
        for (const std::string& reference : entry.references) {
            const TextFlow::Result link =
                flow.text(reference + " ", scene ? kPageLink : kInk, scene != nullptr);
            if (!scene || (!link.hovered && !link.clicked)) {
                continue;
            }
            if (const auto component = scene->componentIndex(reference)) {
                if (link.hovered) {
                    hits.hovered = BoardTarget::Part(*component);
                }
                if (link.clicked) {
                    hits.clicked = BoardTarget::Part(*component);
                }
            }
        }
        ImGui::PopID();
    }
    return hits;
}

}  // namespace bw
