#include <stdexcept>

#include "ContextTest.hpp"

using namespace shimera;

namespace {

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

} // namespace
