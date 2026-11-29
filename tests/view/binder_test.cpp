#include "view/binder.hpp"

#include <vector>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace bw;

TEST_CASE("binder: comes out at the User Manual, even with a chip selected", "[binder]") {
    Binder binder;
    binder.frame(false, 3);
    binder.frame(true, 3);
    CHECK(binder.divider() == Divider::User);
    binder.frame(true, 3);
    CHECK(binder.divider() == Divider::User);  // the same selection does not turn it
}

TEST_CASE("binder: a selection while out turns to Datasheets from any divider", "[binder]") {
    for (const Divider from : {Divider::User, Divider::Service, Divider::Repairs}) {
        Binder binder;
        binder.frame(true, std::nullopt);
        binder.turn(from);
        binder.frame(true, std::nullopt);
        CHECK(binder.divider() == from);
        binder.frame(true, 2);
        CHECK(binder.divider() == Divider::Datasheets);
    }
    Binder binder;
    binder.frame(true, 2);
    binder.turn(Divider::Service);
    binder.frame(true, 5);  // another chip
    CHECK(binder.divider() == Divider::Datasheets);
}

TEST_CASE("binder: a deselection does not turn it", "[binder]") {
    Binder binder;
    binder.frame(true, 2);
    binder.turn(Divider::Service);
    binder.frame(true, std::nullopt);
    CHECK(binder.divider() == Divider::Service);
}

TEST_CASE("binder: a selection made while away does not turn it when it comes out", "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    binder.turn(Divider::Service);
    binder.frame(false, std::nullopt);
    binder.frame(false, 4);
    binder.frame(true, 4);
    CHECK(binder.divider() == Divider::User);
}

TEST_CASE("binder: show picks the divider it comes out at, once", "[binder]") {
    Binder binder;
    binder.show(Divider::Datasheets);
    binder.frame(true, 1);  // --manual datasheet --probe U1.1: the start-up selection seen
    CHECK(binder.divider() == Divider::Datasheets);
    binder.frame(true, 1);
    CHECK(binder.divider() == Divider::Datasheets);
    binder.turn(Divider::Repairs);
    binder.frame(false, 1);
    binder.frame(true, 1);
    CHECK(binder.divider() == Divider::User);

    Binder user;
    user.show(Divider::User);
    user.frame(true, 1);  // --manual user --probe U1.1
    user.frame(true, 1);
    CHECK(user.divider() == Divider::User);
}

TEST_CASE("binder: a memory chip's window opens Contents, out or away", "[binder]") {
    Binder away;
    CHECK_FALSE(away.contents().has_value());
    away.frame(false, std::nullopt);
    away.openContents(4);
    away.frame(true, std::nullopt);  // the click brings it out
    CHECK(away.divider() == Divider::Contents);
    CHECK(away.contents() == std::size_t{4});

    Binder out;
    out.frame(true, std::nullopt);
    out.turn(Divider::Service);
    out.openContents(7);
    CHECK(out.divider() == Divider::Contents);
    out.frame(true, std::nullopt);
    CHECK(out.divider() == Divider::Contents);
    out.frame(true, 2);  // a chip selected: its datasheet
    CHECK(out.divider() == Divider::Datasheets);
    CHECK(out.contents() == std::size_t{7});  // the tab stays
    out.frame(false, 2);
    out.frame(true, 2);  // out again from the shelf: the User Manual, not Contents
    CHECK(out.divider() == Divider::User);
}

TEST_CASE("binder: tabs a step apart", "[binder]") {
    // Four tabs of 44 px from 30 px down a binder 500 px tall: 50 px apart, as drawn since P6e.
    CHECK(TabTops(4, 30, 486, 44, 50) == std::vector<float>{30, 80, 130, 180});
    CHECK(TabTops(6, 30, 486, 44, 50) == std::vector<float>{30, 80, 130, 180, 230, 280});
    // The first size's height (500 px for 600 wide) takes six: the last ends at 324.
    CHECK(TabTops(6, 30, 500 - 14, 44, 50).back() + 44 <= 500 - 14);
}

TEST_CASE("binder: six tabs in the smallest binder", "[binder]") {
    // 292 px, reached by a drag (500 wide, 0.7 of its proportions): the six close up, evenly, and
    // the last ends inside the cover.
    const float bottom = 292 - 14;
    const std::vector<float> tops = TabTops(6, 30, bottom, 44, 50);
    REQUIRE(tops.size() == 6);
    CHECK(tops.front() == 30);
    CHECK(tops.back() + 44 <= bottom + 0.01f);
    for (std::size_t i = 1; i < tops.size(); ++i) {
        const float step = tops[i] - tops[i - 1];
        CHECK(step > 38);  // less than the tab's 44: they overlap a little, all still clickable
        CHECK(step < 50);
        CHECK(step == Catch::Approx(tops[1] - tops[0]));
    }
    // Five fit there as they are.
    CHECK(TabTops(5, 30, bottom, 44, 50) == std::vector<float>{30, 80, 130, 180, 230});
}

