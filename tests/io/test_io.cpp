#include "catch2_compat.hpp"

#include "tsqc/io/CsvReader.hpp"

TEST_CASE("csv reader type is constructible") {
    tsqc::io::CsvReader reader;
    (void)reader;
    REQUIRE(true);
}
