# P8o — Pinned sheets

Roadmap step P8o (ARCHITECTURE.md#roadmap): several chips' pages at hand. The Datasheets tab, dragged onto a dashed slot below it, pins its chip's page on a tab of its own, which the Board's hovers and selections no longer change; up to three, reordered by dragging, closed by their ×; one dragged off the binder becomes a torn-out page on the bench. Design: [PINNED_SHEETS_DESIGN.md](PINNED_SHEETS_DESIGN.md). Plan: [PINNED_SHEETS_PLAN.md](PINNED_SHEETS_PLAN.md).

## Why

The binder shows one chip's page, the hovered or selected chip's (P8j). Following a signal through a chip into the next one, the player reads the 6502's pinout, clicks the 6530, and the 6502's page is gone; a hover on the way changes the page under the pointer. P8j left "keeping two chips at hand (tabs, torn-out pages)" for later: this is it.

## User decisions

The user's proposal, then four questions (the user, 2026-11-29):

- Below the Datasheets tab, a slot drawn in dashes says something can be dropped there. Dragging the Datasheets tab onto it adds a tab named after the chip shown. A pinned tab shows that chip's page, unchanged by the Board's hovers and clicks and by a manual's links; hovering and clicking on the pinned page still act on the Board.
- A new dashed slot follows the last pinned tab, until **three** are pinned: then no slot.
- The open pinned tab has a × that closes it. Pinned tabs are reordered by dragging them.
- A pinned tab **dragged off the binder** becomes a floating page on the bench (not a double-click).
- A selection on the Board while a pinned tab is open **leaves the binder on it**; the Datasheets tab follows the selection unseen.
- A torn-out page's × throws it away; torn-out pages **do not count** toward the three.

Chosen without asking (overturn any):

- A pinned tab is labelled by the chip's reference over its Part (`U1` / `6502`), like `User` / `Manual`, in Datasheets' blue, a shade lighter; the Part shrunk to fit.
- A dropped sheet opens at once on its new tab (the player sees what was pinned).
- A chip already pinned is not pinned twice: dropping it opens its tab. A chip already torn out is not torn out twice: its page comes to the front.
- The Datasheets tab dragged off the binder tears out its chip's page directly (one rule: a chip's tab dropped off the binder is torn out); the same with three pinned.
- Closing or tearing out the open pinned tab turns the binder to Datasheets.
- A pinned page keeps its own scroll. Back and Forward (◀ ▶) stay above it, as above every page (P8j); All chips does not. Back to a pinned page whose tab is gone shows that chip on Datasheets.
- The Datasheets page follows the Board's own hover and the selection, as now: a hover on a pinned or torn-out page marks the Board but does not change it. A click there that selects a chip (its title's reference) turns a binder open on another divider to Datasheets, as any selection does; on a pinned tab it stays (above).
- The tabs keep at least 40 px apart: with more of them, the binder's least height grows (a binder shorter than that grows to it). A tab answers on its part not covered by the next.
- With no Board there is no chip's page: no dashed slot.
- A second finger during a drag cancels it (P8f).
- Pinned tabs and torn-out pages last as long as the bench: never saved, kept while the binder is put away.
- A torn-out page is a page of the binder's paper with its punched holes and a torn left edge, at the binder page's size, where it was dropped (on the bench: a binder popped out drops it at the nearest point of the bench). It is moved by its margin, scrolled by a drag on its text (P8f), resized by its grip or a pinch, put away by its ×; it is never popped out to a desktop window and never fills the bench. The aA key's reading size applies to it.

## What the player sees

