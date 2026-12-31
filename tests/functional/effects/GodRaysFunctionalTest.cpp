#include <GL/glew.h>

#include <stdexcept>

#include "ContextTest.hpp"
#include "EffectParameters.hpp"

using namespace shimera;

namespace {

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

class GodRaysDebugModeFunctionalTest
    : public GodRaysFunctionalTest,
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

// The macro stores the values in a variable of its own, which cannot be made const here.
// NOLINTNEXTLINE(misc-const-correctness)
INSTANTIATE_TEST_SUITE_P(DebugModes, GodRaysDebugModeFunctionalTest,
                         ::testing::Values(shimera::GodRays::DebugMode::ShadowMap,
                                           shimera::GodRays::DebugMode::InScatter,
                                           shimera::GodRays::DebugMode::Transmittance,
                                           shimera::GodRays::DebugMode::LightSpace));

} // namespace
