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

// The two scenes, the free camera, the shadow map pass, the Fresnel statue and the on-screen help
// of the example.

#include "RaylibMain.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;

constexpr int kShadowSize = 2048;

constexpr float kMouseSensitivity = 0.12f;
constexpr float kMoveSpeed = 12.0f;
constexpr float kSunSpeed = 30.0f;
constexpr float kSunAnimationSpeed = 12.0f;
constexpr float kDensityStep = 1.25f;

const Color kSkyTop{70, 110, 170, 255};
const Color kSkyHorizon{215, 190, 155, 255};
const Color kSand{194, 170, 128, 255};
const Color kStone{168, 160, 148, 255};
const Color kStoneDark{120, 112, 104, 255};
const Color kStatue{205, 120, 70, 255};

const Vector3 kStatueCenter{0.0f, 4.6f, 0.0f};
constexpr float kStatueRadius = 1.6f;
constexpr int kStatueRings = 32;
constexpr int kStatueSlices = 32;

const Color kRoomSky{235, 235, 235, 255};
const Color kRoomWall{38, 38, 38, 255};
const Color kRoomFloor{28, 28, 28, 255};
const Color kRoomBar{15, 15, 15, 255};
const Color kRoomBlock{80, 80, 80, 255};

constexpr std::array kDebugNames{"off", "shadow map", "in-scatter", "transmittance", "light space"};

struct KeyHelp {
        const char* keys;
        const char* action;
};
constexpr auto kKeys = std::to_array<KeyHelp>({
    {"Mouse", "look around"},
    {"Z/Q/S/D, A/E", "move, down / up (Shift = faster); W/A/S/D, Q/E on QWERTY"},
    {"M", "switch scene: temple / barred room"},
    {"I/K, J/L", "sun elevation, sun azimuth"},
    {"T", "animate the sun"},
    {"+/-", "density of the medium"},
    {"G", "toggle the god rays"},
    {"1..5", "debug: off, shadow map, in-scatter, transmittance, light space (top row or keypad)"},
    {"H", "hide / show this help"},
    {"Esc", "free the mouse, click in the window to capture it again"},
});

// Prints the key list to the console.
void printHelp() {
    std::cout << "Shimera - Raylib god rays example\n";
    for (const KeyHelp& key : kKeys)
        std::cout << "  " << key.keys << std::string(19 - std::string(key.keys).size(), ' ')
                  << key.action << "\n";
}

// Draws the key list on a dark panel, readable over the bright sky as over the dark room.
void drawHelp(const int x, const int y) {
    constexpr int kFont = 18;
    constexpr int kLine = 21;
    constexpr int kGap = 16;
    const int count = static_cast<int>(kKeys.size());
    int keyWidth = 0;
    int actionWidth = 0;
    for (const KeyHelp& key : kKeys) {
        keyWidth = std::max(keyWidth, MeasureText(key.keys, kFont));
        actionWidth = std::max(actionWidth, MeasureText(key.action, kFont));
    }
    const int actionColumn = keyWidth + kGap;
    const int width = actionColumn + actionWidth;
    DrawRectangle(x - 6, y - 4, width + 12, (count * kLine) + 6, Fade(BLACK, 0.55f));
    for (int i = 0; i < count; ++i) {
        const KeyHelp& key = kKeys[static_cast<std::size_t>(i)];
        DrawText(key.keys, x, y + (i * kLine), kFont, YELLOW);
        DrawText(key.action, x + actionColumn, y + (i * kLine), kFont, RAYWHITE);
    }
}

// A raylib vector as a Shimera vector.
shimera::Vec3<float> toShimera(const Vector3 v) {
    return {v.x, v.y, v.z};
}

// A raylib color as a Shimera RGB in [0, 1].
shimera::Vec3<float> toShimera(const Color c) {
    return {static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f,
            static_cast<float>(c.b) / 255.0f};
}

// What initShimera() created. Throws if it was not called, rather than reading an empty optional.
template<typename T>
T& initialized(std::optional<T>& value) {
    if (!value)
        throw std::logic_error("initShimera() must be called first");
    return *value;
}

} // namespace

// Esc frees the mouse instead of quitting, the window's close button quits.
RaylibMain::RaylibMain(const char* title, const int width, const int height) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(width, height, title);
    if (!IsWindowReady())
        throw std::runtime_error("InitWindow failed");

    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    DisableCursor();

    m_camera.up = Vector3{0.0f, 1.0f, 0.0f};
    m_camera.fovy = 60.0f;
    m_camera.projection = CAMERA_PERSPECTIVE;
}

