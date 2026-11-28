#include "ui/tool_click.hpp"

#include <format>
#include <string_view>

#include "instruments/logic_analyzer.hpp"
#include "instruments/oscilloscope.hpp"
#include "view/board_scene.hpp"

namespace bw {

namespace {

bool SamePin(const PinRef& a, const PinRef& b) {
    return a.reference == b.reference && a.pin == b.pin;
}

// The pins a click names (P8m): a link's set, else the pick's pad alone; nullopt off a pad.
std::optional<PinSet> PinsClicked(const BoardClick& click, const Board& board) {
    if (click.set) {
        return click.set;
    }
    if (!click.pick || click.pick->hit.kind != HitKind::Pad) {
        return std::nullopt;
    }
    const BoardComponent& part = board.components[click.pick->hit.component];
    return PinSet{part.reference, {part.pads[click.pick->hit.index].number}, ""};
}

// The same two pins, either way round.
template <class Ends>
bool SameEnds(const Ends& x, const Ends& y) {
    return (SamePin(x.a, y.a) && SamePin(x.b, y.b)) || (SamePin(x.a, y.b) && SamePin(x.b, y.a));
}

}  // namespace

bool SameRepair(const RepairAction& a, const RepairAction& b) {
    return std::visit(
        Overloaded{
            [](const SwapRepair& x, const SwapRepair& y) { return x.reference == y.reference; },
            [](const ResolderRepair& x, const ResolderRepair& y) { return SamePin(x.pin, y.pin); },
            [](const WireRepair& x, const WireRepair& y) { return SameEnds(x, y); },
            [](const UnwireRepair& x, const UnwireRepair& y) { return SameEnds(x, y); },
            [](const UnbridgeRepair& x, const UnbridgeRepair& y) { return SameEnds(x, y); },
            [](const auto&, const auto&) { return false; },
        },
        a, b);
}

std::string ActionName(const RepairPlan& plan) {
    if (plan.tries.empty()) {
        return "";
    }
    return std::visit(Overloaded{
                          [](const SwapRepair& swap) { return "Swap " + swap.reference; },
                          [](const WireRepair&) { return std::string("Solder the wire"); },
                          [](const MendRepair&) { return std::string("Solder here"); },
                          [](const ResolderRepair&) { return std::string("Solder here"); },
                          [](const auto&) { return std::string("Cut here"); },
                      },
                      plan.tries.front());
}

bool OnClip(const BoardScene& scene, const Pick& press, const TestLead& clip, PickReach reach) {
    const auto at = scene.pick(clip.at, clip.layer, reach);
    return at && at->hit == press.hit;
}

std::optional<RepairPlan> ToolClick(Owner owner, const BoardClick& click, Session& session,
                                    const BoardView& boardView, PencilMarks& marks, WireDraft& wire,
                                    const std::function<void(std::string)>& refuse) {
    const auto& pick = click.pick;
    std::optional<RepairPlan> plan;  // a tool that needs the power off (P6o)
    const std::optional<PinSet> pins = PinsClicked(click, *session.drawnBoard());
    if (const auto refusal = pins ? SetRefusal(owner, pins->pins.size()) : std::nullopt) {
        refuse(*refusal);  // a Pin Group's link to a tool taking one pin (P8m)
        return plan;
    }
    switch (owner) {
    case Owner::Probe:
        if (!pick) {
            session.probe().touch(std::nullopt);  // bare Board: the tip lifted (P6o)
        } else if (pick->hit.kind != HitKind::Component) {
            session.probe().touch(ProbeTip{pick->contact, pick->layer});
        }
        break;
    case Owner::Puller:
        if (click.component) {
            plan = RepairPlan{
                {SwapRepair{session.drawnBoard()->components[*click.component].reference}},
                click.component,
                ""};
        }
        break;
    case Owner::Iron: {
        // A chip pin is resoldered, else a crack mended (a mend is always Done: Session);
        // on the Board only, so a click beside it never power-cycles.
        if (!InsideOutline(boardView.scene()->outline(), click.at)) {
            break;
        }
        plan = RepairPlan{};
        if (pick && pick->hit.kind == HitKind::Pad) {
            const BoardComponent& part = session.drawnBoard()->components[pick->hit.component];
            plan->tries.push_back(
                ResolderRepair{{part.reference, part.pads[pick->hit.index].number}});
        }
        plan->tries.push_back(pick && pick->hit.kind == HitKind::Trace
                                  ? MendRepair{pick->layer, pick->contact}
                                  : MendRepair{click.active, click.at});
        break;
    }
    case Owner::Cutters: {
        constexpr std::string_view kCutRefusal = "Cut: click a trace or a wire";
        if (const auto bodge = boardView.wireAt(click.at)) {
            const WireEnds& w = session.machine()->wires()[*bodge];
            plan = RepairPlan{{UnwireRepair{w.a, w.b}}, std::nullopt, std::string(kCutRefusal)};
        } else if (const auto bridge = boardView.bridgeAt(click.at)) {
            const WireEnds& b = session.machine()->bridges()[*bridge];
            plan = RepairPlan{{UnbridgeRepair{b.a, b.b}}, std::nullopt, std::string(kCutRefusal)};
        } else if (!pick || pick->hit.kind != HitKind::Trace) {
            refuse(std::string(kCutRefusal));
        } else if (boardView.scene()->board().traces[pick->hit.index].mid) {
            refuse("Cut: straight traces only");
        } else {
            plan = RepairPlan{
                {CutRepair{pick->layer, pick->contact}}, std::nullopt, std::string(kCutRefusal)};
        }
        break;
    }
    case Owner::Wire: {
        if (!pick || pick->hit.kind != HitKind::Pad) {
            if (click.from) {
                wire.start.reset();  // a dragged wire dropped
            }
            refuse("Wire: solder to pins only");
            break;
        }
        const auto pinOf = [&](const Pick& at) {
            const BoardComponent& part = session.drawnBoard()->components[at.hit.component];
            return PinRef{part.reference, part.pads[at.hit.index].number};
        };
        const PinRef end = pinOf(*pick);
        if (click.from) {  // dragged from one pin to another: a click-started wire dropped
            wire.start.reset();
            if (const PinRef start = pinOf(*click.from);
                start.reference != end.reference || start.pin != end.pin) {
                plan = RepairPlan{{WireRepair{start, end}}, std::nullopt, ""};
            }
            break;
        }
        const Pad& pad =
            session.drawnBoard()->components[pick->hit.component].pads[pick->hit.index];
        if (!wire.start) {  // the first pin, with the power on too
            wire.start = end;
            wire.at = pad.position;
            break;
        }
        if (wire.start->reference != end.reference || wire.start->pin != end.pin) {
            plan = RepairPlan{{WireRepair{*wire.start, end}}, std::nullopt, ""};
        }
        wire.start.reset();  // the same pin again: cancelled
        break;
    }
    case Owner::Analyzer:
    case Owner::Scope: {
        const bool isClip = owner == Owner::Analyzer;
        if (!pick || pick->hit.kind == HitKind::Component) {
            break;
        }
        if (!AcceptsLead(LeadKind::Attached, pick->hit.kind)) {
            refuse(std::format("{}: attaches to pins only", isClip ? "Clip" : "Hook"));
            break;
        }
        const BoardComponent& part = session.drawnBoard()->components[pick->hit.component];
        const std::string& pin = part.pads[pick->hit.index].number;
        if (!session.padLead(part.reference, pin)) {  // any pin: a chip's, a resistor's…
            refuse(std::format("{}: attaches to pins only", isClip ? "Clip" : "Hook"));
            break;
        }
        if (isClip) {  // the set clicked (P8m); Shift or BUS: a pin's Pin Group
            AnalyzerSetup& analyzer = session.analyzer();
            PinSet set = *pins;
            if (click.shift && set.pins.size() == 1) {
                set = analyzer.pinGroupOf(set.reference, set.pins.front()).value_or(set);
            }
            if (analyzer.clipped(set)) {
                analyzer.unclip(set);
            } else if (const auto clipped = analyzer.clip(set); !clipped) {
                refuse("Clip: " + clipped.error());
            }
        } else {
            if (const auto channel = session.scope().hookAt(part.reference, pin)) {
                session.scope().unhook(*channel);
            } else if (!session.scope().hook(part.reference, pin)) {
                refuse(std::format("Hook: all {} channels used", kScopeChannels));
            }
        }
        break;
    }
    case Owner::Pencil:
        if (!InsideOutline(boardView.scene()->outline(), click.at)) {
            break;  // on the Board only (P6o)
        }
        if (click.shift) {
            marks.clear(click.at, boardView.markReach());
        } else {
            marks.click(click.at, boardView.scene()->bodyAt(click.at), boardView.markReach());
        }
        break;
    case Owner::Meter:  // Volts: the press measured, the click nothing more (P8g)
        if (session.meter().mode() != MeterMode::Continuity || !pick ||
            !AcceptsLead(LeadKind::Held, pick->hit.kind)) {
            break;
        }
        if (const auto& black = session.meter().black()) {
            if (OnClip(*boardView.scene(), *pick, *black, boardView.pickReach())) {
                session.meter().unclip();
            }  // elsewhere: the red Lead's press measured
        } else {
            session.meter().clip({pick->contact, pick->layer,
                                  LeadLabel(*boardView.scene(), pick->hit, pick->layer)});
        }
        break;
    }
    return plan;
}

}  // namespace bw
