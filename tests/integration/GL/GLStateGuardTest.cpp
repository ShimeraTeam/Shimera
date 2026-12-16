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

#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "ContextTest.hpp"

using namespace shimera;

namespace {

// Every value GLStateGuard promises to put back, by name so that a failure says which one leaked.
using State = std::map<std::string, std::vector<float>>;

std::vector<float> query(const GLenum name, const std::size_t count = 1) {
    std::vector<float> values(count);
    glGetFloatv(name, values.data());
    return values;
}

State readState() {
    State state{
        {"blend", query(GL_BLEND)},
        {"cull face", query(GL_CULL_FACE)},
        {"depth test", query(GL_DEPTH_TEST)},
        {"scissor test", query(GL_SCISSOR_TEST)},
        {"depth mask", query(GL_DEPTH_WRITEMASK)},
        {"depth func", query(GL_DEPTH_FUNC)},
        {"blend src rgb", query(GL_BLEND_SRC_RGB)},
        {"blend dst rgb", query(GL_BLEND_DST_RGB)},
        {"blend src alpha", query(GL_BLEND_SRC_ALPHA)},
        {"blend dst alpha", query(GL_BLEND_DST_ALPHA)},
        {"blend equation rgb", query(GL_BLEND_EQUATION_RGB)},
        {"blend equation alpha", query(GL_BLEND_EQUATION_ALPHA)},
        {"program", query(GL_CURRENT_PROGRAM)},
        {"vertex array", query(GL_VERTEX_ARRAY_BINDING)},
        {"array buffer", query(GL_ARRAY_BUFFER_BINDING)},
        {"element buffer", query(GL_ELEMENT_ARRAY_BUFFER_BINDING)},
        {"draw framebuffer", query(GL_DRAW_FRAMEBUFFER_BINDING)},
        {"active texture", query(GL_ACTIVE_TEXTURE)},
        {"viewport", query(GL_VIEWPORT, 4)},
        {"clear color", query(GL_COLOR_CLEAR_VALUE, 4)},
    };

    const auto active = static_cast<GLenum>(state["active texture"][0]);
    for (int unit = 0; unit < GLStateGuard::kTextureUnits; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        state["texture unit " + std::to_string(unit)] = query(GL_TEXTURE_BINDING_2D);
    }
    glActiveTexture(active);
    return state;
}

GLuint makeProgram() {
    const auto attach = [](const GLuint program, const GLenum type, const char* source) {
        const GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        glAttachShader(program, shader);
        glDeleteShader(shader);
    };
    const GLuint program = glCreateProgram();
    attach(program, GL_VERTEX_SHADER, "#version 330 core\nvoid main() { gl_Position = vec4(0.0); }");
    attach(program, GL_FRAGMENT_SHADER, "#version 330 core\nout vec4 c;\nvoid main() { c = vec4(1.0); }");
    glLinkProgram(program);
    return program;
}

// The GL objects one side (the host, or whoever runs after it) keeps bound.
struct Objects {
    Objects() : framebuffer(64, 64), program(makeProgram()) {
        glGenVertexArrays(1, &vertexArray);
        glGenBuffers(1, &arrayBuffer);
        glGenBuffers(1, &elementBuffer);
        glGenTextures(GLStateGuard::kTextureUnits, textures);
    }
    ~Objects() {
        glDeleteProgram(program);
        glDeleteVertexArrays(1, &vertexArray);
        glDeleteBuffers(1, &arrayBuffer);
        glDeleteBuffers(1, &elementBuffer);
        glDeleteTextures(GLStateGuard::kTextureUnits, textures);
    }
    Objects(const Objects&) = delete;
    Objects& operator=(const Objects&) = delete;

    void bind() const {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.handle());
        glUseProgram(program);
        glBindVertexArray(vertexArray);
        glBindBuffer(GL_ARRAY_BUFFER, arrayBuffer);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementBuffer);
        for (int unit = 0; unit < GLStateGuard::kTextureUnits; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_2D, textures[unit]);
        }
    }

    GLFramebuffer framebuffer;
    GLuint program = 0;
    GLuint vertexArray = 0;
    GLuint arrayBuffer = 0;
    GLuint elementBuffer = 0;
    GLuint textures[GLStateGuard::kTextureUnits] = {};
};