// Both targets need samplable depth: the scene's stops the rays, the sun's is the shadow map.
void RaylibMain::initShimera() {
    m_context.emplace(shimera::Context::create());
    std::cout << shimera::Context::getRendererInfo() << '\n';

    m_scene.emplace(GetScreenWidth(), GetScreenHeight(), true);
    m_shadow.emplace(kShadowSize, kShadowSize, true);

    m_fx.emplace(GetScreenWidth(), GetScreenHeight(), true);
    m_fx->add<shimera::GodRays>();
    m_fx->get<shimera::GodRays>().withSceneLinear(false);
    applyScene(SceneId::Temple);

    // raylib builds the sphere, Shimera only needs its arrays.
    const Mesh sphere = GenMeshSphere(1.0f, kStatueRings, kStatueSlices);
    const auto vertexCount = static_cast<size_t>(sphere.vertexCount);
    const std::vector<float> positions(sphere.vertices, sphere.vertices + (vertexCount * 3));
    const std::vector<float> normals(sphere.normals, sphere.normals + (vertexCount * 3));
    std::vector<unsigned int> indices;
    if (sphere.indices != nullptr) {
        indices.assign(sphere.indices,
                       sphere.indices + (static_cast<size_t>(sphere.triangleCount) * 3));
    } else {
        // GenMeshSphere unrolls its triangles, every three vertices are one.
        indices.resize(vertexCount);
        std::iota(indices.begin(), indices.end(), 0u);
    }
    UnloadMesh(sphere);

    m_statueMesh.emplace(positions, normals, indices);
    m_statue.emplace(toShimera(kStatue));
    m_statue->setBlend(shimera::Material::Blend::None); // a solid statue, dark with a bright rim
    m_statue->getTransform().position = toShimera(kStatueCenter);
    m_statue->getTransform().scale = shimera::Vec3<float>(kStatueRadius);

    printHelp();
}

// The room camera starts by the back wall, looking along the shafts towards the window.
void RaylibMain::applyScene(const SceneId id) {
    m_sceneId = id;
    auto& rays = initialized(m_fx).get<shimera::GodRays>();
    if (id == SceneId::Temple) {
        m_camera.position = Vector3{0.0f, 4.0f, 34.0f};
        m_camera.target = Vector3{0.0f, 7.0f, 0.0f};
        m_sunElevation = 28.0f;
        m_sunAzimuth = 15.0f;
        m_shadowCenter = Vector3{0.0f, 6.0f, 0.0f};
        m_shadowFrame = 90.0f;
        m_lightDistance = 120.0f;
        rays.withDensity(0.02f)
            .withLightColor({1.0f, 0.92f, 0.8f})
            .withIntensity(1.5f)
            .withMaxDistance(150.0f);
    } else {
        m_camera.position = Vector3{1.0f, 2.4f, 7.2f};
        m_camera.target = Vector3{0.0f, 1.6f, -8.0f};
        m_sunElevation = 22.0f;
        m_sunAzimuth = 10.0f;
        m_shadowCenter = Vector3{0.0f, 3.0f, 0.0f};
        m_shadowFrame = 30.0f;
        m_lightDistance = 40.0f;
        rays.withDensity(0.1f)
            .withLightColor({1.0f, 1.0f, 1.0f})
            .withIntensity(2.0f)
            .withMaxDistance(40.0f);
    }
    rays.withAmbient({0.0f, 0.0f, 0.0f});
    m_forward = Vector3Normalize(Vector3Subtract(m_camera.target, m_camera.position));
}

// Destroys the GL objects in reverse order, while the window's GL context still exists.
RaylibMain::~RaylibMain() {
    m_statue.reset();
    m_statueMesh.reset();
    m_fx.reset();
    m_shadow.reset();
    m_scene.reset();
    m_context.reset();
    if (IsWindowReady())
        CloseWindow();
}

// Resizes the scene target and the pipeline with the window.
void RaylibMain::run() {
    while (!WindowShouldClose()) {
        if (IsWindowResized()) {
            initialized(m_scene).resize(GetScreenWidth(), GetScreenHeight());
            initialized(m_fx).resize(GetScreenWidth(), GetScreenHeight());
        }
        update(GetFrameTime());
        draw();
    }
}

