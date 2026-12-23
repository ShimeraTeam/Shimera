#include <GL/glew.h>

#include <array>
#include <stdexcept>

#include "ContextTest.hpp"

using namespace shimera;

namespace {

void fill(const GLFramebuffer& framebuffer, const float value) {
    framebuffer.bind();
    GLFramebuffer::clear(shimera::Color(value, value, value, 1.0f));
}

// The red value of the pixel at the centre, not clamped to [0, 1] when the framebuffer is HDR.
float centreRed(const GLFramebuffer& framebuffer) {
    std::array<float, 4> pixel{};
    framebuffer.bind();
    glReadPixels(framebuffer.width() / 2, framebuffer.height() / 2, 1, 1, GL_RGBA, GL_FLOAT,
                 pixel.data());
    return pixel[0];
}

TEST(EffectPipeline, CreateEffectPipelineWithoutContext) {
    const EffectPipeline pipeline(800, 600);
    EXPECT_EQ(pipeline.size(), 0);
}

TEST_F(ContextTest, CreateEffectPipeline) {
    const EffectPipeline pipeline(800, 600);
    EXPECT_EQ(pipeline.size(), 0);
    EXPECT_EQ(pipeline.getWidth(), 800);
    EXPECT_EQ(pipeline.getHeight(), 600);
}

TEST_F(ContextTest, AddEffect) {
    EffectPipeline pipeline(800, 600);
    EXPECT_EQ(pipeline.size(), 0);
    pipeline.add<Distortion>();
    EXPECT_EQ(pipeline.size(), 1);
}

TEST_F(ContextTest, GetEffect) {
    EffectPipeline pipeline(800, 600);
    pipeline.add<Distortion>();
    const auto& effect = pipeline.get<Distortion>();
    EXPECT_EQ(&effect, &pipeline.get<Distortion>());
}

TEST_F(ContextTest, GetEffectNotFound) {
    EffectPipeline pipeline(800, 600);
    EXPECT_THROW(pipeline.get<Distortion>(), std::out_of_range);
}

TEST_F(ContextTest, GetEffectOtherType) {
    EffectPipeline pipeline(800, 600);
    pipeline.add<Vignette>();
    EXPECT_THROW(pipeline.get<Distortion>(), std::out_of_range);
}

TEST_F(ContextTest, GetEffectBadIndex) {
    EffectPipeline pipeline(800, 600);
    pipeline.add<Distortion>().add<Distortion>();
    EXPECT_NE(&pipeline.get<Distortion>(0), &pipeline.get<Distortion>(1));
    EXPECT_THROW(pipeline.get<Distortion>(2), std::out_of_range);
}

TEST_F(ContextTest, RenderWithBadSize) {
    const GLFramebuffer input(kWidth, kHeight);
    EffectPipeline pipeline(-1, kHeight);
    pipeline.add<Vignette>();
    EXPECT_THROW(pipeline.render(input.color()), std::runtime_error);
}

TEST_F(ContextTest, EffectNames) {
    EffectPipeline pipeline(800, 600);
    EXPECT_EQ(pipeline.effectNames(), "no_effects");
    pipeline.add<shimera::Distortion>();
    EXPECT_EQ(pipeline.effectNames(), "Distortion");
    pipeline.add<shimera::Vignette>();
    EXPECT_EQ(pipeline.effectNames(), "Distortion, Vignette");
}

TEST_F(ContextTest, RenderWithEveryEffectDisabled) {
    const GLFramebuffer input(kWidth, kHeight);
    GLFramebuffer target(kWidth, kHeight);
    fill(input, 1.0f);
    fill(target, 0.0f);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Vignette>();
    pipeline.get<shimera::Vignette>().setEnabled(false);

    // Nothing to render: the target is left as it was, the input is not copied into it.
    EXPECT_NO_THROW(pipeline.render(input.color(), target));
    EXPECT_FLOAT_EQ(centreRed(target), 0.0f);
}

// ColorTint outputs the average of the scene and the tint.
TEST_F(ContextTest, RenderSkipsDisabledEffect) {
    const GLFramebuffer input(kWidth, kHeight);
    GLFramebuffer target(kWidth, kHeight);
    fill(input, 1.0f);
    fill(target, 0.0f);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::ColorTint>().add<shimera::ColorTint>();
    pipeline.get<shimera::ColorTint>(0).withTint(Vec3(0.0f, 0.0f, 0.0f)).setEnabled(false);
    pipeline.get<shimera::ColorTint>(1).withTint(Vec3(1.0f, 1.0f, 1.0f));

    pipeline.render(input.color(), target);
    EXPECT_FLOAT_EQ(centreRed(target), 1.0f);

    // (1 + 0) / 2, then (0.5 + 1) / 2, give or take the rounding to 8 bits.
    pipeline.get<shimera::ColorTint>(0).setEnabled(true);
    pipeline.render(input.color(), target);
    EXPECT_NEAR(centreRed(target), 0.75f, 0.01f);
}

TEST_F(ContextTest, SetHdrReachesEveryEffect) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Vignette>();
    EXPECT_FALSE(pipeline.isHdr());
    EXPECT_FALSE(pipeline.get<shimera::Vignette>().isPipelineHdr());

