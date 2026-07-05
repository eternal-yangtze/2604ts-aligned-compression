#include "catch2_compat.hpp"

#include <cmath>

#include "tsqc/query/PlatoQueryErrorEngine.hpp"

TEST_CASE("plato matching returns distance bound and orthogonality") {
    tsqc::core::Segment lhs(0.0, 3.0, 1.0, 0.0, 4);
    lhs.residual_energy = 0.25;
    lhs.orthogonality_ratio = 0.1;
    tsqc::core::Segment rhs(0.0, 3.0, 1.0, 0.2, 4);
    rhs.residual_energy = 0.16;
    rhs.orthogonality_ratio = 0.3;

    tsqc::query::PlatoQueryErrorEngine engine({lhs});
    const auto result = engine.whole_sequence_matching({rhs});
    REQUIRE(std::isfinite(result.distance));
    REQUIRE(result.distance_bound >= std::sqrt(0.41) - 1e-12);
    REQUIRE(std::abs(result.orthogonality_ratio - 0.2) <= 1e-12);
}
