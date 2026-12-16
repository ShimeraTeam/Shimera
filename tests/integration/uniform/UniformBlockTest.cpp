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

#include <cstring>
#include <memory>
#include <utility>
#include <vector>

#include "ContextTest.hpp"
#include "GL/GLShader.hpp"
#include "uniform/UniformBlock.hpp"

using namespace shimera;

namespace {

constexpr const char* kVertex = R"(#version 330 core
layout(location = 0) in vec2 a_position;
void main() { gl_Position = vec4(a_position, 0.0, 1.0); }
)";

constexpr const char* kFragment = R"(#version 330 core
layout(std140) uniform Params {
    float intensity;
    vec2 offset;
    vec4 tint;
    mat4 transform;
} params;
out vec4 o_color;
void main() { o_color = params.tint * params.intensity + vec4(params.offset, 0.0, 0.0) + params.transform[0]; }
)";

constexpr int kIntensityOffset = 0;
constexpr int kOffsetOffset = 8;
constexpr int kTintOffset = 16;
constexpr int kTransformOffset = 32;
constexpr std::size_t kBlockSize = 96;

}

class UniformBlockTest : public ContextTest {
    protected:
        void SetUp() override {
            m_shader = GLShader::fromMemory(kVertex, kFragment, "uniform-block-test");
            m_blocks = UniformBlock::discoverAll(m_shader->handle());
        }

        static std::vector<uint8_t> gpuBytes(const UniformBlock& block) {
            GLint buffer = 0;
            glGetIntegeri_v(GL_UNIFORM_BUFFER_BINDING, block.bindingPoint(), &buffer);
            std::vector<uint8_t> bytes(block.byteSize());
            glBindBuffer(GL_UNIFORM_BUFFER, static_cast<GLuint>(buffer));
            glGetBufferSubData(GL_UNIFORM_BUFFER, 0, static_cast<GLsizeiptr>(bytes.size()), bytes.data());
            return bytes;
        }

        template <typename T>
        static T read(const std::vector<uint8_t>& bytes, const int offset) {
            T value{};
            std::memcpy(&value, bytes.data() + offset, sizeof(T));
            return value;
        }

        std::unique_ptr<GLShader> m_shader;
        std::vector<UniformBlock> m_blocks;
};

TEST_F(UniformBlockTest, FindsOneBlock_WithItsStd140Size) {
    ASSERT_EQ(m_blocks.size(), 1u);
    EXPECT_EQ(m_blocks[0].byteSize(), kBlockSize);
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(UniformBlockTest, HoldsMembers_ByTheirBareName) {
    ASSERT_EQ(m_blocks.size(), 1u);
    const UniformBlock& block = m_blocks[0];
    EXPECT_TRUE(block.holds("intensity"));
    EXPECT_TRUE(block.holds("offset"));
    EXPECT_TRUE(block.holds("tint"));
    EXPECT_TRUE(block.holds("transform"));
    EXPECT_FALSE(block.holds("params.intensity"));
    EXPECT_FALSE(block.holds("missing"));
}

TEST_F(UniformBlockTest, RefusesWrite_WhenMemberIsUnknown) {
    ASSERT_EQ(m_blocks.size(), 1u);
    EXPECT_FALSE(m_blocks[0].write("missing", 1.0f));
}

TEST_F(UniformBlockTest, UploadsEveryType_AtItsStd140Offset) {
    ASSERT_EQ(m_blocks.size(), 1u);
    UniformBlock& block = m_blocks[0];
    Mat4 transform{};
    for (int i = 0; i < 16; ++i)
        transform.m[i] = static_cast<float>(i);

    EXPECT_TRUE(block.write("intensity", 0.5f));
    EXPECT_TRUE(block.write("offset", Vec2<float>(1.0f, 2.0f)));
    EXPECT_TRUE(block.write("tint", Vec4<float>(0.1f, 0.2f, 0.3f, 0.4f)));
    EXPECT_TRUE(block.write("transform", transform));
    block.bind();

    const std::vector<uint8_t> bytes = gpuBytes(block);
    EXPECT_EQ(read<float>(bytes, kIntensityOffset), 0.5f);
    EXPECT_EQ(read<float>(bytes, kOffsetOffset), 1.0f);
    EXPECT_EQ(read<float>(bytes, kOffsetOffset + 4), 2.0f);
    EXPECT_EQ(read<float>(bytes, kTintOffset), 0.1f);
    EXPECT_EQ(read<float>(bytes, kTintOffset + 12), 0.4f);
    for (int i = 0; i < 16; ++i)
        EXPECT_EQ(read<float>(bytes, kTransformOffset + i * 4), static_cast<float>(i)) << "transform[" << i << "]";
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(UniformBlockTest, SkipsUpload_WhenValueDidNotChange) {
    ASSERT_EQ(m_blocks.size(), 1u);
    UniformBlock& block = m_blocks[0];
    block.write("intensity", 0.5f);
    block.bind();

    const float marker = 42.0f;
    glBufferSubData(GL_UNIFORM_BUFFER, kIntensityOffset, sizeof(marker), &marker);

    block.write("intensity", 0.5f);
    block.bind();
    EXPECT_EQ(read<float>(gpuBytes(block), kIntensityOffset), marker);
}

TEST_F(UniformBlockTest, Uploads_WhenValueChanged) {
    ASSERT_EQ(m_blocks.size(), 1u);
    UniformBlock& block = m_blocks[0];
    block.write("intensity", 0.5f);
    block.bind();

    block.write("intensity", 0.75f);
    block.bind();
    EXPECT_EQ(read<float>(gpuBytes(block), kIntensityOffset), 0.75f);
}

TEST_F(UniformBlockTest, KeepsItsMembers_WhenMoved) {
    ASSERT_EQ(m_blocks.size(), 1u);
    UniformBlock moved(std::move(m_blocks[0]));
    EXPECT_TRUE(moved.holds("intensity"));
    EXPECT_EQ(moved.byteSize(), kBlockSize);

    moved.write("intensity", 0.25f);
    moved.bind();
    EXPECT_EQ(read<float>(gpuBytes(moved), kIntensityOffset), 0.25f);
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}
