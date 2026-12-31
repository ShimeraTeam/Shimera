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

#include "SdlMain.hpp"

#include "effects/Distortion.hpp"
#include "effects/Bloom.hpp"
#include "effects/Vignette.hpp"

#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include <cmath>
#include <iostream>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <vector>

namespace {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 540;

constexpr const char* kBackgroundPath = "res/imgs/pattern_checkerboard_gray.png";

constexpr float kBackgroundScale = 0.75f;

// In SDL pixels, y down.
constexpr float kSphereCenterX = 670.0f;
constexpr float kSphereCenterY = 275.0f;
constexpr float kSphereRadius = 115.0f;
constexpr shimera::Vec3<float> kSphereColor{0.16f, 0.71f, 0.95f};
constexpr int kSphereSlices = 96;
constexpr int kSphereStacks = 48;

struct Geometry {
        std::vector<float> positions;
        std::vector<float> normals;
        std::vector<unsigned int> indices;
};

// A unit sphere, the material's transform scales it.
Geometry createUnitSphere(const int slices, const int stacks) {
    constexpr float pi = std::numbers::pi_v<float>;

    Geometry geometry;
    for (int stack = 0; stack <= stacks; ++stack) {
        const float phi =
            pi * static_cast<float>(stack) / static_cast<float>(stacks); // 0 at the top pole
        for (int slice = 0; slice <= slices; ++slice) {
            const float theta = 2.0f * pi * static_cast<float>(slice) / static_cast<float>(slices);
            const float x = std::sin(phi) * std::cos(theta);
            const float y = std::cos(phi);
            const float z = std::sin(phi) * std::sin(theta);
            geometry.positions.insert(geometry.positions.end(), {x, y, z});
            geometry.normals.insert(geometry.normals.end(), {x, y, z});
        }
    }

    const auto row = static_cast<unsigned int>(slices + 1);
    for (int stack = 0; stack < stacks; ++stack) {
        for (int slice = 0; slice < slices; ++slice) {
            const unsigned int a =
                (static_cast<unsigned int>(stack) * row) + static_cast<unsigned int>(slice);
            const unsigned int b = a + row;
            geometry.indices.insert(geometry.indices.end(), {a, a + 1, b, a + 1, b + 1, b});
        }
    }
    return geometry;
}

/* An orthographic camera in pixels, so the sphere keeps the scale of the 2D scene around it.
 * SDL keeps its render targets top-down (SdlTarget::end() flips them back), so in raw GL the
 * bottom row is the top of the image: SDL's own y-down pixels need no conversion. */
shimera::Camera pixelCamera(const float width, const float height,
                            const shimera::Vec3<float>& center) {
    constexpr float halfDepth = 1000.0f; // z range is [-halfDepth, halfDepth]

    shimera::Mat4 projection{};
    projection.m[0] = 2.0f / width;
    projection.m[5] = 2.0f / height;
    projection.m[10] = -1.0f / halfDepth;
    projection.m[12] = -1.0f;
    projection.m[13] = -1.0f;
    projection.m[15] = 1.0f;

    /* Every pixel of an orthographic view looks straight down -z. An eye far out on +z gives
     * the Fresnel term that same direction everywhere. */
    const shimera::Vec3<float> eye{center.x, center.y, 1.0e5f};
    return shimera::Camera::fromMatrices(shimera::Mat4::identity(), projection, eye);
}

// What init() created. Throws if it was not called, rather than reading an empty optional.
template<typename T>
T& initialized(std::optional<T>& value) {
    if (!value)
        throw std::logic_error("init() must be called first");
    return *value;
}

} // namespace

SdlMain::~SdlMain() {
    m_fresnel.reset();
    m_sphere.reset();
    m_fx.reset();
    m_scene.reset();
    m_context.reset();

    if (m_background != nullptr)
        SDL_DestroyTexture(m_background);
    if (m_renderer != nullptr)
        SDL_DestroyRenderer(m_renderer);
    if (m_window != nullptr)
        SDL_DestroyWindow(m_window);

    SDL_Quit();
}