// One frame of input.
void RaylibMain::update(const float dt) {
    updateFreeCam(dt);
    updateSun(dt);
    handleEffectKeys();
}

// Held keys go by position, I/J/K/L sit at the same place on AZERTY.
void RaylibMain::updateSun(const float dt) {
    if (m_animateSun)
        m_sunAzimuth += kSunAnimationSpeed * dt;
    if (IsKeyDown(KEY_I))
        m_sunElevation += kSunSpeed * dt;
    if (IsKeyDown(KEY_K))
        m_sunElevation -= kSunSpeed * dt;
    if (IsKeyDown(KEY_L))
        m_sunAzimuth += kSunSpeed * dt;
    if (IsKeyDown(KEY_J))
        m_sunAzimuth -= kSunSpeed * dt;
    m_sunElevation = std::clamp(m_sunElevation, 2.0f, 89.0f);
    m_sunAzimuth = std::fmod(m_sunAzimuth + 360.0f, 360.0f);
}

// One-shot commands by typed character, and the 1-5 top row by position too: on AZERTY it
// types symbols without Shift.
void RaylibMain::handleEffectKeys() {
    auto& rays = initialized(m_fx).get<shimera::GodRays>();

    for (int ch = GetCharPressed(); ch != 0; ch = GetCharPressed()) {
        switch (ch) {
            case 'g':
            case 'G': m_godRays = !m_godRays; break;
            case 'h':
            case 'H': m_showHelp = !m_showHelp; break;
            case 't':
            case 'T': m_animateSun = !m_animateSun; break;
            case 'm':
            case 'M':
                applyScene(m_sceneId == SceneId::Temple ? SceneId::Room : SceneId::Temple);
                break;
            case '+':
            case '=': rays.withDensity(rays.getDensity() * kDensityStep); break;
            case '-': rays.withDensity(rays.getDensity() / kDensityStep); break;
            default:
                if (ch >= '1' && ch <= '5')
                    rays.withDebugMode(static_cast<shimera::GodRays::DebugMode>(ch - '1'));
                break;
        }
    }

    constexpr std::array kModeKeys{KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE};
    for (std::size_t mode = 0; mode < kModeKeys.size(); ++mode) {
        if (IsKeyPressed(kModeKeys[mode]))
            rays.withDebugMode(static_cast<shimera::GodRays::DebugMode>(mode));
    }
}

// Mouse to look with the horizon level, the pitch stops short of straight up or down.
void RaylibMain::updateFreeCam(const float dt) {
    if (m_mouseCaptured && IsKeyPressed(KEY_ESCAPE)) {
        EnableCursor();
        m_mouseCaptured = false;
    } else if (!m_mouseCaptured && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        DisableCursor();
        m_mouseCaptured = true;
        m_skipMouse = true;
    }

    const bool look = m_mouseCaptured && !m_skipMouse && IsWindowFocused();
    const Vector2 delta = look ? GetMouseDelta() : Vector2{0.0f, 0.0f};
    m_skipMouse = false;

    const Vector3 up{0.0f, 1.0f, 0.0f};
    m_forward = Vector3RotateByAxisAngle(m_forward, up, -delta.x * kMouseSensitivity * DEG2RAD);
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(m_forward, up));
    const Vector3 pitched =
        Vector3RotateByAxisAngle(m_forward, right, -delta.y * kMouseSensitivity * DEG2RAD);
    if (std::fabs(pitched.y) < 0.98f)
        m_forward = Vector3Normalize(pitched);

    float speed = kMoveSpeed;
    if (IsKeyDown(KEY_LEFT_SHIFT))
        speed *= 4.0f;

    Vector3 move{0.0f, 0.0f, 0.0f};
    if (IsKeyDown(KEY_W))
        move = Vector3Add(move, m_forward);
    if (IsKeyDown(KEY_S))
        move = Vector3Subtract(move, m_forward);
    if (IsKeyDown(KEY_D))
        move = Vector3Add(move, right);
    if (IsKeyDown(KEY_A))
        move = Vector3Subtract(move, right);
    if (IsKeyDown(KEY_E))
        move = Vector3Add(move, up);
    if (IsKeyDown(KEY_Q))
        move = Vector3Subtract(move, up);
    m_camera.position =
        Vector3Add(m_camera.position, Vector3Scale(Vector3Normalize(move), speed * dt));
    m_camera.target = Vector3Add(m_camera.position, m_forward);
}

