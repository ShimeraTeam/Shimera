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

#include <string>

#include "ContextTest.hpp"

using namespace shimera;

TEST(Context, CreateWithoutContext) {
    EXPECT_THROW(Context::create(), InitError);
}

TEST(Context, WithoutContextErrorNamesTheFix) {
    try {
        Context::create();
        FAIL() << "Context::create() should have thrown";
    } catch (const InitError& error) {
        EXPECT_NE(std::string(error.what()).find("must be called after"), std::string::npos);
    }
}

TEST_F(ContextTest, CreateContext) {
    EXPECT_NO_THROW(Context::create());
}

TEST_F(ContextTest, RendererInfo) {
    EXPECT_EQ(Context::getRendererInfo().rfind("OpenGL ", 0), 0);
}