bool SdlMain::init(const char* title, const int width, const int height) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
        return false;
    }

    m_window = SDL_CreateWindow(title, width, height, SDL_WINDOW_RESIZABLE);
    if (m_window == nullptr) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        return false;
    }

    // "opengl" is needed for Shimera
    m_renderer = SDL_CreateRenderer(m_window, "opengl");
    if (m_renderer == nullptr) {
        std::cerr << "SDL_CreateRenderer(opengl) failed: " << SDL_GetError() << '\n';
        return false;
    }

    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderVSync(m_renderer, 1);

    if (!loadBackground(kBackgroundPath))
        return false;

    m_context.emplace(shimera::Context::create());
    std::cout << shimera::Context::getRendererInfo() << '\n';

    m_scene.emplace(*m_renderer, width, height);

    m_fx.emplace(width, height);
    m_fx->add<shimera::Vignette>(1.0f, 0.45f, 0.35f)
        .add<shimera::Distortion>()
        .add<shimera::Bloom>();

    const Geometry sphere = createUnitSphere(kSphereSlices, kSphereStacks);
    m_sphere.emplace(sphere.positions, sphere.normals, sphere.indices);

    m_fresnel.emplace(kSphereColor);
    m_fresnel->getTransform().position = {kSphereCenterX, kSphereCenterY, 0.0f};
    m_fresnel->getTransform().scale = shimera::Vec3<float>(kSphereRadius);
    m_fresnel->setDepthTest(false);

    return true;
}

bool SdlMain::loadBackground(const char* path) {
    SDL_Surface* image = IMG_Load(path);
    if (image == nullptr) {
        std::cerr << "IMG_Load(\"" << path << "\") failed: " << SDL_GetError() << '\n';
        return false;
    }

    m_background = SDL_CreateTextureFromSurface(m_renderer, image);
    SDL_DestroySurface(image);
    if (m_background == nullptr) {
        std::cerr << "SDL_CreateTextureFromSurface failed: " << SDL_GetError() << '\n';
        return false;
    }

    SDL_SetTextureScaleMode(m_background, SDL_SCALEMODE_NEAREST);
    return true;
}

void SdlMain::run() {
    while (m_running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT
                || (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE))
                m_running = false;
            else if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
                resize(event.window.data1, event.window.data2);
        }

        initialized(m_fx).get<shimera::Distortion>().withTime(static_cast<float>(SDL_GetTicks())
                                                              / 300);

        draw();
    }
}

void SdlMain::resize(const int width, const int height) {
    if (width <= 0 || height <= 0)
        return;

    initialized(m_scene).resize(width, height);
    initialized(m_fx).resize(width, height);
}

void SdlMain::draw() {
    auto& scene = initialized(m_scene);
    scene.begin();

    SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(m_renderer);

    drawBackground();
    drawRectangle(SDL_FRect{140.0f, 170.0f, 280.0f, 210.0f});
    drawSphere();

    scene.end();

    initialized(m_fx).render(scene);

    SDL_RenderPresent(m_renderer);
}

void SdlMain::drawBackground() const {
    int width = 0;
    int height = 0;
    SDL_GetRenderOutputSize(m_renderer, &width, &height);

    const SDL_FRect destination{0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)};
    SDL_RenderTextureTiled(m_renderer, m_background, nullptr, kBackgroundScale, &destination);
}

void SdlMain::drawRectangle(const SDL_FRect& rect) const {
    SDL_SetRenderDrawColor(m_renderer, 214, 79, 56, SDL_ALPHA_OPAQUE);
    SDL_RenderFillRect(m_renderer, &rect);

    SDL_SetRenderDrawColor(m_renderer, 255, 236, 214, SDL_ALPHA_OPAQUE);
    SDL_RenderRect(m_renderer, &rect);
}

void SdlMain::drawSphere() {
    SDL_FlushRenderer(m_renderer);

    const auto& scene = initialized(m_scene);
    auto& fresnel = initialized(m_fresnel);
    const auto width = static_cast<float>(scene.getWidth());
    const auto height = static_cast<float>(scene.getHeight());
    fresnel.render(initialized(m_sphere),
                   pixelCamera(width, height, fresnel.getTransform().position));
}

int main(int /*argc*/, char** /*argv*/) {
    try {
        SdlMain example;
        if (!example.init("Shimera - SDL3 2D example", kWindowWidth, kWindowHeight))
            return 1;

        example.run();
    } catch (const std::exception& error) {
        SDL_Log("%s", error.what());
        return 1;
    }

    return 0;
}
