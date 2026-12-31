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

#pragma once

#include <array>

namespace shimera {

struct Mat4 {
        std::array<float, 16> m;
        bool operator==(const Mat4& o) const;

        static Mat4 identity();

        [[nodiscard]] Mat4 transposed() const;
        // General inverse. A singular matrix returns the identity rather than NaNs.
        [[nodiscard]] Mat4 inverse() const;
        [[nodiscard]] Mat4 operator*(const Mat4& o) const;
};

} // namespace shimera