    pipeline.setHdr(true);
    pipeline.add<shimera::Distortion>();
    EXPECT_TRUE(pipeline.isHdr());
    EXPECT_TRUE(pipeline.get<shimera::Vignette>().isPipelineHdr());
    EXPECT_TRUE(pipeline.get<shimera::Distortion>().isPipelineHdr());
}

/* The first effect outputs (4 + 1) / 2 = 2.5. LDR clamps it to 1, so the second one outputs 1.
 * HDR keeps it, so the second one outputs (2.5 + 1) / 2 = 1.75. */
TEST_F(ContextTest, SetHdrBetweenFrames) {
    const GLFramebuffer input(kWidth, kHeight, GLFramebuffer::Depth::None,
                              GLTexture::Format::ColorHDR);
    GLFramebuffer target(kWidth, kHeight, GLFramebuffer::Depth::None, GLTexture::Format::ColorHDR);
    fill(input, 4.0f);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.setAutoTonemap(false);
    pipeline.add<shimera::ColorTint>().add<shimera::ColorTint>();
    for (const std::size_t index : {0, 1})
        pipeline.get<shimera::ColorTint>(index).withTint(Vec3(1.0f, 1.0f, 1.0f));

    pipeline.render(input.color(), target);
    EXPECT_FLOAT_EQ(centreRed(target), 1.0f);

    pipeline.setHdr(true);
    pipeline.render(input.color(), target);
    EXPECT_FLOAT_EQ(centreRed(target), 1.75f);

    pipeline.setHdr(false);
    pipeline.render(input.color(), target);
    EXPECT_FLOAT_EQ(centreRed(target), 1.0f);
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(ContextTest, HdrPipelineTonemapsItsOutput) {
    const GLFramebuffer input(kWidth, kHeight, GLFramebuffer::Depth::None,
                              GLTexture::Format::ColorHDR);
    GLFramebuffer target(kWidth, kHeight, GLFramebuffer::Depth::None, GLTexture::Format::ColorHDR);
    fill(input, 4.0f);
    EffectPipeline pipeline(kWidth, kHeight, true);
    pipeline.add<shimera::ColorTint>();
    pipeline.get<shimera::ColorTint>().withTint(Vec3(1.0f, 1.0f, 1.0f));
    EXPECT_EQ(&pipeline.tonemap(), &pipeline.tonemap());

    pipeline.render(input.color(), target);
    EXPECT_LE(centreRed(target), 1.0f);

    pipeline.setAutoTonemap(false);
    pipeline.render(input.color(), target);
    EXPECT_FLOAT_EQ(centreRed(target), 2.5f); // (4 + 1) / 2, not tonemapped
}

} // namespace
