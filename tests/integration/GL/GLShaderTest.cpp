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

#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

#include "ContextTest.hpp"
#include "GL/GLShader.hpp"
#include "StderrCapture.hpp"

using namespace shimera;
using shimera::test::StderrCapture;

namespace {

constexpr const char* kVertex = R"(#version 330 core
void main() { gl_Position = vec4(0.0); }
)";

constexpr const char* kFragment = R"(#version 330 core
uniform float u_float;
uniform int u_int;
uniform vec2 u_vec2;
uniform vec3 u_vec3;
uniform vec4 u_vec4;
uniform ivec4 u_ivec4;
uniform mat4 u_mat4;
out vec4 o_color;
void main() {
    o_color = u_mat4 * u_vec4 + vec4(u_ivec4) + vec4(u_vec3, u_float) + vec4(u_vec2, float(u_int), 0.0);
}
)";

constexpr const char* kInvalid = "#version 330 core\nthis is not GLSL\n";

// Declares the same varying as kReadsFloat with another type: each compiles, they cannot link.
constexpr const char* kWritesVec2 = R"(#version 330 core
out vec2 v_value;
void main() { v_value = vec2(1.0); gl_Position = vec4(0.0); }
)";
constexpr const char* kReadsFloat = R"(#version 330 core
in float v_value;
out vec4 o_color;
void main() { o_color = vec4(v_value); }
)";

// The message of the exception thrown by `call`, empty when it throws nothing.
template <typename TCall>
std::string errorOf(TCall call) {
    try {
        call();
    } catch (const std::runtime_error& error) {
        return error.what();
    }
    return {};
}

}

class GLShaderTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
            const auto* test = ::testing::UnitTest::GetInstance()->current_test_info();
            m_folder = std::filesystem::temp_directory_path() / ("shimera_" + std::string(test->name()));
            std::filesystem::create_directories(m_folder);
        }

        void TearDown() override {
            glUseProgram(0);
            std::error_code ignored;
            std::filesystem::remove_all(m_folder, ignored);
        }

        [[nodiscard]] std::string writeFile(const std::string& name, const std::string& content) const {
            const std::filesystem::path path = m_folder / name;
            std::ofstream(path) << content;
            return path.string();
        }

        [[nodiscard]] std::string missingFile(const std::string& name) const {
            return (m_folder / name).string();
        }

        template <std::size_t N>
        static std::array<float, N> readUniform(const GLShader& shader, const char* name) {
            std::array<float, N> values{};
            glGetUniformfv(shader.handle(), glGetUniformLocation(shader.handle(), name), values.data());
            return values;
        }

        std::filesystem::path m_folder;
};

