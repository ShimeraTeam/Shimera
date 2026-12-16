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

#include <stdexcept>

#include "ContextTest.hpp"

using namespace shimera;

/* Disabled because it hangs: without a context glGetError() never stops returning */
TEST(GLFramebuffer, DISABLED_CreateFrameBufferWithoutContext) {
    EXPECT_THROW(GLFramebuffer(800, 600), std::runtime_error);
}

TEST_F(ContextTest, CreateFrameBuffer) {
    const GLFramebuffer framebuffer(800, 600);
    EXPECT_NE(framebuffer.handle(), 0u);
    EXPECT_EQ(framebuffer.width(), 800);
    EXPECT_EQ(framebuffer.height(), 600);
}

TEST_F(ContextTest, CreateFrameBufferWithBadSize) {
    EXPECT_THROW(GLFramebuffer(-1, 600), std::runtime_error);
    EXPECT_THROW(GLFramebuffer(800, -1), std::runtime_error);
    EXPECT_THROW(GLFramebuffer(0, 600), std::runtime_error);
    EXPECT_THROW(GLFramebuffer(800, 0), std::runtime_error);
}

TEST_F(ContextTest, ResizeFrameBufferWithBadSize) {
    GLFramebuffer framebuffer(800, 600);
    EXPECT_THROW(framebuffer.resize(-1, 600), std::runtime_error);
    EXPECT_EQ(framebuffer.width(), 800);
    EXPECT_EQ(framebuffer.height(), 600);
}