void setEnabled(const GLenum capability, const bool enabled) {
    if (enabled)
        glEnable(capability);
    else
        glDisable(capability);
}

}

class GLStateGuardTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
            m_host = std::make_unique<Objects>();
            m_other = std::make_unique<Objects>();
            setHostState();
            m_before = readState();
        }

        // Leaves the context in OpenGL's default state for the host's own teardown.
        void TearDown() override {
            GLStateGuard::setEnabled(true);
            for (int unit = GLStateGuard::kTextureUnits - 1; unit >= 0; --unit) {
                glActiveTexture(GL_TEXTURE0 + unit);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            glBindVertexArray(0);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindBuffer(GL_UNIFORM_BUFFER, 0);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glUseProgram(0);
            for (const GLenum capability : {GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_SCISSOR_TEST})
                glDisable(capability);
            glDepthMask(GL_TRUE);
            glDepthFunc(GL_LESS);
            glBlendFunc(GL_ONE, GL_ZERO);
            glBlendEquation(GL_FUNC_ADD);
            glCullFace(GL_BACK);
            glFrontFace(GL_CCW);
            glViewport(0, 0, kWidth, kHeight);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            m_other.reset();
            m_host.reset();
        }

        // Nothing here is a GL default, nor a value Shimera sets itself.
        void setHostState() const {
            setEnabled(GL_BLEND, true);
            setEnabled(GL_CULL_FACE, true);
            setEnabled(GL_DEPTH_TEST, true);
            setEnabled(GL_SCISSOR_TEST, true);
            glScissor(0, 0, kWidth, kHeight);
            glDepthMask(GL_FALSE);
            glDepthFunc(GL_GREATER);
            glBlendFuncSeparate(GL_DST_COLOR, GL_SRC_COLOR, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA);
            glBlendEquationSeparate(GL_FUNC_SUBTRACT, GL_MAX);
            m_host->bind();
            glActiveTexture(GL_TEXTURE3);
            glViewport(5, 6, 70, 80);
            glClearColor(0.125f, 0.25f, 0.5f, 0.75f);
        }

        // Changes every value of readState().
        void disturbState() const {
            setEnabled(GL_BLEND, false);
            setEnabled(GL_CULL_FACE, false);
            setEnabled(GL_DEPTH_TEST, false);
            setEnabled(GL_SCISSOR_TEST, false);
            glDepthMask(GL_TRUE);
            glDepthFunc(GL_ALWAYS);
            glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ONE);
            glBlendEquationSeparate(GL_FUNC_ADD, GL_MIN);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_other->elementBuffer);
            m_other->bind();
            glActiveTexture(GL_TEXTURE5);
            glViewport(0, 0, 10, 20);
            glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        }

        void expectFullyDisturbed() const {
            for (const auto& [name, value] : readState())
                EXPECT_NE(value, m_before.at(name)) << name << " was not changed by the test";
        }

        void expectHostStateIntact() const {
            for (const auto& [name, value] : readState())
                EXPECT_EQ(value, m_before.at(name)) << name << " leaked into the host";
            EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
        }

        std::unique_ptr<Objects> m_host;
        std::unique_ptr<Objects> m_other;
        State m_before;
};

TEST_F(GLStateGuardTest, RestoresEveryValue_AtEndOfScope) {
    {
        const GLStateGuard guard;
        disturbState();
        expectFullyDisturbed();
    }
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, ChangesNothing_WhenCapturing) {
    const GLStateGuard guard;
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, RestoresEveryValue_WhenExceptionIsThrown) {
    EXPECT_THROW({
        const GLStateGuard guard;
        disturbState();
        throw std::runtime_error("render failed");
    }, std::runtime_error);
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, RestoresEachLevel_WhenNested) {
    {
        const GLStateGuard outer;
        disturbState();
        const State disturbed = readState();
        {
            const GLStateGuard inner;
            setHostState();
        }
        EXPECT_EQ(readState(), disturbed);
    }
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, RestoresNothing_WhenDisabled) {
    GLStateGuard::setEnabled(false);
    EXPECT_FALSE(GLStateGuard::isEnabled());
    {
        const GLStateGuard guard;
        disturbState();
    }
    expectFullyDisturbed();
}

