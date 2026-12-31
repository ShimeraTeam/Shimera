#include <GL/glew.h>

#include <string>

#include "ContextTest.hpp"
#include "GL/GLError.hpp"
#include "LogCapture.hpp"

using shimera::test::LogCapture;

namespace {

class GLErrorTest : public ContextTest {
    protected:
        void SetUp() override { shimera::clearGLErrors(); }
        void TearDown() override { shimera::clearGLErrors(); }
};

TEST_F(GLErrorTest, ReturnsTrueAndStaysQuiet_WhenNoErrorIsQueued) {
    const LogCapture logCapture;
    EXPECT_TRUE(shimera::logGLCall("glFlush()", "file.cpp", 12));
    EXPECT_EQ(logCapture.text(), "");
}

TEST_F(GLErrorTest, LogsErrorNameCallAndPlace_WhenAnErrorIsQueued) {
    const LogCapture logCapture;
    glEnable(0xFFFF); // not a capability: GL_INVALID_ENUM
    EXPECT_FALSE(shimera::logGLCall("glEnable(0xFFFF)", "file.cpp", 12));
    EXPECT_NE(logCapture.text().find(
                  "[error][OpenGL] GL_INVALID_ENUM (1280): glEnable(0xFFFF) at file.cpp:12\n"),
              std::string::npos)
        << logCapture.text();
}

} // namespace
