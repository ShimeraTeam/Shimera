#include <gtest/gtest.h>

#include "uniform/Vec2.inl"

using namespace shimera;

namespace {

TEST(Vec2, StoresItsComponents) {
    constexpr Vec2<float> v(1.0f, 2.0f);
    EXPECT_EQ(v.x, 1.0f);
    EXPECT_EQ(v.y, 2.0f);
}

TEST(Vec2, IsEqual_WhenEveryComponentMatches) {
    EXPECT_TRUE(Vec2<float>(1.0f, 2.0f) == Vec2<float>(1.0f, 2.0f));
}

TEST(Vec2, IsNotEqual_WhenAnyComponentDiffers) {
    EXPECT_FALSE(Vec2<float>(1.0f, 2.0f) == Vec2<float>(9.0f, 2.0f));
    EXPECT_FALSE(Vec2<float>(1.0f, 2.0f) == Vec2<float>(1.0f, 9.0f));
}

} // namespace