// Compass convention: 0 north (-Z), 90 east (+X).
Vector3 RaylibMain::toSun() const {
    const float el = m_sunElevation * DEG2RAD;
    const float az = m_sunAzimuth * DEG2RAD;
    return Vector3{std::cos(el) * std::sin(az), std::sin(el), -std::cos(el) * std::cos(az)};
}

// Two rows of pillars, beams, and eight roof slabs 3 deep with 1.5 between them.
void RaylibMain::drawTemple() {
    DrawPlane(Vector3{0.0f, 0.0f, 0.0f}, Vector2{240.0f, 240.0f}, kSand);
    DrawCubeV(Vector3{0.0f, 0.5f, 0.0f}, Vector3{22.0f, 1.0f, 40.0f}, kStoneDark);

    for (const float x : {-8.0f, 8.0f}) {
        for (int i = 0; i < 5; ++i) {
            const float z = -16.0f + (8.0f * static_cast<float>(i));
            DrawCubeV(Vector3{x, 7.0f, z}, Vector3{2.0f, 12.0f, 2.0f}, kStone);
            DrawCubeWiresV(Vector3{x, 7.0f, z}, Vector3{2.0f, 12.0f, 2.0f}, kStoneDark);
        }
        DrawCubeV(Vector3{x, 13.5f, 0.0f}, Vector3{2.6f, 1.0f, 36.0f}, kStone);
    }

    for (int i = 0; i < 8; ++i) {
        const float z = -15.75f + (4.5f * static_cast<float>(i));
        DrawCubeV(Vector3{0.0f, 14.5f, z}, Vector3{20.0f, 1.0f, 3.0f}, kStone);
        DrawCubeWiresV(Vector3{0.0f, 14.5f, z}, Vector3{20.0f, 1.0f, 3.0f}, kStoneDark);
    }

    DrawCubeV(Vector3{0.0f, 2.0f, 0.0f}, Vector3{3.0f, 2.0f, 3.0f}, kStoneDark);
}

// 12 wide, 16 deep, 6 high. The north wall (-Z) has a 6 by 3 window split by 5 bars.
void RaylibMain::drawRoom() {
    constexpr float t = 0.4f;
    DrawCubeV(Vector3{0.0f, -t / 2.0f, 0.0f}, Vector3{12.0f + (2.0f * t), t, 16.0f + (2.0f * t)},
              kRoomFloor);
    DrawCubeV(Vector3{0.0f, 6.0f + (t / 2.0f), 0.0f},
              Vector3{12.0f + (2.0f * t), t, 16.0f + (2.0f * t)}, kRoomWall);
    DrawCubeV(Vector3{-6.0f - (t / 2.0f), 3.0f, 0.0f}, Vector3{t, 6.0f, 16.0f}, kRoomWall);
    DrawCubeV(Vector3{6.0f + (t / 2.0f), 3.0f, 0.0f}, Vector3{t, 6.0f, 16.0f}, kRoomWall);
    DrawCubeV(Vector3{0.0f, 3.0f, 8.0f + (t / 2.0f)}, Vector3{12.0f, 6.0f, t}, kRoomWall);

    constexpr float z = -8.0f - (t / 2.0f);
    DrawCubeV(Vector3{-4.5f, 3.0f, z}, Vector3{3.0f, 6.0f, t}, kRoomWall);
    DrawCubeV(Vector3{4.5f, 3.0f, z}, Vector3{3.0f, 6.0f, t}, kRoomWall);
    DrawCubeV(Vector3{0.0f, 1.0f, z}, Vector3{6.0f, 2.0f, t}, kRoomWall);
    DrawCubeV(Vector3{0.0f, 5.5f, z}, Vector3{6.0f, 1.0f, t}, kRoomWall);
    for (int i = 0; i < 5; ++i)
        DrawCubeV(Vector3{-2.0f + static_cast<float>(i), 3.5f, z}, Vector3{0.25f, 3.0f, t},
                  kRoomBar);

    DrawCubeV(Vector3{-1.5f, 0.75f, -2.0f}, Vector3{1.5f, 1.5f, 1.5f}, kRoomBlock);
}

// Temple or room, whichever is active.
void RaylibMain::drawWorld() const {
    if (m_sceneId == SceneId::Temple)
        drawTemple();
    else
        drawRoom();
}

