#pragma once

#include <sstream>
#include <streambuf>
#include <string>

#include "common/Log.hpp"

namespace shimera::test {

/**
 * Redirects shimera::log() into a string for its lifetime.
 *
 * The library reports a missing uniform or an OpenGL error on shimera::log() instead of
 * throwing, so this is how a test sees it.
 */
class LogCapture {
    public:
        LogCapture() : m_previous(shimera::log().rdbuf(m_buffer.rdbuf())) {}
        ~LogCapture() { shimera::log().rdbuf(m_previous); }
        LogCapture(const LogCapture&) = delete;
        LogCapture& operator=(const LogCapture&) = delete;

        [[nodiscard]] std::string text() const { return m_buffer.str(); }

    private:
        std::ostringstream m_buffer;
        std::streambuf* m_previous;
};

constexpr const char* kMissingUniform = "not found in shader";

} // namespace shimera::test
