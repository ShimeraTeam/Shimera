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

#include <filesystem>
#include <fstream>
#include <string>

#include "common/File.hpp"

using namespace shimera;

namespace {

class TempFile {
    public:
        explicit TempFile(const std::string& content) {
            const auto* test = ::testing::UnitTest::GetInstance()->current_test_info();
            m_path = std::filesystem::temp_directory_path()
                     / ("shimera_" + std::string(test->name()) + ".txt");
            std::ofstream(m_path) << content;
        }
        ~TempFile() {
            std::error_code ignored;
            std::filesystem::remove(m_path, ignored);
        }
        TempFile(const TempFile&) = delete;
        TempFile& operator=(const TempFile&) = delete;

        [[nodiscard]] std::string path() const { return m_path.string(); }

    private:
        std::filesystem::path m_path;
};

}

TEST(File, ReturnsWholeContent_WhenFileExists) {
    const std::string content = "#version 330 core\nvoid main() {}\n";
    const TempFile file(content);
    EXPECT_EQ(readTextFile(file.path()), content);
}

TEST(File, ReturnsEmptyString_WhenFileIsEmpty) {
    const TempFile file("");
    EXPECT_EQ(readTextFile(file.path()), std::string());
}

TEST(File, ReturnsNullopt_WhenFileIsMissing) {
    const auto missing = std::filesystem::temp_directory_path() / "shimera_this_file_does_not_exist.txt";
    EXPECT_EQ(readTextFile(missing.string()), std::nullopt);
}
