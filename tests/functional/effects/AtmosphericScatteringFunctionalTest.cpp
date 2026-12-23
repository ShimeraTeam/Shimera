#include <GL/glew.h>

#include <stdexcept>

#include "ContextTest.hpp"
#include "EffectParameters.hpp"

using namespace shimera;
using Atmosphere = shimera::AtmosphericScattering;

namespace {

class AtmosphericScatteringFunctionalTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
        }

        template<typename TConfigure>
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
    expectRendersCleanly(
        [](Atmosphere& fx) { fx.withPlanet(Vec3(0.0), 100.0, 3.0).withCamera(cameraAt(1.0f)); });
}

TEST_F(AtmosphericScatteringFunctionalTest, RendersWithoutGLError_FromSpace) {
    expectRendersCleanly(
        [](Atmosphere& fx) { fx.withPlanet(Vec3(0.0), 100.0, 3.0).withCamera(cameraAt(200.0f)); });
}

TEST_F(AtmosphericScatteringFunctionalTest, RendersWithoutGLError_WithPhysicalPlanet) {
    expectRendersCleanly([](Atmosphere& fx) {
        // A world in metres, its origin on the ground of the planet.
        fx.withPhysicalPlanet(Vec3(0.0, -6360000.0, 0.0), 1000.0).withCamera(cameraAt(1.0f));
    });
}

TEST_F(AtmosphericScatteringFunctionalTest, RendersWithoutGLError_InSkyMode) {
    expectRendersCleanly(
        [](Atmosphere& fx) { fx.withSkyMode(0.0, 1000.0).withCamera(cameraAt(1.0f)); });
}

class AtmosphereDebugModeFunctionalTest
    : public AtmosphericScatteringFunctionalTest,
      public ::testing::WithParamInterface<Atmosphere::DebugMode> {};

TEST_P(AtmosphereDebugModeFunctionalTest, RendersWithoutGLError_WithEveryDebugMode) {
    expectRendersCleanly([](Atmosphere& fx) {
        fx.withPlanet(Vec3(0.0), 100.0, 3.0).withCamera(cameraAt(1.0f)).withDebugMode(GetParam());
    });
}

// The macro stores the values in a variable of its own, which cannot be made const here.
// NOLINTNEXTLINE(misc-const-correctness)
INSTANTIATE_TEST_SUITE_P(
    DebugModes, AtmosphereDebugModeFunctionalTest,
    ::testing::Values(Atmosphere::DebugMode::Reference, Atmosphere::DebugMode::TransmittanceLut,
                      Atmosphere::DebugMode::MultiScatterLut, Atmosphere::DebugMode::SkyViewLut,
                      Atmosphere::DebugMode::AerialLut, Atmosphere::DebugMode::Altitude,
                      Atmosphere::DebugMode::Depth));

} // namespace
