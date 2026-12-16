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
using Atmosphere = shimera::AtmosphericScattering;

class AtmosphericScatteringFunctionalTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
        }

        template <typename TConfigure>
        static void expectRendersCleanly(TConfigure configure) {
            EffectPipeline pipeline(kWidth, kHeight);
            pipeline.add<Atmosphere>();
            configure(pipeline.get<Atmosphere>());
            const GLTexture input(kWidth, kHeight);
            const GLTexture depth(kWidth, kHeight, GLTexture::Format::Depth);
            GLFramebuffer target(kWidth, kHeight);

            EXPECT_NO_THROW(pipeline.render(input, target, &depth));
            EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
        }

        static shimera::Camera cameraAt(const float altitude) {
            return test::EffectParameters<Atmosphere>::cameraAt(altitude, kWidth, kHeight);
        }
};

TEST_F(AtmosphericScatteringFunctionalTest, Throws_WhenDepthIsMissing) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<Atmosphere>();
    const GLTexture input(kWidth, kHeight);
    GLFramebuffer target(kWidth, kHeight);

    EXPECT_THROW(pipeline.render(input, target), std::runtime_error);
}

TEST_F(AtmosphericScatteringFunctionalTest, RendersWithoutGLError_InsideTheAtmosphere) {
    expectRendersCleanly([](Atmosphere& fx) {
        fx.withPlanet(Vec3(0.0), 100.0, 3.0).withCamera(cameraAt(1.0f));
    });
}

TEST_F(AtmosphericScatteringFunctionalTest, RendersWithoutGLError_FromSpace) {
    expectRendersCleanly([](Atmosphere& fx) {
        fx.withPlanet(Vec3(0.0), 100.0, 3.0).withCamera(cameraAt(200.0f));
    });
}

TEST_F(AtmosphericScatteringFunctionalTest, RendersWithoutGLError_WithPhysicalPlanet) {
    expectRendersCleanly([](Atmosphere& fx) {
        // A world in metres, its origin on the ground of the planet.
        fx.withPhysicalPlanet(Vec3(0.0, -6360000.0, 0.0), 1000.0).withCamera(cameraAt(1.0f));
    });
}

TEST_F(AtmosphericScatteringFunctionalTest, RendersWithoutGLError_InSkyMode) {
    expectRendersCleanly([](Atmosphere& fx) {
        fx.withSkyMode(0.0, 1000.0).withCamera(cameraAt(1.0f));
    });
}

class AtmosphereDebugModeFunctionalTest : public AtmosphericScatteringFunctionalTest,
                                          public ::testing::WithParamInterface<Atmosphere::DebugMode> {};

TEST_P(AtmosphereDebugModeFunctionalTest, RendersWithoutGLError_WithEveryDebugMode) {
    expectRendersCleanly([](Atmosphere& fx) {
        fx.withPlanet(Vec3(0.0), 100.0, 3.0).withCamera(cameraAt(1.0f)).withDebugMode(GetParam());
    });
}

INSTANTIATE_TEST_SUITE_P(DebugModes, AtmosphereDebugModeFunctionalTest,
    ::testing::Values(Atmosphere::DebugMode::Reference, Atmosphere::DebugMode::TransmittanceLut,
                      Atmosphere::DebugMode::MultiScatterLut, Atmosphere::DebugMode::SkyViewLut,
                      Atmosphere::DebugMode::AerialLut, Atmosphere::DebugMode::Altitude,
                      Atmosphere::DebugMode::Depth));
