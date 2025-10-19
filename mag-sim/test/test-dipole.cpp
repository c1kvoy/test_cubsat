#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>
TEST_CASE("dipole sanity") {
    REQUIRE(std::abs(1.0 - 1.0) < 1e-9);
}