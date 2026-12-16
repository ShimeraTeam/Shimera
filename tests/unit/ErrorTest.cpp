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

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "Error.hpp"

using namespace shimera;

TEST(InitError, IsCaught_AsRuntimeError) {
    EXPECT_THROW(throw InitError("no context"), std::runtime_error);
}

TEST(InitError, KeepsItsMessage) {
    const InitError error("must be called after the window");
    EXPECT_EQ(std::string(error.what()), "must be called after the window");
}
