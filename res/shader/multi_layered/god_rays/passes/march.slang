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

// March pass: the light scattered along each camera ray, up to the geometry or the max distance.
// Writes the in-scattered light in rgb and the transmittance in alpha.
#include "postprocess.slang"

import params;
import platform;
import scattering;

uniform Sampler2D u_depthTexture;
uniform Sampler2D u_shadowMap;

uniform GodRaysParams u_gr;
uniform ViewParams u_view;
uniform float2 u_resolution;
uniform float2 u_screenResolution;

// Marches the camera ray of this texel's screen pixel, the samples jittered when enabled.
[shader("fragment")]
float4 fragMain(VertexOutput input) : SV_Target {
    const int2 texel = int2(floor(input.texCoords * u_resolution));
    const float2 uv = marchTexelUv(texel, u_resolution, u_screenResolution);
    const float raw = u_depthTexture.SampleLevel(uv, 0.0).r;
    const DepthConvention conv = depthConvention(u_view);

    const float3 origin = cameraPosition(u_view);
    const float3 dir = worldRayDirection(u_view, uv);

    float rayLength = u_gr.u_gp_march.x;
    if (!isFarPlane(raw, conv))
        rayLength = min(rayLength, length(worldPositionFromDepth(u_view, uv, raw) - origin));

    const float offset = u_gr.u_gp_steps.z != 0 ? interleavedGradientNoise(float2(texel)) : 0.5;
    const MarchResult march = marchView(u_shadowMap, u_gr, u_view, origin, dir, rayLength,
                                        stepCount(u_gr, rayLength), offset);
    return float4(march.inScatter, march.transmittance);
}
