// SPDX-License-Identifier: GPL-3.0-only
//
// Shimera: a simple way to add visual effects without any GPU knowledge
// Copyright (C) 2025-2026 The Shimera Authors
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3 of the License.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <gtest/gtest.h>

#include <array>

#include "uniform/Mat4.hpp"

namespace shimera::test {

inline std::array<float, 4> multiply(const Mat4& matrix, const std::array<float, 4>& vector) {
    std::array<float, 4> result{};
    for (int row = 0; row < 4; ++row)
        for (int column = 0; column < 4; ++column)
            result[row] += matrix.m[column * 4 + row] * vector[column];
    return result;
}

inline std::array<float, 3> transformPoint(const Mat4& matrix, const float x, const float y, const float z) {
    const std::array<float, 4> clip = multiply(matrix, {x, y, z, 1.0f});
    return {clip[0] / clip[3], clip[1] / clip[3], clip[2] / clip[3]};
}

inline Mat4 identity() {
    Mat4 result{};
    for (int i = 0; i < 4; ++i)
        result.m[i * 4 + i] = 1.0f;
    return result;
}

constexpr float kTolerance = 1e-5f;

#define EXPECT_POINT_NEAR(actual, ex, ey, ez)              \
    do {                                                   \
        const auto point_ = (actual);                      \
        EXPECT_NEAR(point_[0], (ex), shimera::test::kTolerance); \
        EXPECT_NEAR(point_[1], (ey), shimera::test::kTolerance); \
        EXPECT_NEAR(point_[2], (ez), shimera::test::kTolerance); \
    } while (false)

}
