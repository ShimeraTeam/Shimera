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

// Raylib example of the god rays: a temple and a barred room, switched with M. Each frame draws the
// scene twice, from the camera and from the sun into the shadow map.

#pragma once

#include <raylib.h>

#include <shimera.hpp>
#include <hosts/RaylibTarget.hpp>

#include <cstdint>
#include <optional>

// Owns the window, the two host targets and the pipeline, and runs the example's main loop.
class RaylibMain {
    public:
        // Opens the resizable window and captures the mouse.
        RaylibMain(const char* title, int width, int height);
        // Releases Shimera, then closes the window.
        ~RaylibMain();

        // Not copyable, it owns the window.
        RaylibMain(const RaylibMain&) = delete;
        // Not copy-assignable, it owns the window.
        RaylibMain& operator=(const RaylibMain&) = delete;

        // Creates the Shimera context, both targets and the pipeline with the god rays.
        void initShimera();
        // The main loop, until the window is closed.
        void run();

    private:
        // The two scenes, switched with M.
        enum class SceneId : std::uint8_t { Temple, Room };

        // Pillars under a roof of slabs, with slots for the sun to come through.
        static void drawTemple();
        // Each wall is its own slab: one cube around the room would be culled from inside.
        static void drawRoom();
        // Draws the current scene.
        void drawWorld() const;
        // Camera start, sun, shadow framing and medium of the scene.
        void applyScene(SceneId id);
        // Camera, sun and keys for this frame.
        void update(float dt);
        /* Movement keys go by position (W/A/S/D on QWERTY, Z/Q/S/D on AZERTY). Esc frees the mouse,
         * a click captures it again. */
        void updateFreeCam(float dt);
        // I/K/J/L move the sun, T animates its azimuth.
        void updateSun(float dt);
        // Reads the typed characters, so the keys follow the keyboard layout.
        void handleEffectKeys();
        // World direction towards the sun, from its elevation and compass azimuth.
        [[nodiscard]] Vector3 toSun() const;
        // Draws the scene from the sun with an orthographic camera, returns that camera.
        [[nodiscard]] shimera::Camera drawShadowMap();
        // Draws the scene from the camera, returns that camera as raylib set it up.
        [[nodiscard]] shimera::Camera drawScene();
        // Draws the temple's statue, a Fresnel sphere, with the scene's camera.
        void drawStatue(const shimera::Camera& camera);
        // Renders the effect, or the plain scene when it is off, then the on-screen text.
        void draw();

        Camera3D m_camera{};
        Vector3 m_forward{0.0f, 0.0f, -1.0f};
        bool m_skipMouse = true;
        bool m_mouseCaptured = true;

        SceneId m_sceneId = SceneId::Temple;
        float m_sunElevation = 28.0f;
        float m_sunAzimuth = 15.0f;
        bool m_animateSun = false;
        bool m_godRays = true;
        bool m_showHelp = true;

        Vector3 m_shadowCenter{0.0f, 6.0f, 0.0f};
        float m_shadowFrame = 90.0f;
        float m_lightDistance = 120.0f;

        std::optional<shimera::Context> m_context;
        std::optional<shimera::RaylibTarget> m_scene;
        std::optional<shimera::RaylibTarget> m_shadow;
        std::optional<shimera::EffectPipeline> m_fx;

        std::optional<shimera::GLMesh> m_statueMesh;
        std::optional<shimera::Fresnel> m_statue;
};
