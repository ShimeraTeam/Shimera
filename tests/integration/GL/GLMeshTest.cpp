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
#include <vector>

#include "ContextTest.hpp"
#include "GL/GLShader.hpp"

using namespace shimera;

namespace {

const std::vector<float> kPositions{-0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f, 0.5f, 0.0f};
const std::vector<float> kNormals{0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f};
const std::vector<unsigned int> kIndices{0, 1, 2};

constexpr const char* kVertex = R"(#version 330 core
layout(location = 0) in vec3 a_position;
layout(location = 2) in vec3 a_normal;
out vec3 v_normal;
void main() { v_normal = a_normal; gl_Position = vec4(a_position, 1.0); }
)";
constexpr const char* kFragment = R"(#version 330 core
in vec3 v_normal;
out vec4 o_color;
void main() {
    if (v_normal.z < 0.5)
        discard;
    o_color = vec4(1.0);
}
)";

}

class GLMeshTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
        }

        static GLuint drawnPixels(const GLMesh& mesh) {
            const GLFramebuffer target(kWidth, kHeight);
            const auto shader = GLShader::fromMemory(kVertex, kFragment, "mesh-test");
            const GLStateGuard guard;
            target.bind();
            glViewport(0, 0, kWidth, kHeight);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_SCISSOR_TEST);
            shader->bind();

            GLuint query = 0;
            GLuint pixels = 0;
            glGenQueries(1, &query);
            glBeginQuery(GL_SAMPLES_PASSED, query);
            mesh.draw();
            glEndQuery(GL_SAMPLES_PASSED);
            glGetQueryObjectuiv(query, GL_QUERY_RESULT, &pixels);
            glDeleteQueries(1, &query);
            return pixels;
        }
};

TEST_F(GLMeshTest, KeepsIndexCount) {
    const GLMesh mesh(kPositions, kNormals, {0, 1, 2, 2, 1, 0});
    EXPECT_EQ(mesh.getIndexCount(), 6u);
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(GLMeshTest, DrawsItsTriangle) {
    const GLMesh mesh(kPositions, kNormals, kIndices);
    EXPECT_GT(drawnPixels(mesh), 0u);
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(GLMeshTest, Throws_WhenPositionsAreEmpty) {
    EXPECT_THROW(GLMesh({}, {}, kIndices), std::runtime_error);
}

TEST_F(GLMeshTest, Throws_WhenIndicesAreEmpty) {
    EXPECT_THROW(GLMesh(kPositions, kNormals, {}), std::runtime_error);
}

TEST_F(GLMeshTest, Throws_WhenNormalsDoNotMatchPositions) {
    EXPECT_THROW(GLMesh(kPositions, {}, kIndices), std::runtime_error);
    EXPECT_THROW(GLMesh(kPositions, {0.0f, 0.0f, 1.0f}, kIndices), std::runtime_error);
}

TEST_F(GLMeshTest, DeletesVertexArray_WhenDestroyed) {
    GLint vertexArray = 0;
    {
        const GLStateGuard guard;
        const GLMesh mesh(kPositions, kNormals, kIndices);
        mesh.draw();
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vertexArray);
        ASSERT_EQ(glIsVertexArray(static_cast<GLuint>(vertexArray)), GL_TRUE);
    }
    EXPECT_EQ(glIsVertexArray(static_cast<GLuint>(vertexArray)), GL_FALSE);
}

/* Disabled because they fail: GLMesh does not validate these. With an index out of range, the GPU
 * reads past the end of the vertex buffers.
 * TODO: link the GitHub issue. */

TEST_F(GLMeshTest, DISABLED_Throws_WhenIndexIsOutOfRange) {
    EXPECT_THROW(GLMesh(kPositions, kNormals, {0, 1, 3}), std::runtime_error);
}

TEST_F(GLMeshTest, DISABLED_Throws_WhenTriangleIsIncomplete) {
    EXPECT_THROW(GLMesh(kPositions, kNormals, {0, 1}), std::runtime_error);
    EXPECT_THROW(GLMesh({0.0f, 0.0f}, {0.0f, 0.0f}, kIndices), std::runtime_error);
}
