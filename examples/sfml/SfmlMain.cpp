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

#include "SfmlMain.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/VideoMode.hpp>

#include <cmath>
#include <exception>
#include <iostream>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <vector>

namespace {

constexpr unsigned int kWindowWidth = 960;
constexpr unsigned int kWindowHeight = 540;

constexpr const char* kBackgroundPath = "res/imgs/pattern_checkerboard_gray.png";

constexpr float kBackgroundScale = 0.75f;

constexpr float kSquareSize = 240.0f;

constexpr sf::Vector2f kSphereCenter{670.0f, 275.0f};
constexpr float kSphereRadius = 115.0f;
constexpr shimera::Vec3<float> kSphereColor{1.0f, 1.0f, 0.0f};
constexpr int kSphereSlices = 96;
constexpr int kSphereStacks = 48;

struct Geometry {
        std::vector<float> positions;
        std::vector<float> normals;
        std::vector<unsigned int> indices;
};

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

/* An orthographic camera in pixels (y up, origin bottom-left), so the sphere keeps the scale
 * of the 2D scene around it. */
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

// What initShimera() created. Throws if it was not called, rather than reading an empty optional.
template<typename T>
T& initialized(std::optional<T>& value) {
    if (!value)
        throw std::logic_error("initShimera() must be called first");
    return *value;
}

} // namespace

SfmlMain::SfmlMain(const char* title, const unsigned int width, const unsigned int height)
    : m_window(sf::VideoMode({width, height}), title, sf::Style::Default),
      m_background(kBackgroundPath), m_backgroundSprite(m_background),
      m_square({kSquareSize, kSquareSize}) {
    m_window.setVerticalSyncEnabled(true);

    m_background.setRepeated(true);
    m_backgroundSprite.setScale({kBackgroundScale, kBackgroundScale});

    m_square.setPosition({140.0f, 155.0f});
    m_square.setFillColor(sf::Color::Green);
}

void SfmlMain::initShimera() {
    const auto width = static_cast<int>(m_window.getSize().x);
    const auto height = static_cast<int>(m_window.getSize().y);

    m_context = shimera::Context::create();
    std::cout << shimera::Context::getRendererInfo() << '\n';

    m_target.emplace(m_window, width, height);
    m_pipeline.emplace(width, height);

    m_pipeline->add<shimera::Vignette>(1.0f, 0.45f, 0.35f)
        .add<shimera::Distortion>()
        .add<shimera::Bloom>(0.7f, 0.2f, 1.0f, 10.0f, 30);

    const Geometry sphere = createUnitSphere(kSphereSlices, kSphereStacks);
    m_sphere.emplace(sphere.positions, sphere.normals, sphere.indices);

    m_fresnel.emplace(kSphereColor);
    m_fresnel->getTransform().scale = shimera::Vec3<float>(kSphereRadius);
}

void SfmlMain::run() {
    while (m_window.isOpen()) {
        handleEvents();
        draw();
    }
}

void SfmlMain::handleEvents() {
    while (const std::optional event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Escape)
                m_window.close();
        } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            const auto width = static_cast<int>(resized->size.x);
            const auto height = static_cast<int>(resized->size.y);

            m_window.setView(sf::View(sf::FloatRect({0.0f, 0.0f}, sf::Vector2f(resized->size))));

            if (m_target)
                m_target->resize(width, height);
            if (m_pipeline)
                m_pipeline->resize(width, height);
        }
    }
}

void SfmlMain::draw() {
    auto& target = initialized(m_target);
    auto& pipeline = initialized(m_pipeline);
    sf::RenderTexture& scene = *target.native<sf::RenderTexture>();

    target.begin();
    scene.clear(sf::Color::Black);
    drawBackground(scene);
    scene.draw(m_square);
    // Raw GL between SFML draws: SFML draws immediately, so there is nothing to flush first.
    drawSphere(scene.getSize());
    target.end();

    pipeline.get<shimera::Distortion>().withTime(m_clock.getElapsedTime().asSeconds());

    m_window.clear(sf::Color::Black);
    pipeline.render(target);
    m_window.display();
}

void SfmlMain::drawBackground(sf::RenderTarget& target) {
    const sf::Vector2f size = sf::Vector2f(target.getSize()) / kBackgroundScale;

    m_backgroundSprite.setTextureRect(sf::IntRect({0, 0}, sf::Vector2i(size)));
    target.draw(m_backgroundSprite);
}

void SfmlMain::drawSphere(const sf::Vector2u size) {
    const auto width = static_cast<float>(size.x);
    const auto height = static_cast<float>(size.y);

    // SFML's y grows downwards, GL's upwards.
    const shimera::Vec3<float> center{kSphereCenter.x, height - kSphereCenter.y, 0.0f};
    auto& fresnel = initialized(m_fresnel);
    fresnel.getTransform().position = center;
    fresnel.render(initialized(m_sphere), pixelCamera(width, height, center));
}

int main() {
    try {
        SfmlMain example("Shimera - SFML 3 2D example", kWindowWidth, kWindowHeight);

        example.initShimera();
        example.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
