#pragma once

#include <optional>

#include <imgui.h>

#include "view/settings.hpp"

namespace bw {

// The Settings card (P8p): a popup above the shelf's gear, "Settings" then one line a setting:
// "Windows" with In the app · On the desktop (Choice), the lit one WindowsModeNow(). A click
// elsewhere closes it. Mouse and finger alike.
class SettingsCard {
public:
    // Its bottom left at `at` (Shelf::settingsAt), opening upwards, from the next draw.
    void open(ImVec2 at) { opening_ = at; }
    // Each frame, after the shelf. The mode chosen when it changed this frame: the caller switches
    // the windows (SwitchWindows, ManualWindows::switchWindows), sets Settings::windows, saves.
    std::optional<WindowsMode> draw();

private:
    std::optional<ImVec2> opening_;
};

}  // namespace bw
