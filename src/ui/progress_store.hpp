#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

#include "machine/progress.hpp"
#include "view/bench_options.hpp"
#include "view/settings.hpp"

namespace bw {

// Where the player's Progress lives (P8e): a file (--progress, else progress.txt in
// SDL_GetPrefPath("bodgewire", "bw_ui")); on the web always localStorage["bodgewire.progress"];
// or nowhere (--screenshot without --progress: nothing read, nothing written; and after a load
// that failed, so a file that could not be read is never written over).
class ProgressStore {
public:
    static ProgressStore For(const Options& options);  // after SDL_Init
    // An error on stderr, then empty, and the store keeps nothing from then on. Keys in the old
    // form (Progress::upgraded) are written back at once in today's, so the old form need not
    // be read for ever.
    Progress load();
    // Re-read, merged with `progress` and `key` added, written: `progress` becomes the merge
    // (another instance's ticks kept). Errors on stderr.
    void add(Progress& progress, std::string key);
    void clear(Progress& progress);  // `progress` emptied and written empty

private:
    enum class Where : std::uint8_t { None, File, Browser };
    Progress read();  // load's, without writing
    void write(const Progress& progress);

    Where where_ = Where::None;
    std::filesystem::path file_;
};

// Where the player's Settings live (2026-11-27: the pages' reading size, the binder's aA key;
// P8p: where the bench's objects open and their desktop places): --settings FILE, else
// settings.txt beside the Progress's file; on the web localStorage["bodgewire.settings"]; nowhere
// for a --screenshot without --settings. An error on stderr, and the settings are kept for the
// run only. The command line's --text-size and --desktop are the run's, never in settings().
class SettingsStore {
public:
    static SettingsStore For(const Options& options);  // after SDL_Init; read at once
    Settings& settings() { return settings_; }         // as saved, changed in place by the run
    const Settings& settings() const { return settings_; }
    void save() const;  // settings() written

private:
    enum class Where : std::uint8_t { None, File, Browser };
    Where where_ = Where::None;
    std::filesystem::path file_;
    Settings settings_;
};

}  // namespace bw
