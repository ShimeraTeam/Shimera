#pragma once

#include <cstddef>
#include <string>

#include <gtest/gtest.h>

#include "shimera.hpp"

namespace shimera::test {

template<typename... Ts>
struct TypeList {
        using Types = ::testing::Types<Ts...>;
        static constexpr std::size_t size = sizeof...(Ts);
};

template<typename TEffect>
struct EffectParameters;

template<>
struct EffectParameters<AtmosphericScattering> {
        static constexpr const char* kName = "AtmosphericScattering";

        static Camera cameraAt(const float altitude, const int width, const int height) {
            return Camera::perspective(Vec3(0.0f, 100.0f + altitude, 0.0f),
                                       Vec3(0.0f, 0.0f, -200.0f), Vec3(0.0f, 1.0f, 0.0f), 60.0f,
                                       static_cast<float>(width) / static_cast<float>(height), 0.1f,
                                       1000.0f);
        }

        static void minimum(AtmosphericScattering& fx, const int width, const int height) {
            fx.withPlanet(Vec3(0.0), 100.0, 3.0)
                .withCamera(cameraAt(0.1f, width, height))
                .withSunAngles(-90.0f, 0.0f)
                .withSunIlluminance(Vec3(0.0f))
                .withSunDisk(0.01f, 0.0f, 0.0f)
                .withAerialDistanceScale(0.0f)
                .withExposure(0.0f)
                .withQuality({.transmittanceSteps = 1,
                              .multiScatterDirections = 1,
                              .multiScatterSteps = 1,
                              .skyViewSamples = 1,
                              .aerialSamples = 1,
                              .spaceSamples = 1,
                              .referenceSamples = 1,
                              .jitter = false});
            fx.profile().densityScale = 0.0f;
            fx.profile().multiScatteringFactor = 0.0f;
        }

