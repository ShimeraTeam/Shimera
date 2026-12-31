#include <gtest/gtest.h>

#include "uniform/Vec4.inl"

using namespace shimera;

namespace {

TEST(Vec4, StoresItsComponents) {
    constexpr Vec4<float> v(1.0f, 2.0f, 3.0f, 4.0f);
    EXPECT_EQ(v.x, 1.0f);
    EXPECT_EQ(v.y, 2.0f);
    EXPECT_EQ(v.z, 3.0f);
    EXPECT_EQ(v.w, 4.0f);
}

TEST(Vec4, IsEqual_WhenEveryComponentMatches) {
    EXPECT_TRUE(Vec4<float>(1.0f, 2.0f, 3.0f, 4.0f) == Vec4<float>(1.0f, 2.0f, 3.0f, 4.0f));
}

TEST(Vec4, IsNotEqual_WhenAnyComponentDiffers) {
    const Vec4<float> v(1.0f, 2.0f, 3.0f, 4.0f);
    EXPECT_FALSE(v == Vec4<float>(9.0f, 2.0f, 3.0f, 4.0f));
    EXPECT_FALSE(v == Vec4<float>(1.0f, 9.0f, 3.0f, 4.0f));
    EXPECT_FALSE(v == Vec4<float>(1.0f, 2.0f, 9.0f, 4.0f));
    EXPECT_FALSE(v == Vec4<float>(1.0f, 2.0f, 3.0f, 9.0f));
}

} // namespace
