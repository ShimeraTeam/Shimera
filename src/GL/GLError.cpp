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

#include "GLError.hpp"

#include <GL/glew.h>

#include <string>
#include <string_view>

#include "common/Log.hpp"

namespace {

std::string_view glErrorName(const GLenum error) {
    switch (error) {
        case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
        case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
        case GL_STACK_UNDERFLOW: return "GL_STACK_UNDERFLOW";
        case GL_STACK_OVERFLOW: return "GL_STACK_OVERFLOW";
        default: return "unknown GL error";
    }
}

} // namespace

void shimera::clearGLErrors() {
    while (glGetError() != GL_NO_ERROR) {}
}

bool shimera::logGLCall(const char* function, const char* file, const int line) {
    const GLenum error = glGetError();
    if (error == GL_NO_ERROR)
        return true;
    detail::logLine(LogLevel::Error, "OpenGL",
                    std::string(glErrorName(error)) + " (" + std::to_string(error)
                        + "): " + function + " at " + file + ":" + std::to_string(line));
    return false;
}
