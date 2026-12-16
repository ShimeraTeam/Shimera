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

#include "uniform/Vec3.inl"

using namespace shimera;

TEST(Vec3, StoresItsComponents) {
    constexpr Vec3<float> v(1.0f, 2.0f, 3.0f);
    EXPECT_EQ(v.x, 1.0f);
    EXPECT_EQ(v.y, 2.0f);
    EXPECT_EQ(v.z, 3.0f);
}

TEST(Vec3, FillsEveryComponent_WhenBuiltFromOneValue) {
    constexpr Vec3<float> v(4.0f);
    EXPECT_EQ(v.x, 4.0f);
    EXPECT_EQ(v.y, 4.0f);
    EXPECT_EQ(v.z, 4.0f);
}

TEST(Vec3, IsEqual_WhenEveryComponentMatches) {
    EXPECT_TRUE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(1.0f, 2.0f, 3.0f));
}

TEST(Vec3, IsNotEqual_WhenAnyComponentDiffers) {
    EXPECT_FALSE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(9.0f, 2.0f, 3.0f));
    EXPECT_FALSE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(1.0f, 9.0f, 3.0f));
    EXPECT_FALSE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(1.0f, 2.0f, 9.0f));
}
