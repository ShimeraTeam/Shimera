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

// The parameter structs every pass declares as uniforms, filled from C++ by member name, in world
// units. Packing: medium = scattering rgb + density; march = max distance, shadow bias, anisotropy,
// step size; composite = intensity, extinction; steps = min, max, jitter.
module params;

import platform;

public struct GodRaysParams {
    public float4 u_gp_lightColor;
    public float4 u_gp_toLight;
    public float4 u_gp_medium;
    public float4 u_gp_ambient;
    public float4 u_gp_march;
    public float4 u_gp_composite;
    public int4 u_gp_steps;
};

public struct ViewParams {
    public float4x4 u_vp_invProjection;
    public float4x4 u_vp_invView;
    public float4x4 u_vp_lightViewProjection;
    public int4 u_vp_depth;
};

// The depth convention unpacked from the view parameters.
public DepthConvention depthConvention(ViewParams v) {
    DepthConvention c;
    c.range = v.u_vp_depth.x;
    c.reversed = v.u_vp_depth.y;
    c.flipY = v.u_vp_depth.z;
    return c;
}

// World position of the camera, from the inverse view matrix.
public float3 cameraPosition(ViewParams v) {
    return mul(v.u_vp_invView, float4(0.0, 0.0, 0.0, 1.0)).xyz;
}

// World position of the pixel at depth `raw`.
public float3 worldPositionFromDepth(ViewParams v, float2 uv, float raw) {
    const float3 viewPos = viewPositionFromDepth(uv, raw, v.u_vp_invProjection, depthConvention(v));
    return mul(v.u_vp_invView, float4(viewPos, 1.0)).xyz;
}

// The uv of the screen pixel a march texel stands for. The march and the upsample both use it, so
// they read the same depth even where a texel centre falls between two pixels.
public float2 marchTexelUv(int2 texel, float2 marchResolution, float2 screenResolution) {
    const float2 pixel = floor((float2(texel) + 0.5) * screenResolution / marchResolution);
    return (min(pixel, screenResolution - 1.0) + 0.5) / screenResolution;
}

// View-axis distance of the pixel, for depth-aware filters. The sky gets one large value.
public float linearViewDepth(ViewParams v, float2 uv, float raw) {
    if (isFarPlane(raw, depthConvention(v)))
        return 1e6;
    return abs(viewPositionFromDepth(uv, raw, v.u_vp_invProjection, depthConvention(v)).z);
}

// Unit world direction of the camera ray through the pixel at `uv`.
public float3 worldRayDirection(ViewParams v, float2 uv) {
    const float3 viewDir = viewRayDirection(uv, v.u_vp_invProjection, depthConvention(v));
    return normalize(mul(v.u_vp_invView, float4(viewDir, 0.0)).xyz);
}
