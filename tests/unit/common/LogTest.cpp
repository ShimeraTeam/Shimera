#include <gtest/gtest.h>

#include <iostream>
#include <regex>
#include <streambuf>
#include <string>

#include "LogCapture.hpp"
#include "common/Log.hpp"

using shimera::LogLevel;
using shimera::test::LogCapture;

namespace {

TEST(Log, WritesTimeLevelComponentAndMessage_OnOneLine) {
    const LogCapture capture;
    shimera::detail::logLine(LogLevel::Error, "OpenGL", "something failed");
    const std::regex line(
        R"(^\[\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\]\[error\]\[OpenGL\] something failed\n$)");
    EXPECT_TRUE(std::regex_match(capture.text(), line)) << capture.text();
}

TEST(Log, NamesTheWarningLevel) {
    const LogCapture capture;
    shimera::detail::logLine(LogLevel::Warning, "GLShader", "uniform missing");
    EXPECT_NE(capture.text().find("][warning][GLShader] uniform missing\n"), std::string::npos)
        << capture.text();
}

TEST(Log, UsesTheBufferOfStderr_ByDefault) {
    EXPECT_EQ(shimera::log().rdbuf(), std::cerr.rdbuf());
}

TEST(Log, WritesAgain_AfterBeingSilenced) {
    std::streambuf* previous = shimera::log().rdbuf(nullptr);
    shimera::detail::logLine(LogLevel::Error, "Test", "discarded");
    shimera::log().rdbuf(previous);

    const LogCapture capture;
    shimera::detail::logLine(LogLevel::Error, "Test", "back");
    EXPECT_EQ(capture.text().find("discarded"), std::string::npos);
    EXPECT_NE(capture.text().find("[error][Test] back\n"), std::string::npos) << capture.text();
}

} // namespace
