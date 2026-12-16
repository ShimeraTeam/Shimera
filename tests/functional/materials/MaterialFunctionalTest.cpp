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

#include <memory>
#include <string>
#include <vector>

#include "ContextTest.hpp"
#include "StderrCapture.hpp"

using namespace shimera;
using shimera::test::StderrCapture;

namespace {

constexpr int kFrames = 3;

template <typename TMaterial>
struct MaterialParameters;

template <>
struct MaterialParameters<Fresnel> {
    static constexpr const char* kName = "Fresnel";
    static void minimum(Fresnel& material) {
        material.withColor(Vec3(0.0f, 0.0f, 0.0f)).withPower(0.1f).withReflectance(0.0f).withIntensity(0.0f);
    }
    static void maximum(Fresnel& material) {
        material.withColor(Vec3(1.0f, 1.0f, 1.0f)).withPower(10.0f).withReflectance(1.0f).withIntensity(5.0f);
    }
};

using AllMaterials = ::testing::Types<Fresnel>;

struct MaterialNames {
    template <typename TMaterial>
    static std::string GetName(int) { return MaterialParameters<TMaterial>::kName; }
};

}

template <typename TMaterial>
class MaterialFunctionalTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
            m_mesh = std::make_unique<GLMesh>(
                std::vector<float>{-0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f, 0.5f, 0.0f},
                std::vector<float>{0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
                std::vector<unsigned int>{0, 1, 2});
            m_camera = shimera::Camera::perspective(Vec3(0.0f, 0.0f, 3.0f), Vec3(0.0f, 0.0f, 0.0f),
                                           Vec3(0.0f, 1.0f, 0.0f), 60.0f,
                                           static_cast<float>(kWidth) / static_cast<float>(kHeight));
            m_target = std::make_unique<GLFramebuffer>(kWidth, kHeight);
        }

        void renderFrames(TMaterial& material) {
            m_target->bind();
            for (int frame = 0; frame < kFrames; ++frame)
                material.render(*m_mesh, m_camera);
        }

        template <typename TConfigure>
        void expectRendersCleanly(TConfigure configure) {
            TMaterial material;
            configure(material);
            EXPECT_NO_THROW(renderFrames(material));
            EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
        }

        std::unique_ptr<GLMesh> m_mesh;
        shimera::Camera m_camera;
        std::unique_ptr<GLFramebuffer> m_target;
};

TYPED_TEST_SUITE(MaterialFunctionalTest, AllMaterials, MaterialNames);

TYPED_TEST(MaterialFunctionalTest, CompilesAndLinks) {
    EXPECT_NO_THROW(TypeParam{});
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TYPED_TEST(MaterialFunctionalTest, ReportsItsName) {
    const TypeParam material;
    EXPECT_EQ(material.getName(), MaterialParameters<TypeParam>::kName);
}

TYPED_TEST(MaterialFunctionalTest, FindsEveryUniform) {
    TypeParam material;
    const StderrCapture stderrCapture;
    this->renderFrames(material);
    EXPECT_EQ(stderrCapture.text().find(test::kMissingUniform), std::string::npos) << stderrCapture.text();
}

TYPED_TEST(MaterialFunctionalTest, RendersWithoutGLError_AtDefaultParameters) {
    this->expectRendersCleanly([](TypeParam&) {});
}

TYPED_TEST(MaterialFunctionalTest, RendersWithoutGLError_AtMinimumParameters) {
    this->expectRendersCleanly([](TypeParam& material) { MaterialParameters<TypeParam>::minimum(material); });
}

TYPED_TEST(MaterialFunctionalTest, RendersWithoutGLError_AtMaximumParameters) {
    this->expectRendersCleanly([](TypeParam& material) { MaterialParameters<TypeParam>::maximum(material); });
}

TYPED_TEST(MaterialFunctionalTest, RendersWithoutGLError_WithEveryBlendMode) {
    for (const auto blend : {shimera::Material::Blend::None, shimera::Material::Blend::Alpha,
                             shimera::Material::Blend::Premultiplied, shimera::Material::Blend::Additive}) {
        this->expectRendersCleanly([blend](TypeParam& material) { material.setBlend(blend); });
    }
}
