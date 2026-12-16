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

#include "uniform/Vec4.inl"

using namespace shimera;

TEST(Vec4, StoresItsComponents) {
    constexpr Vec4<float> v(1.0f, 2.0f, 3.0f, 4.0f);
    EXPECT_EQ(v.x, 1.0f);
    EXPECT_EQ(v.y, 2.0f);
    EXPECT_EQ(v.z, 3.0f);
    EXPECT_EQ(v.w, 4.0f);
}

TEST(Vec4, IsEqual_WhenEveryComponentMatches) {
    EXPECT_TRUE(Vec4<float>(1.0f, 2.0f, 3.0f, 4.0f) == Vec4<float>(1.0f, 2.0f, 3.0f, 4.0f));
}

TEST(Vec4, IsNotEqual_WhenAnyComponentDiffers) {
    const Vec4<float> v(1.0f, 2.0f, 3.0f, 4.0f);
    EXPECT_FALSE(v == Vec4<float>(9.0f, 2.0f, 3.0f, 4.0f));
    EXPECT_FALSE(v == Vec4<float>(1.0f, 9.0f, 3.0f, 4.0f));
    EXPECT_FALSE(v == Vec4<float>(1.0f, 2.0f, 9.0f, 4.0f));
    EXPECT_FALSE(v == Vec4<float>(1.0f, 2.0f, 3.0f, 9.0f));
}
