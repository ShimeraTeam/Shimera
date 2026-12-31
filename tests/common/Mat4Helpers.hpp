#pragma once

#include <gtest/gtest.h>

#include <array>

#include "uniform/Mat4.hpp"

namespace shimera::test {

inline std::array<float, 4> multiply(const Mat4& matrix, const std::array<float, 4>& vector) {
    std::array<float, 4> result{};
    for (int row = 0; row < 4; ++row)
        for (int column = 0; column < 4; ++column)
            result[row] += matrix.m[(column * 4) + row] * vector[column];
    return result;
}

inline std::array<float, 3> transformPoint(const Mat4& matrix, const float x, const float y,
                                           const float z) {
    const std::array<float, 4> clip = multiply(matrix, {x, y, z, 1.0f});
    return {clip[0] / clip[3], clip[1] / clip[3], clip[2] / clip[3]};
}

inline Mat4 identity() {
    Mat4 result{};
    for (int i = 0; i < 4; ++i)
        result.m[(i * 4) + i] = 1.0f;
    return result;
}

constexpr float kTolerance = 1e-5f;

#define EXPECT_POINT_NEAR(actual, ex, ey, ez)                                                      \
    do {                                                                                           \
        const auto point_ = (actual);                                                              \
        EXPECT_NEAR(point_[0], (ex), shimera::test::kTolerance);                                   \
        EXPECT_NEAR(point_[1], (ey), shimera::test::kTolerance);                                   \
        EXPECT_NEAR(point_[2], (ez), shimera::test::kTolerance);                                   \
    } while (false)

} // namespace shimera::test
