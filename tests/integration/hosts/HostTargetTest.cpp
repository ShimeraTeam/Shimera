#include "ContextTest.hpp"

using namespace shimera;

namespace {

TEST_F(ContextTest, CreateHostTarget) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EXPECT_NE(scene->getColor().getHandle(), 0u);
    EXPECT_EQ(scene->getWidth(), kWidth);
    EXPECT_EQ(scene->getHeight(), kHeight);
}

TEST_F(ContextTest, ResizeHostTarget) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    scene->resize(kWidth / 2, kHeight / 2);
    EXPECT_NE(scene->getColor().getHandle(), 0u);
    EXPECT_EQ(scene->getWidth(), kWidth / 2);
    EXPECT_EQ(scene->getHeight(), kHeight / 2);
}

TEST_F(ContextTest, RenderHostTargetWithoutEffect) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}

TEST_F(ContextTest, RenderHostTargetWithOneEffect) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<Vignette>();
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}

TEST_F(ContextTest, RenderHostTargetWithEffectChain) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<Vignette>().add<Distortion>().add<Bloom>();
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}

TEST_F(ContextTest, RenderAfterResize) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<Vignette>().add<Bloom>();
    scene->begin();
    scene->end();
    pipeline.render(*scene);

    scene->resize(kWidth / 2, kHeight / 2);
    pipeline.resize(kWidth / 2, kHeight / 2);
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}

} // namespace