TEST_CASE("binder: one tab, none", "[binder]") {
    CHECK(TabTops(1, 30, 100, 44, 50) == std::vector<float>{30});
    CHECK(TabTops(0, 30, 100, 44, 50).empty());
    // No room at all: the tabs pile up at the top, never above it.
    CHECK(TabTops(3, 30, 40, 44, 50) == std::vector<float>{30, 30, 30});
}

TEST_CASE("binder: a memory chip selected offers its Contents, turning nothing", "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    CHECK_FALSE(binder.contents().has_value());
    binder.frame(true, 7, true);  // a memory chip selected: its tab is there
    CHECK(binder.contents() == 7);
    CHECK(binder.divider() == Divider::Datasheets);  // as any selection: no turn to Contents
    binder.openContents(3);                          // another chip's window clicked
    CHECK(binder.contents() == 3);
    CHECK(binder.divider() == Divider::Contents);
    binder.frame(true, 7, true);  // the same selection, the next frame: not undone
    CHECK(binder.contents() == 3);
    binder.frame(true, 9, false);  // a chip without contents: the tab stays as it was
    CHECK(binder.contents() == 3);
}

// Back and Forward (P8j): the places left by a move, never by a hover.

TEST_CASE("binder: back after a tab", "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    CHECK_FALSE(binder.canGoBack());  // coming out is no move
    binder.turn(Divider::Service);
    binder.frame(true, std::nullopt);
    binder.scrolled({Divider::Service, std::nullopt}, 420);
    binder.turn(Divider::Datasheets);
    REQUIRE(binder.canGoBack());
    const auto back = binder.back();
    REQUIRE(back.has_value());
    CHECK(back->place == BinderPlace{Divider::Service, std::nullopt});
    CHECK(back->scroll == 420);
    CHECK(binder.divider() == Divider::Service);
    CHECK(binder.back()->place == BinderPlace{Divider::User, std::nullopt});
    CHECK_FALSE(binder.canGoBack());
    CHECK_FALSE(binder.back());
}

TEST_CASE("binder: back after a selection restores the chip without a new move", "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    binder.turn(Divider::Datasheets);
    binder.frame(true, 5);  // U5 selected on the Board
    binder.frame(true, 7);  // then U7: a move on Datasheets too
    const auto back = binder.back();
    REQUIRE(back.has_value());
    CHECK(back->place == BinderPlace{Divider::Datasheets, 5});
    CHECK(binder.here() == BinderPlace{Divider::Datasheets, 5});
    binder.frame(true, 5);  // the caller selected U5 on the Board: no new move
    CHECK(binder.back()->place == BinderPlace{Divider::Datasheets, std::nullopt});  // the list
    CHECK(binder.back()->place == BinderPlace{Divider::User, std::nullopt});
    CHECK_FALSE(binder.canGoBack());
}

TEST_CASE("binder: a Service Manual step, a chip, back", "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    binder.turn(Divider::Service);
    binder.frame(true, std::nullopt);
    binder.scrolled({Divider::Service, std::nullopt}, 900);
    binder.frame(true, 5);  // a link to U5: selected, Datasheets
    CHECK(binder.divider() == Divider::Datasheets);
    binder.scrolled({Divider::Datasheets, 5}, 120);
    const auto back = binder.back();
    REQUIRE(back.has_value());
    CHECK(back->place.divider == Divider::Service);
    CHECK(back->scroll == 900);
}

TEST_CASE("binder: only the page drawn keeps its scroll", "[binder]") {
    Binder binder;
    binder.frame(true, 5);
    binder.turn(Divider::Datasheets);
    binder.scrolled({Divider::Datasheets, 5}, 300);
    binder.scrolled({Divider::Datasheets, 7}, 0);  // U7 hovered: its own page, not U5's
    binder.frame(true, 7);
    CHECK(binder.back()->scroll == 300);
}

TEST_CASE("binder: no move, nothing kept", "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    binder.turn(Divider::User);  // where it is
    binder.frame(true, std::nullopt);
    binder.frame(true, std::nullopt);
    CHECK_FALSE(binder.canGoBack());
    binder.frame(true, 3);  // a selection on the User Manual turns to Datasheets
    binder.frame(false, 3);
    binder.frame(true, 3);  // put away and out again: no move
    CHECK(binder.back()->place == BinderPlace{Divider::User, std::nullopt});
    CHECK_FALSE(binder.canGoBack());
}

