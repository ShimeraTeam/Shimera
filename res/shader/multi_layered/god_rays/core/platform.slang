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

// Everything that differs between graphics APIs: depth range, reversed-Z, flipped Y. A copy of
// the atmosphere's platform module, plus the shadow map side.
module platform;

public static const int kDepthRangeNegOneToOne = 0;
public static const int kDepthRangeZeroToOne = 1;

public struct DepthConvention {
    public int range;
    public int reversed;
    public int flipY;
};

// Depth as stored in the texture to the NDC z the inverse projection expects.
public float rawDepthToNdc(float raw, DepthConvention c) {
    return c.range == kDepthRangeNegOneToOne ? raw * 2.0 - 1.0 : raw;
}

// NDC z to the value a depth texture stores, the inverse of rawDepthToNdc.
public float ndcToRawDepth(float ndcZ, DepthConvention c) {
    return c.range == kDepthRangeNegOneToOne ? ndcZ * 0.5 + 0.5 : ndcZ;
}

// True where nothing was drawn. The epsilon absorbs 24-bit depth quantization.
public bool isFarPlane(float raw, DepthConvention c) {
    const float eps = 1e-6;
    return c.reversed != 0 ? raw <= eps : raw >= 1.0 - eps;
}

// Texture coordinate to NDC xy, y flipped when the convention asks.
public float2 uvToNdcXY(float2 uv, DepthConvention c) {
    float2 ndc = uv * 2.0 - 1.0;
    if (c.flipY != 0)
        ndc.y = -ndc.y;
    return ndc;
}

// NDC xy to texture coordinate, the inverse of uvToNdcXY.
public float2 ndcXYToUv(float2 ndc, DepthConvention c) {
    if (c.flipY != 0)
        ndc.y = -ndc.y;
    return ndc * 0.5 + 0.5;
}

// View-space position of the pixel at depth `raw`, the camera at the origin.
public float3 viewPositionFromDepth(float2 uv, float raw, float4x4 invProjection, DepthConvention c) {
    const float4 clip = float4(uvToNdcXY(uv, c), rawDepthToNdc(raw, c), 1.0);
    const float4 view = mul(invProjection, clip);
    return view.xyz / view.w;
}

// Unit view-space direction of the ray through the pixel. A mid-range z keeps w away from 0
// with infinite far planes.
public float3 viewRayDirection(float2 uv, float4x4 invProjection, DepthConvention c) {
    const float z = c.range == kDepthRangeNegOneToOne ? 0.0 : 0.5;
    const float4 clip = float4(uvToNdcXY(uv, c), z, 1.0);
    const float4 view = mul(invProjection, clip);
    return normalize(view.xyz / view.w);
}

// Where a world position lands in a depth map: xy its texture coordinate, z the depth stored there.
public float3 projectToDepthMap(float3 world, float4x4 viewProjection, DepthConvention c) {
    const float4 clip = mul(viewProjection, float4(world, 1.0));
    const float3 ndc = clip.xyz / clip.w;
    return float3(ndcXYToUv(ndc.xy, c), ndcToRawDepth(ndc.z, c));
}

// True when a projected point is inside the depth map's frame on every axis.
public bool insideDepthMap(float3 mapped) {
    return all(mapped >= float3(0.0)) && all(mapped <= float3(1.0));
}

// The bias moves the point towards the light, against the occluders shadowing themselves (acne).
public bool isLitByDepthMap(float stored, float depth, float bias, DepthConvention c) {
    return c.reversed != 0 ? depth + bias >= stored : depth - bias <= stored;
}
