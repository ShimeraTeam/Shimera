#include <gtest/gtest.h>

#include "uniform/Vec3.inl"

using namespace shimera;

namespace {

TEST(Vec3, StoresItsComponents) {
    constexpr Vec3<float> v(1.0f, 2.0f, 3.0f);
    EXPECT_EQ(v.x, 1.0f);
    EXPECT_EQ(v.y, 2.0f);
    EXPECT_EQ(v.z, 3.0f);
}

TEST(Vec3, FillsEveryComponent_WhenBuiltFromOneValue) {
    constexpr Vec3<float> v(4.0f);
    EXPECT_EQ(v.x, 4.0f);
    EXPECT_EQ(v.y, 4.0f);
    EXPECT_EQ(v.z, 4.0f);
}

TEST(Vec3, IsEqual_WhenEveryComponentMatches) {
    EXPECT_TRUE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(1.0f, 2.0f, 3.0f));
}

TEST(Vec3, IsNotEqual_WhenAnyComponentDiffers) {
    EXPECT_FALSE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(9.0f, 2.0f, 3.0f));
    EXPECT_FALSE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(1.0f, 9.0f, 3.0f));
    EXPECT_FALSE(Vec3<float>(1.0f, 2.0f, 3.0f) == Vec3<float>(1.0f, 2.0f, 9.0f));
}

} // namespace
