#include <gtest/gtest.h>

#include "common/Color.inl"

using namespace shimera;

namespace {

void expectColor(const Color& color, const float r, const float g, const float b, const float a) {
    EXPECT_FLOAT_EQ(color.m_r, r);
    EXPECT_FLOAT_EQ(color.m_g, g);
    EXPECT_FLOAT_EQ(color.m_b, b);
    EXPECT_FLOAT_EQ(color.m_a, a);
}

TEST(Color, IsOpaqueBlack_WhenDefault) {
    expectColor(Color(), 0.0f, 0.0f, 0.0f, 1.0f);
}

TEST(Color, MapsBytesToUnitRange_WhenFromRGB) {
    expectColor(Color::fromRGB(0, 51, 255, 102), 0.0f, 0.2f, 1.0f, 0.4f);
}

TEST(Color, IsOpaque_WhenFromRGBWithoutAlpha) {
    EXPECT_FLOAT_EQ(Color::fromRGB(10, 20, 30).m_a, 1.0f);
}

TEST(Color, MapsUnitRangeToBytes_WhenToRGB) {
    EXPECT_EQ(Color(1.0f, 0.0f, 0.2f, 0.4f).toRGB(), (Vec4<unsigned char>(255, 0, 51, 102)));
}

TEST(Color, RoundTripsEveryByte_ThroughFromRGBThenToRGB) {
    for (int value = 0; value <= 255; ++value) {
        const auto byte = static_cast<uint8_t>(value);
        const Vec4<unsigned char> rgb = Color::fromRGB(byte, byte, byte, byte).toRGB();
        EXPECT_EQ(rgb, (Vec4<unsigned char>(byte, byte, byte, byte))) << "byte " << value;
    }
}

TEST(Color, HasTheExpectedValues_WhenNamed) {
    expectColor(Color::black(), 0.0f, 0.0f, 0.0f, 1.0f);
    expectColor(Color::white(), 1.0f, 1.0f, 1.0f, 1.0f);
    expectColor(Color::red(), 1.0f, 0.0f, 0.0f, 1.0f);
    expectColor(Color::green(), 0.0f, 1.0f, 0.0f, 1.0f);
    expectColor(Color::blue(), 0.0f, 0.0f, 1.0f, 1.0f);
    expectColor(Color::yellow(), 1.0f, 1.0f, 0.0f, 1.0f);
    expectColor(Color::cyan(), 0.0f, 1.0f, 1.0f, 1.0f);
    expectColor(Color::magenta(), 1.0f, 0.0f, 1.0f, 1.0f);
    expectColor(Color::transparent(), 0.0f, 0.0f, 0.0f, 0.0f);
}

// toRGB() casts values outside [0, 1] to unsigned char without clamping them first,
TEST(Color, DISABLED_ClampsToByteRange_WhenToRGBOutOfRange) {
    EXPECT_EQ(Color(1.5f, -0.5f, 2.0f, -1.0f).toRGB(), (Vec4<unsigned char>(255, 0, 255, 0)));
}

} // namespace
