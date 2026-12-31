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

#include "Log.hpp"

#include <array>
#include <ctime>
#include <iostream>
#include <string>

namespace {

std::string localTime() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &now) != 0)
        return "unknown time";
#else
    if (localtime_r(&now, &local) == nullptr)
        return "unknown time";
#endif
    std::array<char, 32> text{};
    if (std::strftime(text.data(), text.size(), "%Y-%m-%d %H:%M:%S", &local) == 0)
        return "unknown time";
    return text.data();
}

std::string_view levelName(const shimera::LogLevel level) {
    switch (level) {
        case shimera::LogLevel::Warning: return "warning";
        case shimera::LogLevel::Error: return "error";
    }
    return "unknown";
}

} // namespace

std::ostream& shimera::log() {
    static std::ostream stream(std::cerr.rdbuf());
    return stream;
}

void shimera::detail::logLine(const LogLevel level, const std::string_view component,
                              const std::string_view message) {
    log() << '[' << localTime() << "][" << levelName(level) << "][" << component << "] " << message
          << '\n'
          << std::flush;
}
