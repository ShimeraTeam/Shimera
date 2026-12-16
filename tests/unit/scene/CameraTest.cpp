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

#include <cmath>
#include <numbers>

#include "Mat4Helpers.hpp"
#include "scene/Camera.hpp"

using namespace shimera;
using shimera::test::transformPoint;

namespace {

const Vec3<float> kEye(1.0f, 2.0f, 3.0f);
const Vec3<float> kTarget(4.0f, 2.0f, -1.0f);
const Vec3<float> kUp(0.0f, 1.0f, 0.0f);

Mat4 filled(const float start) {
    Mat4 matrix{};
    for (int i = 0; i < 16; ++i)
        matrix.m[i] = start + static_cast<float>(i);
    return matrix;
}

}

TEST(Camera, KeepsAllThreeFields_WhenBuiltFromMatrices) {
    const Mat4 view = filled(1.0f);
    const Mat4 projection = filled(100.0f);
    const Camera camera = Camera::fromMatrices(view, projection, kEye);
    EXPECT_EQ(camera.view, view);
    EXPECT_EQ(camera.projection, projection);
    EXPECT_EQ(camera.position, kEye);
}

TEST(Camera, KeepsPosition_WhenPerspective) {
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f);
    EXPECT_EQ(camera.position, kEye);
}

TEST(Camera, ViewMovesEyeToOrigin) {
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f);
    EXPECT_POINT_NEAR(transformPoint(camera.view, kEye.x, kEye.y, kEye.z), 0.0f, 0.0f, 0.0f);
}

TEST(Camera, ViewPutsTargetOnNegativeZ) {
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f);
    EXPECT_POINT_NEAR(transformPoint(camera.view, kTarget.x, kTarget.y, kTarget.z), 0.0f, 0.0f, -5.0f);
}

TEST(Camera, ViewKeepsUpPointingUp) {
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f);
    EXPECT_POINT_NEAR(transformPoint(camera.view, kEye.x, kEye.y + 1.0f, kEye.z), 0.0f, 1.0f, 0.0f);
}

TEST(Camera, ProjectionMapsNearPlaneToMinusOne) {
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f, 0.5f, 50.0f);
    EXPECT_NEAR(transformPoint(camera.projection, 0.0f, 0.0f, -0.5f)[2], -1.0f, test::kTolerance);
}

TEST(Camera, ProjectionMapsFarPlaneToPlusOne) {
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f, 0.5f, 50.0f);
    EXPECT_NEAR(transformPoint(camera.projection, 0.0f, 0.0f, -50.0f)[2], 1.0f, 1e-4f);
}

TEST(Camera, UsesNearPoint1AndFar100_WhenPlanesAreOmitted) {
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f);
    EXPECT_NEAR(transformPoint(camera.projection, 0.0f, 0.0f, -0.1f)[2], -1.0f, test::kTolerance);
    EXPECT_NEAR(transformPoint(camera.projection, 0.0f, 0.0f, -100.0f)[2], 1.0f, 1e-4f);
}

TEST(Camera, ProjectionFovSetsVerticalExtent) {
    const float fov = 60.0f;
    const float distance = 10.0f;
    const float halfHeight = distance * std::tan(fov * std::numbers::pi_v<float> / 360.0f);
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, fov, 1.0f);
    EXPECT_NEAR(transformPoint(camera.projection, 0.0f, halfHeight, -distance)[1], 1.0f, test::kTolerance);
}

TEST(Camera, ProjectionAspectWidensHorizontalExtent) {
    const float fov = 60.0f;
    const float distance = 10.0f;
    const float halfHeight = distance * std::tan(fov * std::numbers::pi_v<float> / 360.0f);
    const Camera camera = Camera::perspective(kEye, kTarget, kUp, fov, 2.0f);
    EXPECT_NEAR(transformPoint(camera.projection, 2.0f * halfHeight, 0.0f, -distance)[0], 1.0f, test::kTolerance);
}

TEST(Camera, UsesAspectOne_WhenAspectIsNotPositive) {
    const Camera square = Camera::perspective(kEye, kTarget, kUp, 60.0f, 1.0f);
    EXPECT_EQ(Camera::perspective(kEye, kTarget, kUp, 60.0f, 0.0f).projection, square.projection);
    EXPECT_EQ(Camera::perspective(kEye, kTarget, kUp, 60.0f, -2.0f).projection, square.projection);
}
