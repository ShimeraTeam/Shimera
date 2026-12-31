#include <string>

#include "ContextTest.hpp"

using namespace shimera;

namespace {

TEST(Context, CreateWithoutContext) {
    EXPECT_THROW(Context::create(), InitError);
}

TEST(Context, WithoutContextErrorNamesTheFix) {
    try {
        Context::create();
        FAIL() << "Context::create() should have thrown";
    } catch (const InitError& error) {
        EXPECT_NE(std::string(error.what()).find("must be called after"), std::string::npos);
    }
}

TEST_F(ContextTest, CreateContext) {
    EXPECT_NO_THROW(Context::create());
}

TEST_F(ContextTest, RendererInfo) {
    EXPECT_EQ(Context::getRendererInfo().rfind("OpenGL ", 0), 0);
}

} // namespace
