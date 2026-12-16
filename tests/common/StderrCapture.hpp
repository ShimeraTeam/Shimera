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

#pragma once

#include <iostream>
#include <sstream>
#include <string>

namespace shimera::test {

/**
 * Redirects std::cerr into a string for its lifetime.
 *
 * The library reports a missing uniform on std::cerr instead of throwing, so this is how a
 * test sees it.
 */
class StderrCapture {
    public:
        StderrCapture() : m_previous(std::cerr.rdbuf(m_buffer.rdbuf())) {}
        ~StderrCapture() { std::cerr.rdbuf(m_previous); }
        StderrCapture(const StderrCapture&) = delete;
        StderrCapture& operator=(const StderrCapture&) = delete;

        [[nodiscard]] std::string text() const { return m_buffer.str(); }

    private:
        std::ostringstream m_buffer;
        std::streambuf* m_previous;
};

constexpr const char* kMissingUniform = "not found in shader";

}
