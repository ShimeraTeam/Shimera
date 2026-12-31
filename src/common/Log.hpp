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

#include <shimera_api_export.h>
#include <cstdint>
#include <ostream>
#include <string_view>

namespace shimera {

enum class LogLevel : std::uint8_t {
    Warning,
    Error,
};

/** The stream every message of the library is written to, one line per message:
 * `[2026-12-30 15:42:07][warning][GLShader] uniform 'u_tint' not found in shader 'bloom'`.
 *
 * It writes where std::cerr writes when the library logs for the first time. To write the messages
 * somewhere else, give it another buffer, and give the old one back before that buffer is
 * destroyed:
 *
 *     std::ofstream file("shimera.log");
 *     std::streambuf* previous = shimera::log().rdbuf(file.rdbuf());
 *     // ...
 *     shimera::log().rdbuf(previous);
 *
 * `shimera::log().rdbuf(nullptr)` discards the messages. */
EXPORT std::ostream& log();

namespace detail {

/** Writes one message to log(), with the local time, the level and the part of the library. */
EXPORT void logLine(LogLevel level, std::string_view component, std::string_view message);

} // namespace detail

} // namespace shimera
