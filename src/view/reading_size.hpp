#pragma once

#include <array>

namespace bw {

// The pages' reading sizes (2026-11-27): the running text of the binder's pages and of the Brief,
// in px. The binder's "aA" key steps through them, then back to the first; columns and controls
// (a pinout, a memory chip's contents, the tabs) keep the first.
inline constexpr std::array<int, 3> kReadingSizes{16, 20, 24};

// The size after `size`; after the last, or one not in the list, the first.
int NextReadingSize(int size);
// Whether `size` is one of kReadingSizes.
bool IsReadingSize(int size);
// The settings file's text-size line: view/settings.hpp.

}  // namespace bw