TEST_CASE("binder: a place left twice is kept once, the oldest dropped past the limit",
          "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    binder.turn(Divider::Service);
    binder.turn(Divider::User);
    binder.turn(Divider::Service);
    binder.turn(Divider::User);
    int count = 0;
    while (binder.back()) {
        ++count;
    }
    CHECK(count == 4);  // User, Service, User, Service: each left once in turn

    Binder many;
    many.frame(true, std::nullopt);
    for (std::size_t i = 1; i <= kHistory + 1; ++i) {
        many.frame(true, i);
    }
    std::size_t kept = 0;
    while (many.back()) {
        ++kept;
    }
    CHECK(kept == kHistory);
}

TEST_CASE("binder: all chips is a move, back to Contents stays on Contents", "[binder]") {
    Binder binder;
    binder.frame(true, 4);
    binder.openContents(4);
    CHECK(binder.divider() == Divider::Contents);
    binder.turn(Divider::Datasheets);
    binder.frame(true, 4);
    binder.showList();
    binder.frame(true, std::nullopt);  // the caller deselected: no second move
    CHECK(binder.here() == BinderPlace{Divider::Datasheets, std::nullopt});
    CHECK(binder.back()->place == BinderPlace{Divider::Datasheets, 4});
    CHECK(binder.back()->place == BinderPlace{Divider::Contents, 4});
    CHECK(binder.divider() == Divider::Contents);
    CHECK(binder.contents() == 4);
}

TEST_CASE("binder: forward undoes back, a new move clears it", "[binder]") {
    Binder binder;
    binder.frame(true, std::nullopt);
    binder.turn(Divider::Datasheets);
    binder.frame(true, 5);  // U5
    binder.scrolled({Divider::Datasheets, 5}, 250);
    binder.frame(true, 7);  // U7
    binder.scrolled({Divider::Datasheets, 7}, 80);
    CHECK_FALSE(binder.canGoForward());
    REQUIRE(binder.back()->place == BinderPlace{Divider::Datasheets, 5});
    binder.frame(true, 5);  // the caller selected U5: no move, U7 still ahead
    REQUIRE(binder.canGoForward());
    const auto forward = binder.forward();
    REQUIRE(forward.has_value());
    CHECK(forward->place == BinderPlace{Divider::Datasheets, 7});
    CHECK(forward->scroll == 80);
    CHECK(binder.here() == BinderPlace{Divider::Datasheets, 7});
    binder.frame(true, 7);
    CHECK_FALSE(binder.canGoForward());
    CHECK(binder.back()->place == BinderPlace{Divider::Datasheets, 5});  // U5 again, once
    binder.frame(true, 5);
    binder.turn(Divider::Service);  // a new move: nothing ahead
    CHECK_FALSE(binder.canGoForward());
    CHECK_FALSE(binder.forward());
    CHECK(binder.back()->place == BinderPlace{Divider::Datasheets, 5});
}

// P8o: pinned sheets.

namespace {

// Out on Datasheets at `chip`, selected on the Board.
Binder OnChip(std::size_t chip) {
    Binder binder;
    binder.frame(true, std::nullopt);
    binder.frame(true, chip);
    return binder;
}

}  // namespace

TEST_CASE("binder: a pinned sheet opens on its tab", "[binder]") {
    Binder binder = OnChip(5);
    REQUIRE(binder.pin(5));
    CHECK(binder.sheets().size() == 1);
    CHECK(binder.divider() == Divider::Sheet);
    CHECK(binder.sheet() == 5);
    CHECK(binder.here() == BinderPlace{Divider::Sheet, 5});
    const auto back = binder.back();
    REQUIRE(back.has_value());
    CHECK(back->place == BinderPlace{Divider::Datasheets, 5});
    CHECK_FALSE(binder.sheet().has_value());
}

TEST_CASE("binder: three at most, a chip once", "[binder]") {
    Binder binder = OnChip(1);
    CHECK(binder.pin(1));
    CHECK(binder.pin(2));
    CHECK(binder.pin(3));
    CHECK(binder.full());
    CHECK_FALSE(binder.pin(4));
    CHECK(binder.sheet() == 3);
    CHECK(binder.pin(2));  // already pinned: its tab opened
    CHECK(binder.sheet() == 2);
    CHECK(std::vector(binder.sheets().begin(), binder.sheets().end()) ==
          std::vector<std::size_t>{1, 2, 3});
}

