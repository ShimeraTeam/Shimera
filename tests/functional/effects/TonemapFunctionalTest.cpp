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

#include <GL/glew.h>

#include "ContextTest.hpp"

using namespace shimera;

class TonemapFunctionalTest : public ContextTest, public ::testing::WithParamInterface<shimera::Tonemap::Operator> {};

TEST_P(TonemapFunctionalTest, RendersWithoutGLError_WithEveryOperator) {
    while (glGetError() != GL_NO_ERROR) {}
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Tonemap>(1.0f, GetParam());
    const GLTexture input(kWidth, kHeight);
    GLFramebuffer target(kWidth, kHeight);

    EXPECT_NO_THROW(pipeline.render(input, target));
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

INSTANTIATE_TEST_SUITE_P(Operators, TonemapFunctionalTest,
    ::testing::Values(shimera::Tonemap::Operator::None, shimera::Tonemap::Operator::Reinhard,
                      shimera::Tonemap::Operator::Aces));
