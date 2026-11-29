#include "ui/settings_card.hpp"

#include <array>
#include <cstddef>

#include "ui/bench.hpp"
#include "ui/controls.hpp"

namespace bw {

namespace {

constexpr const char* kId = "##settings";
constexpr std::array<const char*, 2> kWindows{"In the app", "On the desktop"};

}  // namespace

std::optional<WindowsMode> SettingsCard::draw() {
    if (opening_) {
        ImGui::SetNextWindowPos(*opening_, ImGuiCond_Always, {0, 1});
        ImGui::OpenPopup(kId);
        opening_.reset();
    }
    if (!ImGui::BeginPopup(kId, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                    ImGuiWindowFlags_AlwaysAutoResize)) {
        return std::nullopt;
    }
    ImGui::TextUnformatted("Settings");
    ImGui::Separator();
    BigText("Windows");
    ImGui::SameLine();
    std::size_t index = WindowsModeNow() == WindowsMode::Desktop ? 1 : 0;
    std::optional<WindowsMode> chosen;
    if (Choice("##windows", kWindows, index, kBig)) {
        chosen = index == 1 ? WindowsMode::Desktop : WindowsMode::App;
    }
    ImGui::EndPopup();
    return chosen;
}

}  // namespace bw
