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

#include "Mat4Helpers.hpp"
#include "scene/Transform.hpp"

using namespace shimera;
using shimera::test::transformPoint;

TEST(Transform, IsIdentity_WhenDefault) {
    EXPECT_EQ(Transform{}.toMatrix(), test::identity());
}

TEST(Transform, TranslatesPoints_ByPosition) {
    Transform transform;
    transform.position = Vec3<float>(1.0f, 2.0f, 3.0f);
    const Mat4 matrix = transform.toMatrix();
    EXPECT_POINT_NEAR(transformPoint(matrix, 0.0f, 0.0f, 0.0f), 1.0f, 2.0f, 3.0f);
    EXPECT_POINT_NEAR(transformPoint(matrix, 1.0f, 1.0f, 1.0f), 2.0f, 3.0f, 4.0f);
}

TEST(Transform, ScalesPoints_PerAxis) {
    Transform transform;
    transform.scale = Vec3<float>(2.0f, 3.0f, 4.0f);
    EXPECT_POINT_NEAR(transformPoint(transform.toMatrix(), 1.0f, 1.0f, 1.0f), 2.0f, 3.0f, 4.0f);
}

TEST(Transform, TurnsXAxisIntoYAxis_WhenRotated90AroundZ) {
    Transform transform;
    transform.rotationEuler = Vec3<float>(0.0f, 0.0f, 90.0f);
    EXPECT_POINT_NEAR(transformPoint(transform.toMatrix(), 1.0f, 0.0f, 0.0f), 0.0f, 1.0f, 0.0f);
}

TEST(Transform, TurnsZAxisIntoXAxis_WhenRotated90AroundY) {
    Transform transform;
    transform.rotationEuler = Vec3<float>(0.0f, 90.0f, 0.0f);
    EXPECT_POINT_NEAR(transformPoint(transform.toMatrix(), 0.0f, 0.0f, 1.0f), 1.0f, 0.0f, 0.0f);
}

TEST(Transform, TurnsYAxisIntoZAxis_WhenRotated90AroundX) {
    Transform transform;
    transform.rotationEuler = Vec3<float>(90.0f, 0.0f, 0.0f);
    EXPECT_POINT_NEAR(transformPoint(transform.toMatrix(), 0.0f, 1.0f, 0.0f), 0.0f, 0.0f, 1.0f);
}

TEST(Transform, RotatesAroundXBeforeZ_WhenBothAreSet) {
    Transform transform;
    transform.rotationEuler = Vec3<float>(90.0f, 0.0f, 90.0f);
    // X first: (0, 1, 0) -> (0, 0, 1), which Z leaves in place.
    // Z first would give (-1, 0, 0), which X leaves in place.
    EXPECT_POINT_NEAR(transformPoint(transform.toMatrix(), 0.0f, 1.0f, 0.0f), 0.0f, 0.0f, 1.0f);
}

TEST(Transform, ScalesThenRotatesThenTranslates) {
    Transform transform;
    transform.position = Vec3<float>(10.0f, 0.0f, 0.0f);
    transform.rotationEuler = Vec3<float>(0.0f, 0.0f, 90.0f);
    transform.scale = Vec3<float>(2.0f, 1.0f, 1.0f);
    // (1, 0, 0) -> scale (2, 0, 0) -> rotate (0, 2, 0) -> translate (10, 2, 0)
    EXPECT_POINT_NEAR(transformPoint(transform.toMatrix(), 1.0f, 0.0f, 0.0f), 10.0f, 2.0f, 0.0f);
}