// Tight clip planes around the scene keep the shadow test precise.
shimera::Camera RaylibMain::drawShadowMap() {
    const Vector3 sun = toSun();
    Camera3D light{};
    light.position = Vector3Add(m_shadowCenter, Vector3Scale(sun, m_lightDistance));
    light.target = m_shadowCenter;
    light.up = std::fabs(sun.y) > 0.99f ? Vector3{0.0f, 0.0f, -1.0f} : Vector3{0.0f, 1.0f, 0.0f};
    light.fovy = m_shadowFrame;
    light.projection = CAMERA_ORTHOGRAPHIC;

    auto& shadow = initialized(m_shadow);
    rlSetClipPlanes(1.0, 2.0 * m_lightDistance);
    shadow.begin();
    ClearBackground(WHITE);
    BeginMode3D(light);
    drawWorld();
    // On screen the statue is the Fresnel sphere, here raylib draws it so it casts its shadow.
    if (m_sceneId == SceneId::Temple)
        DrawSphereEx(kStatueCenter, kStatueRadius, kStatueRings, kStatueSlices, kStatue);
    const shimera::Camera camera =
        shimera::RaylibTarget::cameraFromRaylib(toShimera(light.position));
    EndMode3D();
    shadow.end();
    return camera;
}

// The 2D sky leaves the depth at the far plane, so the rays see sky there.
shimera::Camera RaylibMain::drawScene() {
    auto& target = initialized(m_scene);
    rlSetClipPlanes(0.1, 500.0);
    target.begin();
    ClearBackground(BLACK);
    if (m_sceneId == SceneId::Temple)
        DrawRectangleGradientV(0, 0, target.getWidth(), target.getHeight(), kSkyTop, kSkyHorizon);
    else
        DrawRectangle(0, 0, target.getWidth(), target.getHeight(), kRoomSky);
    BeginMode3D(m_camera);
    drawWorld();
    const shimera::Camera camera =
        shimera::RaylibTarget::cameraFromRaylib(toShimera(m_camera.position));
    if (m_sceneId == SceneId::Temple)
        drawStatue(camera);
    EndMode3D();
    target.end();
    return camera;
}

// The statue, a Fresnel sphere drawn with raw GL in the middle of raylib's 3D mode.
void RaylibMain::drawStatue(const shimera::Camera& camera) {
    // raylib batches its draws, flush them so the statue depth-tests against the temple.
    rlDrawRenderBatchActive();
    initialized(m_statue).render(initialized(m_statueMesh), camera);
}

// Render textures are stored upside down for raylib, hence the negative height when the
// effect is off.
void RaylibMain::draw() {
    const shimera::Camera lightCamera = drawShadowMap();
    const shimera::Camera camera = drawScene();

    auto& fx = initialized(m_fx);
    auto& target = initialized(m_scene);
    auto& rays = fx.get<shimera::GodRays>();
    rays.withCamera(camera).withShadowMap(*initialized(m_shadow).getDepth(), lightCamera);

    BeginDrawing();
    ClearBackground(BLACK);
    if (m_godRays) {
        fx.render(target);
    } else {
        const RenderTexture2D& scene = *target.native<RenderTexture2D>();
        const auto width = static_cast<float>(scene.texture.width);
        const auto height = static_cast<float>(scene.texture.height);
        DrawTextureRec(scene.texture, Rectangle{0.0f, 0.0f, width, -height}, Vector2{0.0f, 0.0f},
                       WHITE);
    }
    DrawFPS(10, 10);
    DrawText(TextFormat("%s   god rays %s   debug: %s",
                        m_sceneId == SceneId::Temple ? "temple" : "room", m_godRays ? "on" : "off",
                        kDebugNames.at(static_cast<std::size_t>(rays.getDebugMode()))),
             10, 34, 20, RAYWHITE);
    DrawText(TextFormat("sun %.0f / %.0f deg%s   density %.3f", m_sunElevation, m_sunAzimuth,
                        m_animateSun ? " (animated)" : "", rays.getDensity()),
             10, 58, 20, RAYWHITE);
    if (m_showHelp)
        drawHelp(10, 90);
    EndDrawing();
}

// Runs the example and logs any error.
int main() {
    try {
        RaylibMain example("Shimera - Raylib god rays example", kWindowWidth, kWindowHeight);
        example.initShimera();
        example.run();
    } catch (const std::exception& error) {
        TraceLog(LOG_ERROR, "%s", error.what());
        return 1;
    }
    return 0;
}