TEST_CASE("binder: a selection does not turn a pinned sheet", "[binder]") {
    Binder binder = OnChip(5);
    binder.pin(5);
    const bool before = binder.canGoBack();
    binder.frame(true, 7);  // U7 clicked on the Board
    CHECK(binder.divider() == Divider::Sheet);
    CHECK(binder.sheet() == 5);
    binder.frame(true, std::nullopt);
    binder.frame(true, 9);
    CHECK(binder.sheet() == 5);
    CHECK(binder.canGoBack() == before);
    binder.turn(Divider::Datasheets);
    CHECK(binder.here() == BinderPlace{Divider::Datasheets, 9});    // the selection remembered
    CHECK(binder.back()->place == BinderPlace{Divider::Sheet, 5});  // the selections: no move
    CHECK(binder.back()->place == BinderPlace{Divider::Datasheets, 5});
}

TEST_CASE("binder: unpinning the open sheet turns to Datasheets", "[binder]") {
    Binder binder = OnChip(1);
    binder.pin(1);
    binder.pin(2);  // open
    binder.unpin(0);
    CHECK(binder.sheet() == 2);  // another one: the open one stays
    binder.unpin(0);
    CHECK(binder.sheets().empty());
    CHECK(binder.here() == BinderPlace{Divider::Datasheets, 1});
    CHECK(binder.back()->place == BinderPlace{Divider::Datasheets, 2});  // its tab gone
    CHECK(binder.here() == BinderPlace{Divider::Datasheets, 2});
}

TEST_CASE("binder: pinned sheets reordered", "[binder]") {
    Binder binder = OnChip(1);
    binder.pin(1);
    binder.pin(2);
    binder.pin(3);
    binder.openSheet(0);
    const auto order = [&] { return std::vector(binder.sheets().begin(), binder.sheets().end()); };
    binder.moveSheet(0, 2);
    CHECK(order() == std::vector<std::size_t>{2, 3, 1});
    CHECK(binder.sheet() == 1);  // the open one stays open
    binder.moveSheet(2, 0);
    CHECK(order() == std::vector<std::size_t>{1, 2, 3});
    binder.moveSheet(1, 1);
    CHECK(order() == std::vector<std::size_t>{1, 2, 3});
}

TEST_CASE("binder: back to a pinned sheet, and to one unpinned", "[binder]") {
    Binder binder = OnChip(1);
    binder.pin(1);
    binder.pin(2);
    binder.scrolled({Divider::Sheet, 1}, 300);
    binder.openSheet(0);
    binder.scrolled({Divider::Sheet, 1}, 640);
    binder.turn(Divider::Service);
    auto back = binder.back();
    REQUIRE(back.has_value());
    CHECK(back->place == BinderPlace{Divider::Sheet, 1});
    CHECK(back->scroll == 640);  // its own scroll, not Datasheets'
    CHECK(binder.sheet() == 1);
    back = binder.back();
    CHECK(back->place == BinderPlace{Divider::Sheet, 2});
    binder.unpin(0);   // U1's tab gone while on U2
    binder.forward();  // to U1: no tab, so Datasheets at U1
    CHECK(binder.here() == BinderPlace{Divider::Datasheets, 1});
}

TEST_CASE("binder: pinned while away is no move", "[binder]") {
    Binder binder;
    CHECK(binder.pin(4));  // --sheets U4,U6 before the first frame
    CHECK(binder.pin(6));
    CHECK_FALSE(binder.sheet().has_value());
    binder.show(Divider::Sheet);
    binder.frame(true, std::nullopt);
    CHECK(binder.here() == BinderPlace{Divider::Sheet, 4});
    CHECK_FALSE(binder.canGoBack());
    Binder none;
    none.show(Divider::Sheet);  // no pinned one: the User Manual
    none.frame(true, std::nullopt);
    CHECK(none.divider() == Divider::User);
}

TEST_CASE("binder: nine tabs 40 px apart at the least height", "[binder]") {
    const float bottom = TabsBottom(9, 30, 44);
    CHECK(bottom == 30 + 8 * 40 + 44);
    const std::vector<float> tops = TabTops(9, 30, bottom, 44, 50);
    REQUIRE(tops.size() == 9);
    CHECK(tops.back() + 44 <= bottom + 0.01f);
    for (std::size_t i = 1; i < tops.size(); ++i) {
        CHECK(tops[i] - tops[i - 1] >= kMinTabStep - 0.01f);
    }
    // Six need less than the binder's least (350 px tall, its bottom 300): unchanged.
    CHECK(TabsBottom(6, 30, 44) < 350 - 50);
    CHECK(TabsBottom(1, 30, 44) == 74);
    CHECK(TabsBottom(0, 30, 44) == 30);
}
