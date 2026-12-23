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

#include "GLFramebuffer.hpp"

#include <GL/glew.h>
#include "GL/GLError.hpp"
#include "GL/GLStateGuard.hpp"

#include <stdexcept>
#include <string>

using shimera::GLFramebuffer;

namespace {

// GL's buffer bits are int macros: as GLbitfield, they combine without a signed operand.
constexpr GLbitfield kColorBufferBit = GL_COLOR_BUFFER_BIT;
constexpr GLbitfield kDepthBufferBit = GL_DEPTH_BUFFER_BIT;
constexpr GLbitfield kStencilBufferBit = GL_STENCIL_BUFFER_BIT;

std::string statusName(const GLenum status) {
    switch (status) {
        case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT: return "INCOMPLETE_ATTACHMENT";
        case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT: return "INCOMPLETE_MISSING_ATTACHMENT";
        case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER: return "INCOMPLETE_DRAW_BUFFER";
        case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER: return "INCOMPLETE_READ_BUFFER";
        case GL_FRAMEBUFFER_UNSUPPORTED: return "UNSUPPORTED";
        case GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE: return "INCOMPLETE_MULTISAMPLE";
        default: return "0x" + std::to_string(status);
    }
}

} // namespace

uint32_t shimera::currentDrawFramebuffer() {
    int current = 0;
    GLC(glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &current));
    return static_cast<uint32_t>(current);
}

void shimera::bindFramebuffer(const uint32_t handle) {
    GLC(glBindFramebuffer(GL_FRAMEBUFFER, handle));
}

void shimera::clearDepth() {
    // glClear ignores the depth buffer entirely when depth writes are masked off, and we
    // cannot know what the host left the mask at.
    GLboolean depthMask = GL_TRUE;
    GLC(glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask));

    GLC(glDepthMask(GL_TRUE));
    GLC(glClear(kDepthBufferBit | kStencilBufferBit));
    GLC(glDepthMask(depthMask));
}

GLFramebuffer::GLFramebuffer(const int width, const int height, const bool samplableDepth,
                             const GLTexture::Format colorFormat)
    : GLFramebuffer(width, height, samplableDepth ? Depth::Texture : Depth::Renderbuffer,
                    colorFormat) {}

GLFramebuffer::GLFramebuffer(const int width, const int height, const Depth depth,
                             const GLTexture::Format colorFormat)
    : m_depthMode(depth), m_colorFormat(colorFormat) {
    resize(width, height);
}

GLFramebuffer::~GLFramebuffer() {
    // Textures go first, they are attachments of the framebuffer below.
    m_color.reset();
    m_depth.reset();
    if (m_rbo != 0) {
        glDeleteRenderbuffers(1, &m_rbo);
    }
    if (m_fbo != 0) {
        glDeleteFramebuffers(1, &m_fbo);
    }
}

void GLFramebuffer::bind() const {
    GLC(glBindFramebuffer(GL_FRAMEBUFFER, m_fbo));
}

void GLFramebuffer::clear(const Color color) {
    GLC(glClearColor(color.m_r, color.m_g, color.m_b, color.m_a));
    GLC(glClear(kColorBufferBit | kDepthBufferBit | kStencilBufferBit));
}

void GLFramebuffer::resize(const int width, const int height) {
    if (width <= 0 || height <= 0)
        throw std::runtime_error("shimera: framebuffer size must be positive, got "
                                 + std::to_string(width) + "x" + std::to_string(height));

    m_width = width;
    m_height = height;

    /* resize() runs outside any render section (window events, pipeline setup), so no
     * outer guard is protecting the host here. So we put a GLStateGuard here. */
    const GLStateGuard guard;

    if (m_fbo == 0) {
        GLC(glGenFramebuffers(1, &m_fbo));
    }
    GLC(glBindFramebuffer(GL_FRAMEBUFFER, m_fbo));

    m_color.emplace(width, height, m_colorFormat);
    GLC(glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                               m_color->getHandle(), 0));

    if (m_depthMode == Depth::Texture) {
        m_depth.emplace(width, height, GLTexture::Format::Depth);
        GLC(glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D,
                                   m_depth->getHandle(), 0));
    } else if (m_depthMode == Depth::Renderbuffer) {
        if (m_rbo == 0) {
            GLC(glGenRenderbuffers(1, &m_rbo));
        }
        GLC(glBindRenderbuffer(GL_RENDERBUFFER, m_rbo));
        GLC(glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height));
        GLC(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER,
                                      m_rbo));
    }

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("shimera: framebuffer incomplete (" + statusName(status) + ")");
}
