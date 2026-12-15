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

// One axis of the separable depth-aware blur of the march, run horizontal then vertical. Smooths
// the jitter noise without spreading light across depth edges.
#include "postprocess.slang"

import params;
import platform;

uniform Sampler2D u_screenTexture;
uniform Sampler2D u_depthTexture;

uniform ViewParams u_view;
uniform float2 u_marchResolution;
uniform float2 u_screenResolution;
uniform float2 u_blurAxis;
uniform int u_blurRadius;

static const int kMaxBlurRadius = 16;
static const float kDepthSharpness = 25.0;

// Linear depth of the screen pixel a march texel stands for.
float texelDepth(int2 texel) {
    const float2 uv = marchTexelUv(texel, u_marchResolution, u_screenResolution);
    return linearViewDepth(u_view, uv, u_depthTexture.SampleLevel(uv, 0.0).r);
}

// Gaussian weights times a depth weight, so the sky does not smear onto a pillar in front of it.
[shader("fragment")]
float4 fragMain(VertexOutput input) : SV_Target {
    const int2 lastTexel = int2(u_marchResolution) - 1;
    const int2 center = clamp(int2(floor(input.texCoords * u_marchResolution)), int2(0), lastTexel);
    const float centerDepth = texelDepth(center);

    const int radius = clamp(u_blurRadius, 1, kMaxBlurRadius);
    const float sigma = 0.5 * float(radius);
    const float invTwoSigma2 = 1.0 / (2.0 * sigma * sigma);

    float4 sum = float4(0.0);
    float weightSum = 0.0;
    for (int i = -kMaxBlurRadius; i <= kMaxBlurRadius; ++i) {
        if (i < -radius || i > radius)
            continue;
        const int2 texel = clamp(center + int2(u_blurAxis) * i, int2(0), lastTexel);
        const float diff = abs(texelDepth(texel) - centerDepth) / max(centerDepth, 1e-4);
        const float weight = exp(-float(i * i) * invTwoSigma2 - diff * kDepthSharpness);
        sum += u_screenTexture.SampleLevel((float2(texel) + 0.5) / u_marchResolution, 0.0) * weight;
        weightSum += weight;
    }
    return sum / weightSum;
}