1. The binder's tabs, top to bottom: User Manual, Service Manual, Datasheets, the pinned tabs, the dashed slot (while fewer than three are pinned), Repairs, then Contents and Give up when they show: nine at most. Closer together in a short binder, as now (`TabTops`), never under 40 px apart.
2. The Datasheets tab, open on a chip's page (not All chips), pressed and dragged past the slop (3 px, a finger's 10): a ghost of the tab, named after the chip, follows the pointer; the dashed slot lights while the pointer is over it. Dropped on it: a tab `U1` / `6502`, open. Dropped elsewhere on the binder: nothing.
3. On a pinned tab: the chip's page as Datasheets draws it, without All chips. Hovering the Board, clicking another chip there, a link in a manual: the page stays. Hovering a pin on it marks the Board; clicking a pin or a link acts as on Datasheets (frame, select, measure, clip).
4. The open pinned tab: a × at its right; a click closes the tab and turns the binder to Datasheets.
5. A pinned tab dragged up or down the tab strip: dropped on another pinned tab or on the slot, it moves there; the others close up.
6. A pinned tab or the Datasheets tab on a chip's page dropped off the binder: a torn-out page of that chip where it was dropped; a pinned tab leaves the binder (the slot comes back if it was full).
7. A torn-out page: the chip's page on paper, a torn left edge with three holes, a × in its corner, a grip in the other; several at once; each acts on the Board as a pinned page does (§3).
8. `bw_ui … --sheets U1,U3:out` starts with U1 pinned and U3 torn out; a pinned one brings the binder out, at `--manual`'s divider, else at the first pinned tab (`--manual sheet` says so too). Back is dim at start: pinning before the binder is out is no move.

## What is new

1. **Pinned sheets in the binder's model** (`src/view/binder`): a new page, `Divider::Sheet`, its chip one of the pinned; pin, unpin, move, open; at most three; a selection does not turn it; Back and Forward through it.
2. **Pinned tabs and the dashed slot** (`src/ui/manual_window`): drawn among the tabs, dragged, dropped, closed; the pinned page.
3. **Torn-out pages** (`src/ui/sheet_window`, new): the floating chip's page and its paper; the binder's paper colours shared (`src/ui/paper`, new).
4. **Flags** (`src/view/bench_options`, `src/ui/bench_setup`, `src/ui/main`): `--sheets REF[:out],...`, `--manual sheet`; an unknown reference refused with the usage, as `--contents`'s.

Untouched: the kernel, Parts, Machines, the Board view (a page's hits reach it through `BoardView::route` as now), the chip page itself (`ChipPanel`).

## Tests

- Unit (`[binder]`): `binder: a pinned sheet opens on its tab`, `binder: three at most, a chip once`, `binder: a selection does not turn a pinned sheet`, `binder: unpinning the open sheet turns to Datasheets`, `binder: pinned sheets reordered`, `binder: back to a pinned sheet, and to one unpinned`, `binder: pinned while away is no move`, `binder: nine tabs 40 px apart at the least height`.
- Unit (`[view]`): `bench options: a file's bench flags` gains `--sheets` and `--manual sheet`; `bench options: usage errors` gains a fourth pinned sheet, a bad `:` suffix, `--manual sheet` without a pinned one; `bench options: the usage lists every flag` gains `sheet` and `--sheets`.
- Screenshots (release, viewed): the BW-1 with `--sheets U1,U2` (the binder out at U1: two pinned tabs, the slot, U1's page while U5 is selected); three pinned (no slot, nine tabs in the least height); `--sheets U1:out,U2` (a torn-out page beside the binder); a scripted finger dragging the Datasheets tab onto the slot (`--drag`; one shot mid-drag, the ghost and the lit slot, one after), and a pinned tab off the binder.
- Speed: the BW-80 with three pinned tabs and two torn-out pages: ratio and UI ms against the same bench without them.
- Sanitizers: the `[binder]` cases under debug once (new C++ logic; no kernel, Part, builder or device change).
- The web preset built (phases 2 and 3). The full release suite.
- Only the user: the mouse's drag (scripted drags are a finger's), the look of the tabs and of a torn-out page, on the Mac and an iPad.

## Later

- A torn-out page popped out to a desktop window, or dragged back into the binder.
- A chip dragged straight from the Board or from a link onto the slot.
- Pinned sheets saved across launches.
