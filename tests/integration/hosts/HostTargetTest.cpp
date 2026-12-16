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

#include "ContextTest.hpp"

using namespace shimera;

TEST_F(ContextTest, CreateHostTarget) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EXPECT_NE(scene->getColor().getHandle(), 0u);
    EXPECT_EQ(scene->getWidth(), kWidth);
    EXPECT_EQ(scene->getHeight(), kHeight);
}

TEST_F(ContextTest, ResizeHostTarget) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    scene->resize(kWidth / 2, kHeight / 2);
    EXPECT_NE(scene->getColor().getHandle(), 0u);
    EXPECT_EQ(scene->getWidth(), kWidth / 2);
    EXPECT_EQ(scene->getHeight(), kHeight / 2);
}

TEST_F(ContextTest, RenderHostTargetWithoutEffect) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}

TEST_F(ContextTest, RenderHostTargetWithOneEffect) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<Vignette>();
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}

TEST_F(ContextTest, RenderHostTargetWithEffectChain) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<Vignette>().add<Distortion>().add<Bloom>();
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}

TEST_F(ContextTest, RenderAfterResize) {
    const auto scene = makeHostTarget(kWidth, kHeight);
    EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<Vignette>().add<Bloom>();
    scene->begin();
    scene->end();
    pipeline.render(*scene);

    scene->resize(kWidth / 2, kHeight / 2);
    pipeline.resize(kWidth / 2, kHeight / 2);
    scene->begin();
    scene->end();
    EXPECT_NO_THROW(pipeline.render(*scene));
}
