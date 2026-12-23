#include <GL/glew.h>

#include "ContextTest.hpp"

using namespace shimera;

namespace {

class TonemapFunctionalTest : public ContextTest,
                              public ::testing::WithParamInterface<shimera::Tonemap::Operator> {};

TEST_P(TonemapFunctionalTest, RendersWithoutGLError_WithEveryOperator) {
    while (glGetError() != GL_NO_ERROR) {}
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Tonemap>(1.0f, GetParam());
    const GLTexture input(kWidth, kHeight);
    GLFramebuffer target(kWidth, kHeight);

    EXPECT_NO_THROW(pipeline.render(input, target));
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

// The macro stores the values in a variable of its own, which cannot be made const here.
// NOLINTNEXTLINE(misc-const-correctness)
INSTANTIATE_TEST_SUITE_P(Operators, TonemapFunctionalTest,
                         ::testing::Values(shimera::Tonemap::Operator::None,
                                           shimera::Tonemap::Operator::Reinhard,
                                           shimera::Tonemap::Operator::Aces));

} // namespace
