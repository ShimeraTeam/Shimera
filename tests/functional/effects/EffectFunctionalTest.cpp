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

#include <filesystem>
#include <string>

#include "ContextTest.hpp"
#include "EffectParameters.hpp"
#include "StderrCapture.hpp"

using namespace shimera;
using shimera::test::EffectParameters;
using shimera::test::StderrCapture;

namespace {

using AllEffects = test::TypeList<
    shimera::AtmosphericScattering, shimera::Bloom, shimera::Brightness, shimera::ChromaticAberration,
    shimera::ColorTint, shimera::Contrast, shimera::Distortion, shimera::GaussianBlur, shimera::GodRays,
    shimera::Pixelisation, shimera::Saturation, shimera::Tonemap, shimera::Vignette>;

constexpr int kFrames = 3;

}

template <typename TEffect>
class EffectFunctionalTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
        }

        // The depth is given to every effect, only those that need it read it.
        static void renderFrames(EffectPipeline& pipeline, const GLTexture& input, GLFramebuffer& target,
                                 const GLTexture& depth) {
            for (int frame = 0; frame < kFrames; ++frame)
                pipeline.render(input, target, &depth);
        }

        template <typename TConfigure>
        void expectRendersCleanly(TConfigure configure) {
            EffectPipeline pipeline(kWidth, kHeight);
            pipeline.add<TEffect>();
            configure(pipeline.get<TEffect>());
            const GLTexture input(kWidth, kHeight);
            const GLTexture depth(kWidth, kHeight, GLTexture::Format::Depth);
            GLFramebuffer target(kWidth, kHeight);
            test::giveInputs(pipeline.get<TEffect>(), depth);

            EXPECT_NO_THROW(renderFrames(pipeline, input, target, depth));
            EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
        }
};

TYPED_TEST_SUITE(EffectFunctionalTest, AllEffects::Types, test::EffectNames);

TYPED_TEST(EffectFunctionalTest, CompilesAndLinks) {
    EffectPipeline pipeline(this->kWidth, this->kHeight);
    EXPECT_NO_THROW(pipeline.add<TypeParam>());
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TYPED_TEST(EffectFunctionalTest, ReportsItsName) {
    const TypeParam effect;
    EXPECT_EQ(effect.getName(), EffectParameters<TypeParam>::kName);
}

TYPED_TEST(EffectFunctionalTest, FindsEveryUniform) {
    EffectPipeline pipeline(this->kWidth, this->kHeight);
    pipeline.add<TypeParam>();
    const GLTexture input(this->kWidth, this->kHeight);
    const GLTexture depth(this->kWidth, this->kHeight, GLTexture::Format::Depth);
    GLFramebuffer target(this->kWidth, this->kHeight);
    test::giveInputs(pipeline.get<TypeParam>(), depth);

    const StderrCapture stderrCapture;
    pipeline.render(input, target, &depth);
    EXPECT_EQ(stderrCapture.text().find(test::kMissingUniform), std::string::npos) << stderrCapture.text();
}

TYPED_TEST(EffectFunctionalTest, RendersWithoutGLError_AtDefaultParameters) {
    this->expectRendersCleanly([](TypeParam&) {});
}

TYPED_TEST(EffectFunctionalTest, RendersWithoutGLError_AtMinimumParameters) {
    this->expectRendersCleanly([this](TypeParam& fx) {
        EffectParameters<TypeParam>::minimum(fx, this->kWidth, this->kHeight);
    });
}

TYPED_TEST(EffectFunctionalTest, RendersWithoutGLError_AtMaximumParameters) {
    this->expectRendersCleanly([this](TypeParam& fx) {
        EffectParameters<TypeParam>::maximum(fx, this->kWidth, this->kHeight);
    });
}

TYPED_TEST(EffectFunctionalTest, SurvivesResize_BetweenFrames) {
    EffectPipeline pipeline(this->kWidth, this->kHeight);
    pipeline.add<TypeParam>();
    const GLTexture input(this->kWidth, this->kHeight);
    const GLTexture depth(this->kWidth, this->kHeight, GLTexture::Format::Depth);
    GLFramebuffer target(this->kWidth, this->kHeight);
    test::giveInputs(pipeline.get<TypeParam>(), depth);
    pipeline.render(input, target, &depth);

    const int halfWidth = this->kWidth / 2;
    const int halfHeight = this->kHeight / 2;
    pipeline.resize(halfWidth, halfHeight);
    target.resize(halfWidth, halfHeight);
    const GLTexture smallInput(halfWidth, halfHeight);
    const GLTexture smallDepth(halfWidth, halfHeight, GLTexture::Format::Depth);
    EXPECT_NO_THROW(pipeline.render(smallInput, target, &smallDepth));

    pipeline.resize(this->kWidth, this->kHeight);
    target.resize(this->kWidth, this->kHeight);
    EXPECT_NO_THROW(pipeline.render(input, target, &depth));
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

class EffectChainFunctionalTest : public ContextTest {
    protected:
        template <typename... TEffects>
        static void addAll(EffectPipeline& pipeline, test::TypeList<TEffects...>) {
            (pipeline.add<TEffects>(), ...);
        }

        template <typename... TEffects>
        static void giveAllInputs(EffectPipeline& pipeline, const GLTexture& depth, test::TypeList<TEffects...>) {
            (test::giveInputs(pipeline.get<TEffects>(), depth), ...);
        }

        static void expectChainRendersCleanly(const bool hdr) {
            while (glGetError() != GL_NO_ERROR) {}
            EffectPipeline pipeline(kWidth, kHeight, hdr);
            addAll(pipeline, AllEffects{});
            ASSERT_EQ(pipeline.size(), AllEffects::size);
            const GLTexture input(kWidth, kHeight);
            const GLTexture depth(kWidth, kHeight, GLTexture::Format::Depth);
            GLFramebuffer target(kWidth, kHeight);
            giveAllInputs(pipeline, depth, AllEffects{});

            const StderrCapture stderrCapture;
            for (int frame = 0; frame < kFrames; ++frame)
                EXPECT_NO_THROW(pipeline.render(input, target, &depth));
            EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
            EXPECT_EQ(stderrCapture.text().find(test::kMissingUniform), std::string::npos) << stderrCapture.text();
        }
};

TEST_F(EffectChainFunctionalTest, RendersEveryEffectChained) {
    expectChainRendersCleanly(false);
}

TEST_F(EffectChainFunctionalTest, RendersEveryEffectChained_InHdr) {
    expectChainRendersCleanly(true);
}

// One .slang file per effect in postprocessing/, one folder per effect in multi_layered/.
TEST(EffectList, CoversEveryPostProcessingShader) {
    const std::filesystem::path shaders = std::filesystem::path(SHIMERA_RES_DIR) / "shader";
    std::size_t effectShaders = 0;
    for (const auto& entry : std::filesystem::directory_iterator(shaders / "postprocessing")) {
        if (entry.path().extension() == ".slang" && entry.path().filename() != "postprocess.slang")
            ++effectShaders;
    }
    for (const auto& entry : std::filesystem::directory_iterator(shaders / "multi_layered")) {
        if (entry.is_directory())
            ++effectShaders;
    }
    EXPECT_EQ(effectShaders, AllEffects::size)
        << "a shader in " << shaders.string() << " has no entry in AllEffects, or the reverse";
}
