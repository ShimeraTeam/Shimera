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

// GodRays: a ray march at reduced resolution, an optional depth-aware blur, then a resolve
// over the scene.

#include "GodRays.hpp"

#include <GL/glew.h>
#include "GL/GLError.hpp"
#include "GL/GLStateGuard.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "Resources.inl"

using shimera::GodRays;
using shimera::Vec3;
using shimera::Vec4;

namespace {

constexpr int kUnitDepth = 1;
constexpr int kUnitMarch = 2;
constexpr int kUnitShadowMap = 3;

Vec4<float> xyz0(const Vec3<float>& v) {
    return {v.x, v.y, v.z, 0.0f};
}

std::string member(const std::string& base, const std::string& name) {
    return base + "." + name;
}

} // namespace

GodRays::GodRays() {
    m_processor = std::make_unique<GLPostProcessor>(generatedShader("postprocess.vert"),
                                                    generatedShader("god_rays/resolve.frag"));
    m_marchPass = std::make_unique<GLPostProcessor>(generatedShader("postprocess.vert"),
                                                    generatedShader("god_rays/march.frag"));
    m_blurPass = std::make_unique<GLPostProcessor>(generatedShader("postprocess.vert"),
                                                   generatedShader("god_rays/blur.frag"));
}

void GodRays::resize(const int width, const int height) {
    Effect::resize(width, height);
    fitMarchTarget();
}

// Creates both targets on first use, then resizes them only when the size changed.
void GodRays::fitMarchTarget() {
    const float scale = std::clamp(m_quality.resolutionScale, 0.1f, 1.0f);
    const int width = std::max(1, static_cast<int>(std::lround(m_resolution.x * scale)));
    const int height = std::max(1, static_cast<int>(std::lround(m_resolution.y * scale)));
    for (std::unique_ptr<GLFramebuffer>* fbo : {&m_marchTarget, &m_blurTarget}) {
        if (!*fbo)
            *fbo = std::make_unique<GLFramebuffer>(width, height, GLFramebuffer::Depth::None,
                                                   GLTexture::Format::ColorHDR);
        else if ((*fbo)->width() != width || (*fbo)->height() != height)
            (*fbo)->resize(width, height);
    }
}

// The blur reads the scene depth to stop at edges. March -> blur target (H) -> march (V).
void GodRays::blurMarch(const Vec2<float>& marchSize) {
    const std::string v = "u_view";
    m_blurPass->trySetUniform(member(v, "u_vp_invProjection"), m_camera.projection.inverse());
    m_blurPass->trySetUniform(
        member(v, "u_vp_depth"),
        Vec4(m_depthConvention.range == DepthConvention::Range::NegOneToOne ? 0 : 1,
             m_depthConvention.reversed ? 1 : 0, m_depthConvention.flipY ? 1 : 0, 0));
    m_blurPass->setUniform("u_marchResolution", marchSize);
    m_blurPass->setUniform("u_screenResolution", m_resolution);
    m_blurPass->setUniform("u_blurRadius", std::clamp(m_quality.blurRadius, 1, 16));

    m_blurPass->setUniform("u_blurAxis", Vec2<float>(1.0f, 0.0f));
    m_blurPass->addInputTexture("u_depthTexture", *m_depth, kUnitDepth);
    m_blurTarget->bind();
    m_blurPass->render(m_marchTarget->color());

    m_blurPass->setUniform("u_blurAxis", Vec2<float>(0.0f, 1.0f));
    m_blurPass->addInputTexture("u_depthTexture", *m_depth, kUnitDepth);
    m_marchTarget->bind();
    m_blurPass->render(m_blurTarget->color());
}

void GodRays::render(const GLTexture& input) {
    if (!m_enabled)
        return;
    renderImpl(input, currentDrawFramebuffer());
}

void GodRays::render(const GLTexture& input, GLFramebuffer& target) {
    if (!m_enabled)
        return;
    renderImpl(input, target.handle());
}

Vec3<float> GodRays::getLightDirection() const {
    const auto& m = m_lightCamera.view.m;
    const Vec3<float> toLight{m[2], m[6], m[10]};
    const float len =
        std::sqrt((toLight.x * toLight.x) + (toLight.y * toLight.y) + (toLight.z * toLight.z));
    if (len < 1e-8f)
        return {0.0f, 1.0f, 0.0f};
    return {toLight.x / len, toLight.y / len, toLight.z / len};
}

void GodRays::uploadParams(GLPostProcessor& pass) const {
    const std::string p = "u_gr";
    pass.trySetUniform(member(p, "u_gp_lightColor"), xyz0(m_lightColor));
    pass.trySetUniform(member(p, "u_gp_toLight"), xyz0(getLightDirection()));
    pass.trySetUniform(member(p, "u_gp_medium"),
                       Vec4(m_scatteringColor.x, m_scatteringColor.y, m_scatteringColor.z,
                            std::max(m_density, 0.0f)));
    pass.trySetUniform(member(p, "u_gp_ambient"), xyz0(m_ambient));
    pass.trySetUniform(member(p, "u_gp_march"), Vec4(std::max(m_maxDistance, 0.0f), m_shadowBias,
                                                     std::clamp(m_anisotropy, -0.999f, 0.999f),
                                                     std::max(m_quality.stepSize, 0.0f)));
    pass.trySetUniform(member(p, "u_gp_composite"),
                       Vec4(m_intensity, std::clamp(m_extinction, 0.0f, 1.0f), 0.0f, 0.0f));
    const int maxSteps = std::max(m_quality.maxSteps, 1);
    pass.trySetUniform(member(p, "u_gp_steps"), Vec4(std::clamp(m_quality.minSteps, 1, maxSteps),
                                                     maxSteps, m_quality.jitter ? 1 : 0, 0));

    const std::string v = "u_view";
    pass.trySetUniform(member(v, "u_vp_invProjection"), m_camera.projection.inverse());
    pass.trySetUniform(member(v, "u_vp_invView"), m_camera.view.inverse());
    pass.trySetUniform(member(v, "u_vp_lightViewProjection"),
                       m_lightCamera.projection * m_lightCamera.view);
    pass.trySetUniform(member(v, "u_vp_depth"),
                       Vec4(m_depthConvention.range == DepthConvention::Range::NegOneToOne ? 0 : 1,
                            m_depthConvention.reversed ? 1 : 0, m_depthConvention.flipY ? 1 : 0,
                            0));
}