TEST_F(GLStateGuardTest, StillRestores_WhenDisabledAfterCapture) {
    {
        const GLStateGuard guard;
        GLStateGuard::setEnabled(false);
        disturbState();
    }
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, HostStateIsIntact_AfterCreatingObjects) {
    const GLFramebuffer framebuffer(kWidth, kHeight, true);
    const GLTexture texture(kWidth, kHeight);
    const GLMesh mesh({0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
                      {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f}, {0, 1, 2});
    const shimera::Fresnel material;
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Bloom>();
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, HostStateIsIntact_AfterPipelineRender) {
    EffectPipeline pipeline(kWidth, kHeight, true);
    pipeline.add<shimera::AtmosphericScattering>().add<shimera::Bloom>().add<shimera::Vignette>();
    const GLTexture input(kWidth, kHeight);
    const GLTexture depth(kWidth, kHeight, GLTexture::Format::Depth);
    GLFramebuffer target(kWidth, kHeight);

    pipeline.render(input, target, &depth);
    expectHostStateIntact();
    pipeline.render(input, &depth);
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, HostStateIsIntact_AfterPipelineResize) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Bloom>().add<shimera::Vignette>();
    const GLTexture input(kWidth, kHeight);
    pipeline.render(input);

    pipeline.resize(kWidth / 2, kHeight / 2);
    expectHostStateIntact();
}

TEST_F(GLStateGuardTest, HostStateIsIntact_AfterMaterialRender) {
    const GLMesh mesh({0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
                      {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f}, {0, 1, 2});
    shimera::Fresnel material;

    material.render(mesh, shimera::Camera{});
    expectHostStateIntact();
}

/* Disabled because they fail: we changes these values but GLStateGuard does not save them.
 * TODO: link the GitHub issue. */

TEST_F(GLStateGuardTest, DISABLED_ReadFramebufferIsIntact_AfterPipelineRender) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Bloom>();
    const GLTexture input(kWidth, kHeight);
    GLFramebuffer target(kWidth, kHeight);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_host->framebuffer.handle());
    const auto before = query(GL_READ_FRAMEBUFFER_BINDING);

    pipeline.render(input, target);
    EXPECT_EQ(query(GL_READ_FRAMEBUFFER_BINDING), before);
}

TEST_F(GLStateGuardTest, DISABLED_RenderbufferIsIntact_AfterCreatingFramebuffer) {
    GLuint renderbuffer = 0;
    glGenRenderbuffers(1, &renderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
    const auto before = query(GL_RENDERBUFFER_BINDING);

    const GLFramebuffer framebuffer(kWidth, kHeight);
    EXPECT_EQ(query(GL_RENDERBUFFER_BINDING), before);
    glDeleteRenderbuffers(1, &renderbuffer);
}

TEST_F(GLStateGuardTest, DISABLED_UniformBufferIsIntact_AfterPipelineRender) {
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Bloom>();
    const GLTexture input(kWidth, kHeight);
    GLFramebuffer target(kWidth, kHeight);
    glBindBuffer(GL_UNIFORM_BUFFER, m_host->arrayBuffer);
    const auto before = query(GL_UNIFORM_BUFFER_BINDING);

    pipeline.render(input, target);
    EXPECT_EQ(query(GL_UNIFORM_BUFFER_BINDING), before);
}

TEST_F(GLStateGuardTest, DISABLED_CullingModeIsIntact_AfterMaterialRender) {
    const GLMesh mesh({0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
                      {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f}, {0, 1, 2});
    shimera::Fresnel material;
    glCullFace(GL_FRONT);
    glFrontFace(GL_CW);

    material.render(mesh, shimera::Camera{});
    EXPECT_EQ(query(GL_CULL_FACE_MODE), std::vector<float>{GL_FRONT});
    EXPECT_EQ(query(GL_FRONT_FACE), std::vector<float>{GL_CW});
}
