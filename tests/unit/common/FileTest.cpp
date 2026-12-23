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
    const auto missing =
        std::filesystem::temp_directory_path() / "shimera_this_file_does_not_exist.txt";
    EXPECT_EQ(readTextFile(missing.string()), std::nullopt);
}

} // namespace
