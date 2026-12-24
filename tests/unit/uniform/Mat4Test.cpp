#include <gtest/gtest.h>

#include "uniform/Mat4.hpp"

using namespace shimera;

namespace {

Mat4 sequence() {
    Mat4 matrix{};
    for (int i = 0; i < 16; ++i)
        matrix.m[i] = static_cast<float>(i);
    return matrix;
}

TEST(Mat4, IsEqual_WhenEveryValueMatches) {
    EXPECT_TRUE(sequence() == sequence());
}

TEST(Mat4, IsNotEqual_WhenAnyValueDiffers) {
    for (int i = 0; i < 16; ++i) {
        Mat4 other = sequence();
        other.m[i] += 0.5f;
        EXPECT_FALSE(sequence() == other) << "difference at index " << i;
    }
}

TEST(Mat4, IsZero_WhenValueInitialized) {
    const Mat4 matrix{};
    for (const float value : matrix.m)
        EXPECT_EQ(value, 0.0f);
}

} // namespace
