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

// Resolve pass: brings the march to full resolution and puts it over the scene,
// scene * lerp(1, transmittance, extinction) + intensity * inScatter, in linear light.
#include "postprocess.slang"

import params;
import platform;
import scattering;

uniform Sampler2D u_screenTexture;
uniform Sampler2D u_depthTexture;
uniform Sampler2D u_marchTexture;
uniform Sampler2D u_shadowMap;

uniform GodRaysParams u_gr;
uniform ViewParams u_view;
uniform int u_sceneIsLinear;
uniform int u_debugMode;
uniform int u_outputHdr;
uniform float u_exposure;
uniform float2 u_marchResolution;
uniform float2 u_screenResolution;

static const float kDepthSharpness = 25.0;

// The scene in linear light: decoded with a 2.2 gamma unless it is already linear.
float3 decodeScene(float3 c) {
    return u_sceneIsLinear != 0 ? c : pow(max(c, 0.0), 2.2);
}

// Blends the 4 nearest march texels, weighted bilinearly and by depth, so light does not leak
// across silhouettes.
float4 upsampleMarch(float2 uv) {
    const float centerDepth = linearViewDepth(u_view, uv, u_depthTexture.SampleLevel(uv, 0.0).r);

    const float2 texel = uv * u_marchResolution - 0.5;
    const float2 base = floor(texel);
    const float2 f = texel - base;
    const int2 lastTexel = int2(u_marchResolution) - 1;

    float4 sum = float4(0.0);
    float weightSum = 0.0;
    float4 closest = float4(0.0, 0.0, 0.0, 1.0);
    float closestDiff = 1e30;
    for (int i = 0; i < 4; ++i) {
        const float2 corner = float2(float(i & 1), float(i >> 1));
        const int2 index = clamp(int2(base + corner), int2(0), lastTexel);
        const float2 pixelUv = marchTexelUv(index, u_marchResolution, u_screenResolution);
        const float depth = linearViewDepth(u_view, pixelUv, u_depthTexture.SampleLevel(pixelUv, 0.0).r);
        const float diff = abs(depth - centerDepth) / max(centerDepth, 1e-4);
        const float4 value = u_marchTexture.SampleLevel((float2(index) + 0.5) / u_marchResolution, 0.0);

        const float bilinear = lerp(1.0 - f.x, f.x, corner.x) * lerp(1.0 - f.y, f.y, corner.y);
        const float weight = bilinear * exp(-diff * kDepthSharpness);
        sum += value * weight;
        weightSum += weight;
        if (diff < closestDiff) {
            closestDiff = diff;
            closest = value;
        }
    }
    return weightSum > 1e-5 ? sum / weightSum : closest;
}

// Same curve as the Tonemap effect. (Narkowicz 2016)
float3 acesFilmic(float3 x) {
    return saturate((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14));
}

// HDR output as is, display output with exposure, ACES and the 2.2 encode.
float4 finish(float3 linearColor, float alpha) {
    if (u_outputHdr != 0)
        return float4(linearColor, alpha);
    return float4(pow(acesFilmic(linearColor * u_exposure), 1.0 / 2.2), alpha);
}

// Surfaces outside the shadow map in blue, in shadow in red, lit in yellow.
float4 lightSpaceView(float2 uv, float3 sceneLinear) {
    const float raw = u_depthTexture.SampleLevel(uv, 0.0).r;
    const DepthConvention conv = depthConvention(u_view);
    if (isFarPlane(raw, conv))
        return float4(sceneLinear * 0.25, 1.0);

    const float3 world = worldPositionFromDepth(u_view, uv, raw);
    const float3 mapped = projectToDepthMap(world, u_view.u_vp_lightViewProjection, conv);

    float3 tint = float3(0.1, 0.25, 0.9);
    if (insideDepthMap(mapped))
        tint = lightVisibility(u_shadowMap, u_gr, u_view, world) > 0.5 ? float3(1.0, 0.85, 0.2)
                                                                       : float3(0.8, 0.1, 0.1);
    return float4(sceneLinear * 0.35 + tint * 0.65, 1.0);
}

// Debug views return early, otherwise composites the march over the scene.
[shader("fragment")]
float4 fragMain(VertexOutput input) : SV_Target {
    const float2 uv = input.texCoords;
    const float4 scene = u_screenTexture.Sample(uv);
    const float3 sceneLinear = decodeScene(scene.rgb);

    if (u_debugMode == 1)
        return float4(u_shadowMap.SampleLevel(uv, 0.0).rrr, 1.0);
    if (u_debugMode == 4)
        return lightSpaceView(uv, sceneLinear);

    const float4 march = upsampleMarch(uv);
    const float3 inScatter = march.rgb * u_gr.u_gp_composite.x;
    const float transmittance = march.a;

    if (u_debugMode == 2)
        return float4(inScatter, 1.0);
    if (u_debugMode == 3)
        return float4(transmittance.xxx, 1.0);

    const float3 color = sceneLinear * lerp(1.0, transmittance, saturate(u_gr.u_gp_composite.y)) + inScatter;
    return finish(color, scene.a);
}
