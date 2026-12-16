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

// Single-scattering ray march through a uniform medium, the light's visibility read from the
// shadow map at every step.
module scattering;

import params;
import platform;

public static const float kPi = 3.14159265358979;

// mu is the cosine between the view ray and the direction towards the light. (Henyey & Greenstein 1941)
public float phaseHenyeyGreenstein(float mu, float g) {
    const float g2 = g * g;
    const float denom = max(1.0 + g2 - 2.0 * g * mu, 1e-4);
    return (1.0 - g2) / (4.0 * kPi * denom * sqrt(denom));
}

// 1 when the light reaches `world`, 0 in shadow. Outside the shadow map counts as lit.
public float lightVisibility(Sampler2D shadowMap, GodRaysParams p, ViewParams v, float3 world) {
    const DepthConvention c = depthConvention(v);
    const float3 mapped = projectToDepthMap(world, v.u_vp_lightViewProjection, c);
    if (!insideDepthMap(mapped))
        return 1.0;
    const float stored = shadowMap.SampleLevel(mapped.xy, 0.0).r;
    return isLitByDepthMap(stored, mapped.z, p.u_gp_march.y, c) ? 1.0 : 0.0;
}

// One sample per stepSize world units within [minSteps, maxSteps], maxSteps when stepSize is 0.
public int stepCount(GodRaysParams p, float rayLength) {
    const int minSteps = p.u_gp_steps.x;
    const int maxSteps = p.u_gp_steps.y;
    const float stepSize = p.u_gp_march.w;
    if (stepSize <= 0.0)
        return maxSteps;
    return clamp(int(ceil(rayLength / stepSize)), minSteps, maxSteps);
}

// Screen-space noise for the sample jitter. (Jimenez 2014)
public float interleavedGradientNoise(float2 pixel) {
    const float f = 0.06711056 * pixel.x + 0.00583715 * pixel.y;
    return frac(52.9829189 * frac(f));
}

public struct MarchResult {
    public float3 inScatter;
    public float transmittance;
};

/* `steps` samples over [0, rayLength], each at `offset` (0..1) inside its segment. Each segment's
 * scattering is integrated analytically, stable whatever the step size. (Hillaire 2015) */
public MarchResult marchView(Sampler2D shadowMap, GodRaysParams p, ViewParams v, float3 origin,
                             float3 dir, float rayLength, int steps, float offset) {
    MarchResult result;
    result.inScatter = float3(0.0);
    result.transmittance = 1.0;

    const float density = max(p.u_gp_medium.a, 0.0);
    if (steps <= 0 || rayLength <= 0.0 || density <= 0.0)
        return result;

    const float dt = rayLength / float(steps);
    const float stepT = exp(-density * dt);
    const float3 scattering = p.u_gp_medium.rgb * (1.0 - stepT);

    const float phase = phaseHenyeyGreenstein(dot(dir, p.u_gp_toLight.xyz), p.u_gp_march.z);
    const float3 direct = p.u_gp_lightColor.rgb * phase;
    const float3 ambient = p.u_gp_ambient.rgb;

    float T = 1.0;
    float3 L = float3(0.0);
    for (int i = 0; i < p.u_gp_steps.y; ++i) {
        if (i >= steps)
            break;
        const float3 pos = origin + dir * ((float(i) + offset) * dt);
        const float visibility = lightVisibility(shadowMap, p, v, pos);
        L += T * scattering * (direct * visibility + ambient);
        T *= stepT;
    }

    result.inScatter = L;
    result.transmittance = T;
    return result;
}