        static void maximum(AtmosphericScattering& fx, const int width, const int height) {
            fx.withPlanet(Vec3(0.0), 100.0, 10.0)
                .withCamera(cameraAt(200.0f, width, height))
                .withSunAngles(90.0f, 360.0f)
                .withSunIlluminance(Vec3(20.0f))
                .withSunDisk(10.0f, 10.0f, 1.0f)
                .withAerialDistanceScale(100.0f)
                .withExposure(10.0f)
                .withQuality({.transmittanceSteps = 80,
                              .multiScatterDirections = 128,
                              .multiScatterSteps = 40,
                              .skyViewSamples = 60,
                              .aerialSamples = 32,
                              .spaceSamples = 48,
                              .referenceSamples = 256,
                              .jitter = true});
            fx.profile().densityScale = 5.0f;
            fx.profile().hazeAmount = 10.0f;
            fx.profile().heightScale = 3.0f;
        }
};

template<>
struct EffectParameters<Bloom> {
        static constexpr const char* kName = "Bloom";
        static void minimum(Bloom& fx, int /*width*/, int /*height*/) {
            fx.withThreshold(0.0f)
                .withKnee(0.0f)
                .withIntensity(0.0f)
                .withBlurSigma(1.0f)
                .withBlurSamples(5);
        }
        static void maximum(Bloom& fx, int /*width*/, int /*height*/) {
            fx.withThreshold(1.0f)
                .withKnee(0.5f)
                .withIntensity(3.0f)
                .withBlurSigma(30.0f)
                .withBlurSamples(90);
        }
};

template<>
struct EffectParameters<Brightness> {
        static constexpr const char* kName = "Brightness";
        static void minimum(Brightness& fx, int /*width*/, int /*height*/) {
            fx.withStrength(-1.0f);
        }
        static void maximum(Brightness& fx, int /*width*/, int /*height*/) {
            fx.withStrength(1.0f);
        }
};

template<>
struct EffectParameters<ChromaticAberration> {
        static constexpr const char* kName = "ChromaticAberration";
        static void minimum(ChromaticAberration& fx, int /*width*/, int /*height*/) {
            fx.withStrength(0.0f).withRadius(false).withContrast(0.5f).withSamples(1);
        }
        static void maximum(ChromaticAberration& fx, int /*width*/, int /*height*/) {
            fx.withStrength(1.0f).withRadius(true).withContrast(3.0f).withSamples(64);
        }
};

template<>
struct EffectParameters<ColorTint> {
        static constexpr const char* kName = "ColorTint";
        static void minimum(ColorTint& fx, int /*width*/, int /*height*/) {
            fx.withTint(Vec3(0.0f, 0.0f, 0.0f));
        }
        static void maximum(ColorTint& fx, int /*width*/, int /*height*/) {
            fx.withTint(Vec3(1.0f, 1.0f, 1.0f));
        }
};

template<>
struct EffectParameters<Contrast> {
        static constexpr const char* kName = "Contrast";
        static void minimum(Contrast& fx, int /*width*/, int /*height*/) {
            fx.withContrastFactor(0.0f);
        }
        static void maximum(Contrast& fx, int /*width*/, int /*height*/) {
            fx.withContrastFactor(2.0f);
        }
};

template<>
struct EffectParameters<Distortion> {
        static constexpr const char* kName = "Distortion";
        static void minimum(Distortion& fx, int /*width*/, int /*height*/) {
            fx.withTime(0.0f).withNoiseScale(0.1f).withDistortionStrength(0.0f).withTimeScale(
                0.01f);
        }
        static void maximum(Distortion& fx, int /*width*/, int /*height*/) {
            fx.withTime(3600.0f).withNoiseScale(10.0f).withDistortionStrength(0.5f).withTimeScale(
                1.0f);
        }
};

template<>
struct EffectParameters<GaussianBlur> {
        static constexpr const char* kName = "GaussianBlur";
        static void minimum(GaussianBlur& fx, const int width, const int height) {
            fx.withSigma(0.5f).withSamples(3).withResolution(
                Vec2(static_cast<float>(width), static_cast<float>(height)));
        }
        static void maximum(GaussianBlur& fx, const int width, const int height) {
            fx.withSigma(30.0f).withSamples(60).withResolution(
                Vec2(static_cast<float>(width), static_cast<float>(height)));
        }
};

template<>
struct EffectParameters<GodRays> {
        static constexpr const char* kName = "GodRays";
        static void minimum(GodRays& fx, int /*width*/, int /*height*/) {
            fx.withLightColor(Vec3(0.0f))
                .withIntensity(0.0f)
                .withDensity(0.0f)
                .withScatteringColor(Vec3(0.0f))
                .withAnisotropy(-1.0f)
                .withExtinction(0.0f)
                .withAmbient(Vec3(0.0f))
                .withMaxDistance(0.0f)
                .withShadowBias(0.0f)
                .withExposure(0.0f)
                .withQuality({.stepSize = 0.0f,
                              .minSteps = 1,
                              .maxSteps = 1,
                              .jitter = false,
                              .resolutionScale = 0.1f,
                              .blur = false,
                              .blurRadius = 1});
        }
        static void maximum(GodRays& fx, int /*width*/, int /*height*/) {
            fx.withLightColor(Vec3(20.0f))
                .withIntensity(10.0f)
                .withDensity(1.0f)
                .withScatteringColor(Vec3(1.0f))
                .withAnisotropy(1.0f)
                .withExtinction(1.0f)
                .withAmbient(Vec3(1.0f))
                .withMaxDistance(1000.0f)
                .withShadowBias(0.1f)
                .withExposure(10.0f)
                .withQuality({.stepSize = 0.1f,
                              .minSteps = 192,
                              .maxSteps = 192,
                              .jitter = true,
                              .resolutionScale = 1.0f,
                              .blur = true,
                              .blurRadius = 16});
        }
};

template<>
struct EffectParameters<Pixelisation> {
        static constexpr const char* kName = "Pixelisation";
        static void minimum(Pixelisation& fx, const int width, const int height) {
            fx.withPixelSizeX(1.0f)
                .withPixelSizeY(1.0f)
                .withOffset(Vec2(0.0f, 0.0f))
                .withResolution(Vec2(static_cast<float>(width), static_cast<float>(height)));
        }
        static void maximum(Pixelisation& fx, const int width, const int height) {
            fx.withPixelSizeX(static_cast<float>(width))
                .withPixelSizeY(static_cast<float>(height))
                .withOffset(Vec2(1.0f, 1.0f))
                .withResolution(Vec2(static_cast<float>(width), static_cast<float>(height)));
        }
};

template<>
struct EffectParameters<Saturation> {
        static constexpr const char* kName = "Saturation";
        static void minimum(Saturation& fx, int /*width*/, int /*height*/) {
            fx.withSaturationFactor(0.0f);
        }
        static void maximum(Saturation& fx, int /*width*/, int /*height*/) {
            fx.withSaturationFactor(2.0f);
        }
};

template<>
struct EffectParameters<Tonemap> {
        static constexpr const char* kName = "Tonemap";
        static void minimum(Tonemap& fx, int /*width*/, int /*height*/) {
            fx.withExposure(0.0f).withOperator(Tonemap::Operator::None).withGammaEncode(false);
        }
        static void maximum(Tonemap& fx, int /*width*/, int /*height*/) {
            fx.withExposure(10.0f).withOperator(Tonemap::Operator::Aces).withGammaEncode(true);
        }
};

template<>
struct EffectParameters<Vignette> {
        static constexpr const char* kName = "Vignette";
        static void minimum(Vignette& fx, int /*width*/, int /*height*/) {
            fx.withStrength(0.0f)
                .withRadius(0.0f)
                .withGap(0.0f)
                .withColor(Vec4(0.0f, 0.0f, 0.0f, 0.0f))
                .withRounded(false);
        }
        static void maximum(Vignette& fx, int /*width*/, int /*height*/) {
            fx.withStrength(1.0f)
                .withRadius(1.0f)
                .withGap(1.0f)
                .withColor(Vec4(1.0f, 1.0f, 1.0f, 1.0f))
                .withRounded(true);
        }
};

template<typename TEffect>
void giveInputs(TEffect& /*fx*/, const GLTexture& /*shadowMap*/) {}

inline void giveInputs(GodRays& fx, const GLTexture& shadowMap) {
    Mat4 projection = Mat4::identity();
    projection.m[0] = projection.m[5] = 0.02f;
    projection.m[10] = -0.02f;
    fx.withShadowMap(shadowMap, Camera::fromMatrices(Mat4::identity(), projection, Vec3(0.0f)));
}

struct EffectNames {
        template<typename TEffect>
        // GoogleTest looks this name up, so it cannot follow the project's camelCase.
        // NOLINTNEXTLINE(readability-identifier-naming)
        static std::string GetName(int /*index*/) {
            return EffectParameters<TEffect>::kName;
        }
};

} // namespace shimera::test
