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

#include <gtest/gtest.h>

#include "uniform/Mat4.hpp"

using namespace shimera;

namespace {

Mat4 sequence() {
    Mat4 matrix{};
    for (int i = 0; i < 16; ++i)
        matrix.m[i] = static_cast<float>(i);
    return matrix;
}

}

TEST(Mat4, IsEqual_WhenEveryValueMatches) {
    EXPECT_TRUE(sequence() == sequence());
}

TEST(Mat4, IsNotEqual_WhenAnyValueDiffers) {
    for (int i = 0; i < 16; ++i) {
        Mat4 other = sequence();
        other.m[i] += 0.5f;
        EXPECT_FALSE(sequence() == other) << "difference at index " << i;
    }
}

TEST(Mat4, IsZero_WhenValueInitialized) {
    const Mat4 matrix{};
    for (const float value : matrix.m)
        EXPECT_EQ(value, 0.0f);
}