void GodRays::updateUniforms() {
    uploadParams(*m_processor);
    m_processor->setUniform("u_sceneIsLinear", m_sceneLinear ? 1 : 0);
    m_processor->setUniform("u_outputHdr", m_outputHdr.value_or(isPipelineHdr()) ? 1 : 0);
    m_processor->setUniform("u_exposure", m_exposure);
    m_processor->setUniform("u_debugMode", static_cast<int>(m_debugMode));
}

void GodRays::renderImpl(const GLTexture& input, const uint32_t target) {
    if (m_depth == nullptr)
        throw std::runtime_error("shimera: effect 'GodRays' needs the scene depth. "
                                 "Pass it: pipeline.render(colour, &depth)");
    if (m_shadowMap == nullptr)
        throw std::runtime_error(
            "shimera: effect 'GodRays' needs a shadow map, the scene's depth "
            "drawn from the light. Pass it: godRays.withShadowMap(depth, lightCamera)");

    const GLStateGuard guard;
    GLC(glDisable(GL_BLEND));

    fitMarchTarget();
    const Vec2<float> marchSize(static_cast<float>(m_marchTarget->width()),
                                static_cast<float>(m_marchTarget->height()));

    GLC(glViewport(0, 0, m_marchTarget->width(), m_marchTarget->height()));
    uploadParams(*m_marchPass);
    m_marchPass->setUniform("u_resolution", marchSize);
    m_marchPass->setUniform("u_screenResolution", m_resolution);
    m_marchPass->addInputTexture("u_depthTexture", *m_depth, kUnitDepth);
    m_marchPass->addInputTexture("u_shadowMap", *m_shadowMap, kUnitShadowMap);
    m_marchTarget->bind();
    m_marchPass->render(input);
    if (m_quality.blur)
        blurMarch(marchSize);

    GLC(glViewport(0, 0, static_cast<int>(m_resolution.x), static_cast<int>(m_resolution.y)));
    bindFramebuffer(target);
    updateUniforms();
    m_processor->setUniform("u_marchResolution", marchSize);
    m_processor->setUniform("u_screenResolution", m_resolution);
    m_processor->addInputTexture("u_depthTexture", *m_depth, kUnitDepth);
    m_processor->addInputTexture("u_marchTexture", m_marchTarget->color(), kUnitMarch);
    m_processor->addInputTexture("u_shadowMap", *m_shadowMap, kUnitShadowMap);
    m_processor->render(input);
}

GodRays& GodRays::withCamera(const Camera& camera) {
    m_camera = camera;
    return *this;
}

GodRays& GodRays::withShadowMap(const GLTexture& depth, const Camera& lightCamera) {
    m_shadowMap = &depth;
    m_lightCamera = lightCamera;
    return *this;
}

GodRays& GodRays::withDepthConvention(const DepthConvention convention) {
    m_depthConvention = convention;
    return *this;
}

GodRays& GodRays::withLightColor(const Vec3<float> color) {
    m_lightColor = color;
    return *this;
}

GodRays& GodRays::withIntensity(const float intensity) {
    m_intensity = intensity;
    return *this;
}

GodRays& GodRays::withDensity(const float density) {
    m_density = density;
    return *this;
}

GodRays& GodRays::withScatteringColor(const Vec3<float> color) {
    m_scatteringColor = color;
    return *this;
}

GodRays& GodRays::withAnisotropy(const float anisotropy) {
    m_anisotropy = anisotropy;
    return *this;
}

GodRays& GodRays::withExtinction(const float extinction) {
    m_extinction = extinction;
    return *this;
}

GodRays& GodRays::withAmbient(const Vec3<float> ambient) {
    m_ambient = ambient;
    return *this;
}

GodRays& GodRays::withMaxDistance(const float distance) {
    m_maxDistance = distance;
    return *this;
}

GodRays& GodRays::withShadowBias(const float bias) {
    m_shadowBias = bias;
    return *this;
}

GodRays& GodRays::withSceneLinear(const bool linear) {
    m_sceneLinear = linear;
    return *this;
}

GodRays& GodRays::withOutputHdr(const std::optional<bool> hdr) {
    m_outputHdr = hdr;
    return *this;
}

GodRays& GodRays::withExposure(const float exposure) {
    m_exposure = exposure;
    return *this;
}

GodRays& GodRays::withQuality(const Quality quality) {
    m_quality = quality;
    return *this;
}

GodRays& GodRays::withDebugMode(const DebugMode mode) {
    m_debugMode = mode;
    return *this;
}
