// SPDX-License-Identifier: GPL-3.0-only
//
// Shimera: a simple way to add visual effects without any GPU knowledge
// Copyright (C) 2025-2026 The Shimera Authors
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3 of the License.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

// Volumetric light shafts: sunlight scattered by the air between the camera and the scene, cut
// by the scene's shadows. Needs the scene depth and a shadow map drawn by the user from the light.

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "ShaderEffect.inl"
#include "scene/Camera.hpp"
#include "uniform/Mat4.hpp"
#include "uniform/Vec3.inl"

namespace shimera {

/* Post-process effect, 3D hosts only. Each frame: withCamera() and withShadowMap(), then render
 * the pipeline with the scene depth. Shaders in res/shader/multi_layered/god_rays/. */
class GodRays final : public ShaderEffect<GodRays> {
    public:
        // Replaces the image with one input or intermediate result, to check them separately.
        enum class DebugMode : std::uint8_t {
            Off = 0,
            ShadowMap = 1,
            InScatter = 2,
            Transmittance = 3,
            LightSpace = 4,
        };

        // How the host encodes its depth textures. The defaults are OpenGL's.
        struct DepthConvention {
                // The NDC depth range: [-1, 1] for OpenGL, [0, 1] for Vulkan, Metal and Direct3D.
                enum class Range : std::uint8_t { NegOneToOne, ZeroToOne };
                Range range = Range::NegOneToOne;
                bool reversed = false;
                bool flipY = false;
        };

        // Cost against quality of the march and of its blur, see withQuality().
        struct Quality {
                float stepSize = 0.5f;
                int minSteps = 8;
                int maxSteps = 96;
                bool jitter = true;
                float resolutionScale = 0.5f;
                bool blur = true;
                int blurRadius = 4;
        };

        GodRays();

        void render(const GLTexture& input) override;
        void render(const GLTexture& input, GLFramebuffer& target) override;
        void updateUniforms() override;
        void resize(int width, int height) override;

        [[nodiscard]] std::string getName() const override { return "GodRays"; }
        [[nodiscard]] bool needsDepth() const override { return true; }

        /* Inputs, every frame. The shadow map is the scene's depth drawn from the light with an
         * orthographic camera, not copied: it must outlive the next render. The light direction is
         * the light camera's viewing direction. The depth convention applies to both textures. */
        GodRays& withCamera(const Camera& camera);
        GodRays& withShadowMap(const GLTexture& depth, const Camera& lightCamera);
        GodRays& withDepthConvention(DepthConvention convention);

        /* Light and medium, in world units. Density is the extinction per unit, anisotropy the
         * Henyey-Greenstein g in (-1, 1), extinction (0..1) how much the medium dims the scene
         * behind it: 1 is physical, 0 only adds the shafts. */
        GodRays& withLightColor(Vec3<float> color);
        // Scales the shafts only, not the scene's dimming.
        GodRays& withIntensity(float intensity);
        GodRays& withDensity(float density);
        GodRays& withScatteringColor(Vec3<float> color);
        GodRays& withAnisotropy(float anisotropy);
        GodRays& withExtinction(float extinction);
        // Light reaching the medium from every direction, lifts the shadowed air.
        GodRays& withAmbient(Vec3<float> ambient);
        GodRays& withMaxDistance(float distance);
        // Moves the shadow test towards the light, raise it if lit surfaces show stripes.
        GodRays& withShadowBias(float bias);

        /* Same color contract as AtmosphericScattering. Output follows the pipeline unless forced;
         * display output applies the exposure, the ACES curve and the 2.2 encode. */
        GodRays& withSceneLinear(bool linear);
        GodRays& withOutputHdr(std::optional<bool> hdr);
        GodRays& withExposure(float exposure);

        /* One sample every stepSize world units within [minSteps, maxSteps], always maxSteps when
         * stepSize is 0. resolutionScale is clamped to [0.1, 1] and blurRadius to [1, 16]. */
        GodRays& withQuality(Quality quality);
        // LightSpace shows surfaces outside the shadow map in blue, in shadow in red, lit in
        // yellow.
        GodRays& withDebugMode(DebugMode mode);

        // Values as set: clamping only happens when they are uploaded.
        [[nodiscard]] bool hasShadowMap() const { return m_shadowMap != nullptr; }
        [[nodiscard]] const Camera& getCamera() const { return m_camera; }
        [[nodiscard]] const Camera& getLightCamera() const { return m_lightCamera; }
        [[nodiscard]] DepthConvention getDepthConvention() const { return m_depthConvention; }
        // Unit world direction towards the light, from the light camera's view matrix.
        [[nodiscard]] Vec3<float> getLightDirection() const;
        [[nodiscard]] Vec3<float> getLightColor() const { return m_lightColor; }
        [[nodiscard]] float getIntensity() const { return m_intensity; }
        [[nodiscard]] float getDensity() const { return m_density; }
        [[nodiscard]] Vec3<float> getScatteringColor() const { return m_scatteringColor; }
        [[nodiscard]] float getAnisotropy() const { return m_anisotropy; }
        [[nodiscard]] float getExtinction() const { return m_extinction; }
        [[nodiscard]] Vec3<float> getAmbient() const { return m_ambient; }
        [[nodiscard]] float getMaxDistance() const { return m_maxDistance; }
        [[nodiscard]] float getShadowBias() const { return m_shadowBias; }
        [[nodiscard]] bool isSceneLinear() const { return m_sceneLinear; }
        [[nodiscard]] std::optional<bool> getOutputHdr() const { return m_outputHdr; }
        [[nodiscard]] float getExposure() const { return m_exposure; }
        [[nodiscard]] Quality getQuality() const { return m_quality; }
        [[nodiscard]] DebugMode getDebugMode() const { return m_debugMode; }

    private:
        // March, blur, resolve. Blending is turned off: the march stores the transmittance in
        // alpha.
        void renderImpl(const GLTexture& input, uint32_t target);
        // The uniforms shared by the march and the resolve.
        void uploadParams(GLPostProcessor& pass) const;
        void fitMarchTarget();
        // Horizontal into the blur target, then vertical back into the march target.
        void blurMarch(const Vec2<float>& marchSize);

        std::unique_ptr<GLFramebuffer> m_marchTarget;
        std::unique_ptr<GLPostProcessor> m_marchPass;
        std::unique_ptr<GLFramebuffer> m_blurTarget;
        std::unique_ptr<GLPostProcessor> m_blurPass;

        Camera m_camera = Camera::fromMatrices(Mat4::identity(), Mat4::identity(), Vec3(0.0f));
        Camera m_lightCamera = Camera::fromMatrices(Mat4::identity(), Mat4::identity(), Vec3(0.0f));
        const GLTexture* m_shadowMap = nullptr;
        DepthConvention m_depthConvention{};

        Vec3<float> m_lightColor{1.0f};
        float m_intensity = 1.0f;
        float m_density = 0.01f;
        Vec3<float> m_scatteringColor{1.0f};
        float m_anisotropy = 0.6f;
        float m_extinction = 1.0f;
        Vec3<float> m_ambient{0.0f};
        float m_maxDistance = 100.0f;
        float m_shadowBias = 0.002f;
        bool m_sceneLinear = false;
        std::optional<bool> m_outputHdr;
        float m_exposure = 1.0f;
        Quality m_quality{};
        DebugMode m_debugMode = DebugMode::Off;
};

} // namespace shimera
