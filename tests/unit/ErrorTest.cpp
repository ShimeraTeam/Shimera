#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "Error.hpp"

using namespace shimera;

namespace {

TEST(InitError, IsCaught_AsRuntimeError) {
    EXPECT_THROW(throw InitError("no context"), std::runtime_error);
}

TEST(InitError, KeepsItsMessage) {
    const InitError error("must be called after the window");
    EXPECT_EQ(std::string(error.what()), "must be called after the window");
}

} // namespace
