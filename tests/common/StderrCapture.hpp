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

} // namespace shimera::test