TEST_F(GLShaderTest, CreatesProgram_FromMemory) {
    const auto shader = GLShader::fromMemory(kVertex, kFragment, "valid");
    EXPECT_EQ(glIsProgram(shader->handle()), GL_TRUE);
    EXPECT_EQ(shader->name(), "valid");
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(GLShaderTest, CreatesProgram_FromFiles) {
    const std::string fragment = writeFile("valid.frag", kFragment);
    const auto shader = GLShader::fromFiles(writeFile("valid.vert", kVertex), fragment);
    EXPECT_EQ(glIsProgram(shader->handle()), GL_TRUE);
    EXPECT_EQ(shader->name(), fragment);
}

TEST_F(GLShaderTest, NamesTheFile_WhenVertexShaderIsMissing) {
    const std::string missing = missingFile("missing.vert");
    const std::string error = errorOf([&] { GLShader::fromFiles(missing, writeFile("valid.frag", kFragment)); });
    EXPECT_NE(error.find("cannot read vertex shader '" + missing + "'"), std::string::npos) << error;
}

TEST_F(GLShaderTest, NamesTheFile_WhenFragmentShaderIsMissing) {
    const std::string missing = missingFile("missing.frag");
    const std::string error = errorOf([&] { GLShader::fromFiles(writeFile("valid.vert", kVertex), missing); });
    EXPECT_NE(error.find("cannot read fragment shader '" + missing + "'"), std::string::npos) << error;
}

TEST_F(GLShaderTest, NamesStageAndShader_WhenVertexDoesNotCompile) {
    const std::string error = errorOf([] { GLShader::fromMemory(kInvalid, kFragment, "broken"); });
    EXPECT_NE(error.find("failed to compile vertex shader 'broken'"), std::string::npos) << error;
}

TEST_F(GLShaderTest, NamesStageAndShader_WhenFragmentDoesNotCompile) {
    const std::string error = errorOf([] { GLShader::fromMemory(kVertex, kInvalid, "broken"); });
    EXPECT_NE(error.find("failed to compile fragment shader 'broken'"), std::string::npos) << error;
}

TEST_F(GLShaderTest, Throws_WhenSourceIsEmpty) {
    EXPECT_THROW(GLShader::fromMemory("", "", "empty"), std::runtime_error);
}

TEST_F(GLShaderTest, NamesShader_WhenProgramDoesNotLink) {
    const std::string error = errorOf([] { GLShader::fromMemory(kWritesVec2, kReadsFloat, "mismatch"); });
    EXPECT_NE(error.find("failed to link shader 'mismatch'"), std::string::npos) << error;
}

TEST_F(GLShaderTest, KeepsHostProgramBound_WhenCreationFails) {
    const auto host = GLShader::fromMemory(kVertex, kFragment, "host");
    glUseProgram(host->handle());

    EXPECT_THROW(GLShader::fromMemory(kVertex, kInvalid, "broken"), std::runtime_error);
    EXPECT_THROW(GLShader::fromMemory(kWritesVec2, kReadsFloat, "mismatch"), std::runtime_error);

    GLint current = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &current);
    EXPECT_EQ(static_cast<GLuint>(current), host->handle());
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(GLShaderTest, DeletesProgram_WhenDestroyed) {
    auto shader = GLShader::fromMemory(kVertex, kFragment, "short-lived");
    const uint32_t handle = shader->handle();
    shader.reset();
    EXPECT_EQ(glIsProgram(handle), GL_FALSE);
}

TEST_F(GLShaderTest, UploadsEveryUniformType) {
    const auto shader = GLShader::fromMemory(kVertex, kFragment, "uniforms");
    Mat4 matrix{};
    std::array<float, 16> expectedMatrix{};
    for (int i = 0; i < 16; ++i) {
        matrix.m[i] = static_cast<float>(i + 1);
        expectedMatrix[static_cast<std::size_t>(i)] = matrix.m[i];
    }

    EXPECT_TRUE(shader->trySetUniform("u_float", 1.5f));
    EXPECT_TRUE(shader->trySetUniform("u_int", 7));
    EXPECT_TRUE(shader->trySetUniform("u_vec2", Vec2(1.0f, 2.0f)));
    EXPECT_TRUE(shader->trySetUniform("u_vec3", Vec3(3.0f, 4.0f, 5.0f)));
    EXPECT_TRUE(shader->trySetUniform("u_vec4", Vec4(6.0f, 7.0f, 8.0f, 9.0f)));
    EXPECT_TRUE(shader->trySetUniform("u_ivec4", Vec4(10, 11, 12, 13)));
    EXPECT_TRUE(shader->trySetUniform("u_mat4", matrix));

    EXPECT_EQ(readUniform<1>(*shader, "u_float"), (std::array{1.5f}));
    EXPECT_EQ(readUniform<1>(*shader, "u_int"), (std::array{7.0f}));
    EXPECT_EQ(readUniform<2>(*shader, "u_vec2"), (std::array{1.0f, 2.0f}));
    EXPECT_EQ(readUniform<3>(*shader, "u_vec3"), (std::array{3.0f, 4.0f, 5.0f}));
    EXPECT_EQ(readUniform<4>(*shader, "u_vec4"), (std::array{6.0f, 7.0f, 8.0f, 9.0f}));
    EXPECT_EQ(readUniform<4>(*shader, "u_ivec4"), (std::array{10.0f, 11.0f, 12.0f, 13.0f}));
    EXPECT_EQ(readUniform<16>(*shader, "u_mat4"), expectedMatrix);
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(GLShaderTest, ReportsMissingUniform_OnStderr) {
    const auto shader = GLShader::fromMemory(kVertex, kFragment, "uniforms");
    const StderrCapture stderrCapture;
    shader->setUniform("u_missing", 1.0f);
    EXPECT_NE(stderrCapture.text().find("'u_missing' not found in shader 'uniforms'"), std::string::npos)
        << stderrCapture.text();
}

TEST_F(GLShaderTest, StaysQuiet_WhenTryingMissingUniform) {
    const auto shader = GLShader::fromMemory(kVertex, kFragment, "uniforms");
    const StderrCapture stderrCapture;
    EXPECT_FALSE(shader->trySetUniform("u_missing", 1.0f));
    EXPECT_EQ(stderrCapture.text(), "");
}
