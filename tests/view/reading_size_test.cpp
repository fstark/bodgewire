#include "view/reading_size.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace bw;

TEST_CASE("reading size: the aA key steps 16, 20, 24, then back to 16", "[view]") {
    CHECK(NextReadingSize(16) == 20);
    CHECK(NextReadingSize(20) == 24);
    CHECK(NextReadingSize(24) == 16);
    CHECK(NextReadingSize(18) == 16);  // not a step: the first
}
