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

/*
 * The half every material shares: scene uniforms, mesh attributes and the vertex stage.
 *
 * Each material includes this file, then declares its own uniforms and a fragMain. The
 * build compiles vertMain from every material file rather than once, because both stages
 * must declare the same global uniform block for the program to link, and that block
 * holds the material's own uniforms too.
 *
 * The uniform names are the ones Material::applySceneUniforms() sets.
 */

uniform float4x4 u_model;
uniform float4x4 u_view;
uniform float4x4 u_projection;
uniform float4x4 u_normalMatrix;
uniform float3 u_cameraPos;

// Locations follow GLMesh's attribute layout.
struct MaterialVertex {
    [[vk::location(0)]] float3 position : POSITION;
    [[vk::location(2)]] float3 normal : NORMAL;
};

/* GLSL 330 matches varyings by name, not location, so the build renames them in order:
 * location 0 -> v_worldPos, 1 -> v_worldNormal. Keep the two lists in step. */
struct MaterialVaryings {
    float4 position : SV_Position;
    [[vk::location(0)]] float3 worldPos : WORLDPOS;
    [[vk::location(1)]] float3 worldNormal : WORLDNORMAL;
};

[shader("vertex")]
MaterialVaryings vertMain(MaterialVertex input) {
    const float4 world = mul(u_model, float4(input.position, 1.0));

    MaterialVaryings output;
    output.position = mul(u_projection, mul(u_view, world));
    output.worldPos = world.xyz;
    output.worldNormal = mul((float3x3)u_normalMatrix, input.normal);
    return output;
}
