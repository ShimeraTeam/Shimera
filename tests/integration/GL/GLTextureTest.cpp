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

#include <utility>

#include "ContextTest.hpp"

using namespace shimera;

class GLTextureTest : public ContextTest {
    protected:
        void SetUp() override {
            while (glGetError() != GL_NO_ERROR) {}
        }

        static bool isAlive(const uint32_t handle) {
            return glIsTexture(handle) == GL_TRUE;
        }

        static GLint internalFormat(const GLTexture& texture) {
            const GLStateGuard guard;
            GLint format = 0;
            texture.bind();
            glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &format);
            return format;
        }
};

TEST_F(GLTextureTest, CreatesAndOwnsItsTexture) {
    const GLTexture texture(64, 32);
    EXPECT_TRUE(isAlive(texture.getHandle()));
    EXPECT_TRUE(texture.owned());
    EXPECT_EQ(texture.getWidth(), 64);
    EXPECT_EQ(texture.getHeight(), 32);
    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(GLTextureTest, UsesTheRightStorage_ForEachFormat) {
    EXPECT_EQ(internalFormat(GLTexture(8, 8, GLTexture::Format::Color)), GL_RGBA8);
    EXPECT_EQ(internalFormat(GLTexture(8, 8, GLTexture::Format::ColorHDR)), GL_RGBA16F);
    EXPECT_EQ(internalFormat(GLTexture(8, 8, GLTexture::Format::Depth)), GL_DEPTH24_STENCIL8);
}

TEST_F(GLTextureTest, BindsToTheGivenSlot) {
    const GLTexture texture(8, 8);
    const GLStateGuard guard;
    texture.bind(3);
    GLint active = 0;
    GLint bound = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
    EXPECT_EQ(active, GL_TEXTURE3);
    EXPECT_EQ(static_cast<uint32_t>(bound), texture.getHandle());
}

TEST_F(GLTextureTest, DeletesItsTexture_WhenDestroyed) {
    uint32_t handle = 0;
    {
        const GLTexture texture(8, 8);
        handle = texture.getHandle();
    }
    EXPECT_FALSE(isAlive(handle));
}

// A texture created by the host belongs to the host.
TEST_F(GLTextureTest, KeepsHostTexture_WhenDestroyed) {
    const GLTexture host(8, 8);
    {
        const GLTexture adopted(host.getHandle(), 8, 8);
        EXPECT_FALSE(adopted.owned());
    }
    EXPECT_TRUE(isAlive(host.getHandle()));
}

TEST_F(GLTextureTest, TransfersOwnership_WhenMoveConstructed) {
    uint32_t handle = 0;
    {
        GLTexture source(64, 32, GLTexture::Format::ColorHDR);
        handle = source.getHandle();
        const GLTexture moved(std::move(source));
        EXPECT_EQ(moved.getHandle(), handle);
        EXPECT_TRUE(moved.owned());
        EXPECT_EQ(moved.getWidth(), 64);
        EXPECT_EQ(moved.getHeight(), 32);
        EXPECT_EQ(moved.getFormat(), GLTexture::Format::ColorHDR);
        EXPECT_EQ(source.getHandle(), 0u);
        EXPECT_FALSE(source.owned());
        EXPECT_TRUE(isAlive(handle));
    }
    EXPECT_FALSE(isAlive(handle));
}

TEST_F(GLTextureTest, TransfersOwnership_WhenMoveAssigned) {
    GLTexture target(8, 8);
    const uint32_t replaced = target.getHandle();
    uint32_t handle = 0;
    {
        GLTexture source(64, 32, GLTexture::Format::ColorHDR);
        handle = source.getHandle();
        target = std::move(source);
        EXPECT_EQ(source.getHandle(), 0u);
        EXPECT_FALSE(source.owned());
    }
    // The texture outlives its first owner, and the one it replaced is not leaked.
    EXPECT_TRUE(isAlive(handle));
    EXPECT_FALSE(isAlive(replaced));
    EXPECT_EQ(target.getHandle(), handle);
    EXPECT_TRUE(target.owned());
    EXPECT_EQ(target.getWidth(), 64);
    EXPECT_EQ(target.getHeight(), 32);
    EXPECT_EQ(target.getFormat(), GLTexture::Format::ColorHDR);
}

TEST_F(GLTextureTest, KeepsItsTexture_WhenMoveAssignedToItself) {
    GLTexture texture(8, 8);
    const uint32_t handle = texture.getHandle();
    GLTexture& itself = texture;
    texture = std::move(itself);
    EXPECT_EQ(texture.getHandle(), handle);
    EXPECT_TRUE(isAlive(handle));
}
