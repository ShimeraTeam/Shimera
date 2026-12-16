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

#include "uniform/Vec2.inl"

using namespace shimera;

TEST(Vec2, StoresItsComponents) {
    constexpr Vec2<float> v(1.0f, 2.0f);
    EXPECT_EQ(v.x, 1.0f);
    EXPECT_EQ(v.y, 2.0f);
}

TEST(Vec2, IsEqual_WhenEveryComponentMatches) {
    EXPECT_TRUE(Vec2<float>(1.0f, 2.0f) == Vec2<float>(1.0f, 2.0f));
}

TEST(Vec2, IsNotEqual_WhenAnyComponentDiffers) {
    EXPECT_FALSE(Vec2<float>(1.0f, 2.0f) == Vec2<float>(9.0f, 2.0f));
    EXPECT_FALSE(Vec2<float>(1.0f, 2.0f) == Vec2<float>(1.0f, 9.0f));
}
