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

#include <stdexcept>

#include "ContextTest.hpp"
#include "EffectParameters.hpp"

using namespace shimera;

class GodRaysFunctionalTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
        }
};

TEST_F(GodRaysFunctionalTest, Throws_WhenDepthIsMissing) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::GodRays>();
    const GLTexture input(kWidth, kHeight);
    const GLTexture shadowMap(kWidth, kHeight, GLTexture::Format::Depth);
    GLFramebuffer target(kWidth, kHeight);
    test::giveInputs(pipeline.get<shimera::GodRays>(), shadowMap);

    EXPECT_THROW(pipeline.render(input, target), std::runtime_error);
}

TEST_F(GodRaysFunctionalTest, Throws_WhenShadowMapIsMissing) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::GodRays>();
    const GLTexture input(kWidth, kHeight);
    const GLTexture depth(kWidth, kHeight, GLTexture::Format::Depth);
    GLFramebuffer target(kWidth, kHeight);

    EXPECT_FALSE(pipeline.get<shimera::GodRays>().hasShadowMap());
    EXPECT_THROW(pipeline.render(input, target, &depth), std::runtime_error);
}

class GodRaysDebugModeFunctionalTest : public GodRaysFunctionalTest,
                                       public ::testing::WithParamInterface<shimera::GodRays::DebugMode> {};

TEST_P(GodRaysDebugModeFunctionalTest, RendersWithoutGLError_WithEveryDebugMode) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::GodRays>();
    const GLTexture input(kWidth, kHeight);
    const GLTexture depth(kWidth, kHeight, GLTexture::Format::Depth);
    const GLTexture shadowMap(1024, 1024, GLTexture::Format::Depth);
    GLFramebuffer target(kWidth, kHeight);
    test::giveInputs(pipeline.get<shimera::GodRays>(), shadowMap);
    pipeline.get<shimera::GodRays>().withDebugMode(GetParam());

    EXPECT_NO_THROW(pipeline.render(input, target, &depth));
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

INSTANTIATE_TEST_SUITE_P(DebugModes, GodRaysDebugModeFunctionalTest,
    ::testing::Values(shimera::GodRays::DebugMode::ShadowMap, shimera::GodRays::DebugMode::InScatter,
                      shimera::GodRays::DebugMode::Transmittance, shimera::GodRays::DebugMode::LightSpace));
