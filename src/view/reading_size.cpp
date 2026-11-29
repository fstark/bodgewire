#include "view/reading_size.hpp"

#include <algorithm>

namespace bw {

int NextReadingSize(int size) {
    const auto at = std::ranges::find(kReadingSizes, size);
    return at == kReadingSizes.end() || at + 1 == kReadingSizes.end() ? kReadingSizes.front()
                                                                      : *(at + 1);
}

bool IsReadingSize(int size) { return std::ranges::contains(kReadingSizes, size); }

}  // namespace bw
