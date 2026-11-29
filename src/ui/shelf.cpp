#include "ui/shelf.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>

#include "ui/bench.hpp"
#include "ui/brief_window.hpp"
#include "ui/instrument_marks.hpp"
#include "ui/knob_window.hpp"
#include "ui/manual_window.hpp"
#include "ui/tv_window.hpp"
#include "ui/window_order.hpp"
#include "view/machine_slot.hpp"
#include "view/shelf_layout.hpp"

namespace bw {

namespace {

constexpr auto kReasonTime = std::chrono::seconds(2);
constexpr float kGrayed = 0.35f;
// The trays (P6o): recessed, a shade lighter than the wood, a dark line along the top.
constexpr float kTrayPad = 4.0f;
constexpr ImU32 kTray = IM_COL32(62, 50, 40, 255);
constexpr ImU32 kTrayDivider = IM_COL32(36, 29, 23, 255);
constexpr ImU32 kHover = IM_COL32(255, 255, 255, 40);
constexpr ImVec4 kAmber{1.0f, 0.7f, 0.1f, 1.0f};
constexpr ImVec4 kPlain{0.92f, 0.92f, 0.92f, 1.0f};

enum class Tray : std::uint8_t { Leave, Controls, Tools, Instruments, Machine };

struct Entry {
    Item item;
    const char* name;
    Tray tray;
    float width;  // in cells; the Machine slot's from its devices
};

// The fixed order, the same on every Machine.
constexpr std::array<Entry, 17> kItems{{
    {Item::Leave, "Back to the Machines", Tray::Leave, 1},
    {Item::Settings, "Settings: windows in the app or on the desktop", Tray::Leave, 1},
    {Item::Power, "Power", Tray::Controls, 1},
    {Item::RunSwitch,
     "Pause, slow motion (a quarter of real time), real time, or as fast as possible",
     Tray::Controls, 2},
    {Item::Reset, "Reset: undo every repair; the pencil marks stay", Tray::Controls, 1},
    {Item::Pencil, "Grease pencil: mark the Board; click a mark: dot, check, cross, none",
     Tray::Tools, 1},
    {Item::Puller, "Chip puller: swap a chip", Tray::Tools, 1},
    {Item::Iron, "Soldering iron: mend a crack, resolder a chip pin", Tray::Tools, 1},
    {Item::Cutters, "Cutters: cut a trace or a wire", Tray::Tools, 1},
    {Item::Wire, "Wire: solder a bodge wire between two pins", Tray::Tools, 1},
    {Item::Probe, "Logic probe: touch any copper; HIGH, LOW, PULSE", Tray::Instruments, 2},
    {Item::Analyzer, "Logic Analyzer: click a chip pin; its pin / bus switch: a whole bus",
     Tray::Instruments, 1},
    {Item::Scope, "Oscilloscope: click a chip pin (4 channels)", Tray::Instruments, 1},
    {Item::Meter, "Multimeter: hold on copper; volts, or continuity with the power off",
     Tray::Instruments, 1},
    {Item::Brief, "Puzzle brief", Tray::Machine, 1},
    {Item::Manual, "Manuals binder: User and Service Manuals, datasheets, repairs", Tray::Machine,
     1},
    {Item::Machine, "", Tray::Machine, 1},
}};

std::optional<Owner> OwnerOf(Item item) {
    switch (item) {
    case Item::Probe:
        return Owner::Probe;
    case Item::Puller:
        return Owner::Puller;
    case Item::Iron:
        return Owner::Iron;
    case Item::Cutters:
        return Owner::Cutters;
    case Item::Wire:
        return Owner::Wire;
    case Item::Pencil:
        return Owner::Pencil;
    case Item::Analyzer:
        return Owner::Analyzer;
    case Item::Scope:
        return Owner::Scope;
    case Item::Meter:
        return Owner::Meter;
    default:
        return std::nullopt;
    }
}

const char* WindowOf(Owner instrument) {
    return instrument == Owner::Analyzer ? kAnalyzerWindowName : kScopeWindowName;
}

// A window's shelf drawing clicked (not an instrument's): away, out and in front; out behind
// another, in front; in front, away.
void ToggleWindow(bool& out, const char* window) {
    if (out && window != nullptr && InFront(window)) {
        out = false;
    } else {
        out = true;
        if (window != nullptr) {
            BringToFront(window);
        }
    }
}

// Swap, mend, cut and wire need the power off: with it on, they power-cycle the Machine (P6o).
bool NeedsPowerOff(Owner owner) {
    return owner == Owner::Puller || owner == Owner::Iron || owner == Owner::Cutters ||
           owner == Owner::Wire;
}

// What the probe's tip touches: "U1 pin 1 CKB · leg", "bare board"; empty when lifted.
std::string ProbeText(const Session& session, const BoardScene* scene) {
    const auto tip = session.probe().tip();
    if (!tip || scene == nullptr) {
        return {};
    }
    const auto picked = scene->pick(tip->at, tip->layer, {});
    std::string text = picked ? scene->hoverText(picked->hit) : std::string("bare board");
    if (const auto side =
            picked ? ContactSide(*scene, picked->hit, tip->layer) : std::string_view();
        !side.empty()) {
        text += " · " + std::string(side);
    }
    return text;
}

// "TV and keyboard", "Knob box": the slot's devices named.
std::string SlotName(bool tv, bool keyboard, bool knob) {
    std::vector<std::string> names;
    if (tv) {
        names.emplace_back("TV");
    }
    if (keyboard) {
        names.emplace_back("keyboard");
    }
    if (knob) {
        names.emplace_back("knob box");
    }
    std::string text;
    for (std::size_t i = 0; i < names.size(); ++i) {
        text += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    }
    if (!text.empty() && text[0] >= 'a') {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

}  // namespace

void PowerOn(Session& session, RunSwitch& run, std::uint64_t seed) {
    if (run == RunSwitch::Pause) {
        run = RunSwitch::RealTime;
        session.setSpeed(Speed::RealTime);
    }
    session.powerOn(seed);
}

void Resume(Session& session, RunSwitch& run) {
    if (run == RunSwitch::Pause) {
        run = RunSwitch::RealTime;
        session.setSpeed(Speed::RealTime);
    }
    session.resume();
}

Speed SpeedOf(RunSwitch run) {
    return run == RunSwitch::Slow  ? Speed::Slow
           : run == RunSwitch::Max ? Speed::Max
                                   : Speed::RealTime;
}

void Shelf::refused(std::string reason) {
    reason_ = std::move(reason);
    reasonUntil_ = std::chrono::steady_clock::now() + kReasonTime;
}

void Shelf::machineClick(Focus& focus, bool second) {
    struct Member {
        const char* window;
        BenchObject object;
    };
    std::vector<Member> members;
    if (devices_.tv) {
        members.push_back({kTvWindowName, BenchObject::Tv});
    }
    if (devices_.keyboard) {
        members.push_back({keyboardWindow, BenchObject::Keyboard});
    }
    if (devices_.knob) {
        members.push_back({kKnobWindowName, BenchObject::Knob});
    }
    std::vector<const char*> group;
    for (const Member& m : members) {
        group.push_back(m.window);
    }
    std::vector<SlotObject> objects;
    for (const Member& m : members) {
        const bool out = focus.out(m.object);
        objects.push_back({out, out && InFrontOf(m.window, group)});
    }
    if (second && WindowsModeNow() == WindowsMode::Desktop) {
        return;  // on the desktop a double-click is one click (P8p)
    }
    if (second && !members.empty()) {
        // In the app (P8f, P8p): one object fills the bench, the slot's first (the TV when there
        // is one); again, it goes back.
        const auto filled =
            std::ranges::find_if(members, [](const Member& m) { return Filled(m.object); });
        const Member& one = filled != members.end() ? *filled : members.front();
        for (const Member& m : members) {
            focus.bringOut(m.object);
        }
        ToggleFill(one.object, one.window);
        BringToFront(one.window);
        return;
    }
    const SlotClick click = ClickSlot(objects);
    for (const Member& m : members) {
        if (click == SlotClick::PutAway) {
            focus.outFlag(m.object) = false;
        } else {
            focus.bringOut(m.object);
            BringToFront(m.window);
        }
    }
}

void Shelf::draw(Session& session, BoardView& board, Focus& focus, RunSwitch& run,
                 std::uint64_t seed) {
    const bool powered = session.powered();
    const bool hasBoard = board.scene() != nullptr;
    if (!found_) {  // a Machine's devices never change: found once, not per frame
        devices_ = Devices{session.tv() != nullptr,
                           !session.inputs().keyboards().empty() ||
                               !session.inputs().matrixKeyboards().empty(),
                           !session.inputs().knobs().empty()};
        found_ = true;
    }
    const bool hasDevice = devices_.tv || devices_.keyboard || devices_.knob;
    // In the app a double-click fills the bench; on the desktop it is one click (P8p).
    const bool fills = WindowsModeNow() == WindowsMode::App;
    const Pace pace =
        pace_.update(running, speedRatio, std::chrono::steady_clock::now(),
                     run == RunSwitch::Slow ? 1.0 / static_cast<double>(kSlowMotion) : 1.0);
    // The brief only on a Puzzle: not grayed, left out.
    std::vector<Entry> items;
    for (const Entry& entry : kItems) {
        // The Settings card has nothing to set without desktop windows (the web, --one-window).
        const bool desktop = (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0;
        if ((entry.item != Item::Brief || hasBrief) && (entry.item != Item::Settings || desktop)) {
            items.push_back(entry);
        }
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::BeginChild("shelf", {0, kShelfHeight}, ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    ImDrawList& list = *ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    list.AddRectFilled(origin, {origin.x + width, origin.y + kShelfHeight}, kShelfWood, 4.0f);
    list.AddLine(origin, {origin.x + width, origin.y}, kShelfEdge, 2.0f);

    // The layout: the left trays from the left edge, the Machine's tray from the right edge.
    const auto cells = [&](const Entry& entry) {
        return entry.item == Item::Machine ? static_cast<float>(MachineSlotCells(
                                                 devices_.tv, devices_.keyboard, devices_.knob))
                                           : entry.width;
    };
    std::vector<ShelfCell> cellsOf;
    for (const Entry& entry : items) {
        cellsOf.push_back({static_cast<int>(entry.tray), cells(entry), entry.tray == Tray::Machine,
                           entry.item == Item::Machine});
    }
    // The cells' size: the narrow ones in a window the Shelf does not fit (P8f).
    const ShelfMetrics& metrics = ShelfMetricsFor(cellsOf, width);
    const float cell = metrics.cell, cellGap = metrics.cellGap, groupGap = metrics.groupGap;
    const auto widthOf = [&](const Entry& entry) {
        const float n = cells(entry);
        return cell * n + cellGap * (n - 1);
    };
    ShelfPlaces places = LayOutShelf(cellsOf, width, metrics);
    std::vector<float>& xs = places.x;
    for (float& itemX : xs) {
        itemX += origin.x;
    }
    const float leftEnd = origin.x + places.leftEnd;
    const float machineGap = groupGap / 2;  // the Machine slot set apart in its tray
    const float top = origin.y + (kShelfHeight - cell) / 2;
    // The trays, under their items.
    for (std::size_t i = 0; i < items.size();) {
        std::size_t j = i;
        while (j + 1 < items.size() && items[j + 1].tray == items[i].tray) {
            ++j;
        }
        const ImVec2 a{xs[i] - kTrayPad, top - kTrayPad};
        const ImVec2 b{xs[j] + widthOf(items[j]) + kTrayPad, top + cell + kTrayPad};
        list.AddRectFilled(a, b, kTray, 6.0f);
        list.AddLine({a.x + 4, a.y + 1}, {b.x - 4, a.y + 1}, kTrayShadow, 2.0f);
        i = j + 1;
    }

    for (std::size_t i = 0; i < items.size(); ++i) {
        const Entry& entry = items[i];
        const float w = widthOf(entry);
        const ImVec2 min{xs[i], top}, max{xs[i] + w, top + cell};
        if (entry.item == Item::Leave) {
            leaveAt = {min.x - kTrayPad, origin.y - cellGap};
        }
        if (entry.item == Item::Settings) {
            settingsAt = {min.x - kTrayPad, origin.y - cellGap};
        }
        if (entry.item == Item::Reset) {
            resetAt = {min.x - kTrayPad, origin.y - cellGap};
        }
        if (entry.item == Item::Meter) {
            meterAt = {(min.x + max.x) / 2, origin.y};
        }
        const std::optional<Owner> owner = OwnerOf(entry.item);
        if (entry.item == Item::Machine) {
            const float divider = min.x - machineGap / 2;
            list.AddLine({divider, top + 4}, {divider, top + cell - 4}, kTrayDivider, 1.0f);
        }

        // Grayed: not on this Machine (inert).
        std::string why;
        bool inert = false;
        ItemLook look;
        switch (entry.item) {
        case Item::Leave:
            inert = !canLeave;
            why = "No Machines directory";
            break;
        case Item::Reset:
            inert = session.log().empty();
            why = "No repair to undo";
            break;
        case Item::Power:
            look.lit = powered;
            look.limit = session.currentLimited();
            break;
        case Item::RunSwitch:
            look.run = run;
            look.powered = powered;
            look.running = running;
            look.behind = pace.behind;
            look.speed = pace.shown;
            break;
        case Item::Probe:
            look.lamps = session.probe().lamps();
            break;
        case Item::Manual:
            look.lit = focus.out(BenchObject::Manual);
            break;
        case Item::Machine:
            look.slot = {devices_.tv,
                         devices_.keyboard,
                         devices_.knob,
                         focus.out(BenchObject::Tv),
                         focus.out(BenchObject::Keyboard),
                         focus.out(BenchObject::Knob)};
            inert = !hasDevice;
            why = "No TV, keyboard or knobs on this Machine";
            break;
        case Item::Brief:
            look.lit = focus.out(BenchObject::Brief);
            break;
        default:
            break;
        }
        if (owner) {
            inert = !hasBoard;
            why = "No Board";
            if (IsInstrument(*owner)) {
                look.lit = focus.out(*owner);
            } else {
                look.lit = focus.owner() == *owner;  // held: drawn in use (the probe: its lamps)
            }
        }
        look.lit = look.lit && !inert;  // nothing to show: never drawn on
        look.alpha = inert ? kGrayed : 1.0f;

        ImGui::SetCursorScreenPos(min);
        ImGui::PushID(static_cast<int>(entry.item));
        const bool clicked = ImGui::InvisibleButton("##item", {w, cell}) && !inert;
        const bool hovered = ImGui::IsItemHovered();
        if (hovered) {
            list.AddRectFilled(min, max, kHover, 6.0f);
        }
        DrawItem(list, entry.item, min, max, look);
        if (owner && !inert && focus.owner() == *owner) {
            list.AddRect({min.x - 2, min.y - 2}, {max.x + 2, max.y + 2}, kFocusGold, 6.0f, 0, 2.0f);
        }
        if (hovered) {
            std::string tip(entry.name);
            if (entry.item == Item::Machine) {
                tip = hasDevice ? SlotName(devices_.tv, devices_.keyboard, devices_.knob) +
                                      "\nclick: out, to the front, or away" +
                                      (fills ? "\ndouble-click: the bench filled, or back" : "")
                                : std::string("TV, keyboard, knobs");
            }
            if (entry.item == Item::RunSwitch && pace.behind) {
                tip += "\nRed: this computer cannot keep up with real time";
            }
            if (entry.item == Item::Power && look.limit) {
                tip += "\nBench supply in current limit";
            }
            if (entry.item == Item::Probe) {
                if (const std::string touched = ProbeText(session, board.scene());
                    !touched.empty()) {
                    tip += "\n" + touched;
                }
            }
            if (entry.item == Item::Meter) {
                if (const auto& black = session.meter().black()) {
                    tip += "\nblack clip: " + black->label + "; a click on it lifts it";
                }
            }
            if (owner && IsInstrument(*owner) && !inert) {
                tip += focus.owner() == *owner ? "\nhas the focus" : look.lit ? "\nout" : "\naway";
            }
            if (owner && NeedsPowerOff(*owner) && !inert) {
                tip += "\nWith the power on: power-cycles the Machine";
            }
            if (((owner && IsInstrument(*owner)) || entry.item == Item::Manual) && !inert &&
                fills) {
                tip += "\ndouble-click: the bench filled, or back";
            }
            if (inert && !why.empty()) {
                tip += "\n" + why;
            }
            ImGui::SetTooltip("%s", tip.c_str());
        }
        ImGui::PopID();

        // The second click of a double-click: the object fills the bench, or back (P6o, P8p).
        const bool second =
            clicked && ImGui::GetIO().MouseClickedLastCount[ImGuiMouseButton_Left] >= 2;
        if (clicked) {
            switch (entry.item) {
            case Item::Leave:
                leaveClicked = true;
                break;
            case Item::Settings:
                settingsClicked = true;
                break;
            case Item::Reset:
                resetClicked = true;
                break;
            case Item::Power:
                if (powered) {
                    session.powerOff();
                } else {
                    PowerOn(session, run, seed);
                }
                break;
            case Item::RunSwitch: {
                const float quarter = (ImGui::GetIO().MousePos.x - min.x) / w * 4;
                const auto chosen =
                    static_cast<RunSwitch>(std::clamp(static_cast<int>(quarter), 0, 3));
                if (chosen == RunSwitch::Pause) {
                    if (powered) {  // with the power off `‖` cannot be chosen
                        session.pause();
                        run = chosen;
                    }
                    break;
                }
                session.setSpeed(SpeedOf(chosen));
                if (powered) {
                    session.resume();
                }
                run = chosen;
                break;
            }
            case Item::Manual:
                if (second && fills) {
                    focus.bringOut(BenchObject::Manual);
                    ToggleFill(BenchObject::Manual, kManualWindowName);
                } else if (second) {
                    // on the desktop a double-click is one click (P8p)
                } else {
                    ToggleWindow(focus.outFlag(BenchObject::Manual), kManualWindowName);
                }
                break;
            case Item::Machine:
                machineClick(focus, second);
                break;
            case Item::Brief:
                ToggleWindow(focus.outFlag(BenchObject::Brief),
                             kBriefWindowName);  // glued to the Board: no pop-out
                break;
            default:
                if (IsInstrument(*owner) && second && fills) {
                    focus.bringOutFocused(*owner);  // out with the focus
                    BringToFront(WindowOf(*owner));
                    ToggleFill(ObjectOf(*owner), WindowOf(*owner));
                } else if (IsInstrument(*owner) && second) {
                    // on the desktop a double-click is one click (P8p)
                } else if (IsInstrument(*owner)) {
                    focus.shelfClick(*owner, InFront(WindowOf(*owner)));
                    if (focus.out(*owner)) {
                        BringToFront(WindowOf(*owner));
                    }
                } else {
                    focus.take(*owner);
                }
                break;
            }
        }
    }

    // The hint, the first that applies, between the instruments and this Machine's tray.
    std::string hint;
    bool amber = false;
    if (std::chrono::steady_clock::now() < reasonUntil_) {
        hint = reason_;
        amber = true;
    } else if (wireStarted) {
        hint = "Wire: click the second pin";
    } else if (focus.owner() == Owner::Meter) {  // what it does next (P8g)
        hint = powered                   ? "Meter: hold on copper"
               : session.meter().black() ? "Meter: hold red lead"
                                         : "Meter: clip black lead";
    }
    if (!hint.empty()) {
        const float left = leftEnd + groupGap;
        const float end = origin.x + places.rightStart - groupGap / 2;
        const ImVec2 size = ImGui::CalcTextSize(hint.c_str());
        list.PushClipRect({left, origin.y}, {end, origin.y + kShelfHeight}, true);
        list.AddText({left, origin.y + (kShelfHeight - size.y) / 2},
                     ImGui::ColorConvertFloat4ToU32(amber ? kAmber : kPlain), hint.c_str());
        list.PopClipRect();
    }
    ImGui::EndChild();
}

}  // namespace bw
