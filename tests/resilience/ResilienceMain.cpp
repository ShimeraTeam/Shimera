// Resilience scenarios: each one breaks something on purpose, then checks that the library
// reports it and that the next frame still renders.
//
// Run one scenario per process, so a scenario that stops the program does not hide the others:
//     xmake run resilience <scenario>
// run-resilience.sh runs them all and writes the report.

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include "GL/GLError.hpp"
#include "GL/GLShader.hpp"
#include "shimera.hpp"

namespace {

constexpr int kWidth = 64;
constexpr int kHeight = 64;

constexpr std::string_view kVertex = R"(#version 330 core
void main() { gl_Position = vec4(0.0); }
)";

constexpr std::string_view kBrokenFragment = R"(#version 330 core
out vec4 o_color;
void main() { o_color = this is not glsl; }
)";

constexpr std::string_view kFragment = R"(#version 330 core
out vec4 o_color;
void main() { o_color = vec4(1.0); }
)";

void say(const std::string_view label, const std::string_view text) {
    std::cout << label << ": " << text << '\n' << std::flush;
}

template<typename TCall>
bool reportsError(const std::string_view step, TCall call) {
    try {
        call();
    } catch (const std::exception& error) {
        say("GOT", std::string(step) + " threw: " + error.what());
        return true;
    }
    say("GOT", std::string(step) + " threw nothing");
    return false;
}

// Renders one frame through a pipeline with a Vignette, the way an application would after
// the failure. Returns true when the frame rendered with no exception and no GL error.
bool rendersFrame(const std::string_view frame, shimera::EffectPipeline& pipeline, const int width,
                  const int height, const shimera::GLTexture* depth = nullptr) {
    shimera::clearGLErrors();
    try {
        const shimera::GLTexture input(width, height);
        shimera::GLFramebuffer target(width, height);
        pipeline.render(input, target, depth);
    } catch (const std::exception& error) {
        say("GOT", std::string(frame) + " threw: " + error.what());
        return false;
    }
    const GLenum error = glGetError();
    say("GOT", std::string(frame)
                   + (error == GL_NO_ERROR ? " rendered, no GL error"
                                           : " rendered with GL error " + std::to_string(error)));
    return error == GL_NO_ERROR;
}

bool missingThenBrokenShader() {
    say("SCENARIO", "malformed input: a shader file is missing, then a shader has invalid code");
    say("EXPECTED", "two exceptions that name the problem, then the next frame renders");
    const bool missing = reportsError("loading missing.vert and missing.frag", [] {
        static_cast<void>(shimera::GLShader::fromFiles("missing.vert", "missing.frag"));
    });
    const bool broken = reportsError("compiling the shader 'broken'", [] {
        static_cast<void>(shimera::GLShader::fromMemory(kVertex, kBrokenFragment, "broken"));
    });
    shimera::EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Vignette>();
    return missing && broken && rendersFrame("next frame", pipeline, kWidth, kHeight);
}

bool missingUniform() {
    say("SCENARIO", "malformed input: a value is sent to a uniform the shader does not have");
    say("EXPECTED", "no exception, a warning line in the log, then the next frame renders");
    const auto shader = shimera::GLShader::fromMemory(kVertex, kFragment, "plain");
    const bool threw =
        reportsError("setting u_missing", [&shader] { shader->setUniform("u_missing", 1.0f); });
    shimera::EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Vignette>();
    return !threw && rendersFrame("next frame", pipeline, kWidth, kHeight);
}

bool missingDepth() {
    say("SCENARIO", "missing data: AtmosphericScattering is rendered without the scene depth");
    say("EXPECTED",
        "an exception that names the effect, then a normal frame once the depth is given");
    shimera::EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::AtmosphericScattering>();
    const bool threw = reportsError("rendering without depth", [&pipeline] {
        const shimera::GLTexture input(kWidth, kHeight);
        shimera::GLFramebuffer target(kWidth, kHeight);
        pipeline.render(input, target);
    });
    const shimera::GLTexture depth(kWidth, kHeight, shimera::GLTexture::Format::Depth);
    return threw && rendersFrame("next frame", pipeline, kWidth, kHeight, &depth);
}

bool zeroSize() {
    say("SCENARIO", "malformed input: the window is minimized, so the pipeline is resized to 0x64");
    say("EXPECTED", "an exception with the size, then a normal frame after a resize to 32x32");
    shimera::EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Vignette>();
    if (!rendersFrame("first frame", pipeline, kWidth, kHeight))
        return false;
    const bool threw =
        reportsError("resizing to 0x64", [&pipeline] { pipeline.resize(0, kHeight); });
    pipeline.resize(32, 32);
    return threw && rendersFrame("next frame", pipeline, 32, 32);
}

bool aboveGpuLimit() {
    say("SCENARIO", "unexpected load: a framebuffer far above the texture size limit of the GPU");
    GLint limit = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
    say("GOT", "GL_MAX_TEXTURE_SIZE is " + std::to_string(limit));
    say("EXPECTED", "an exception with the size and the limit, and the program goes on");
    const bool threw = reportsError("creating a 1000000x64 framebuffer",
                                    [] { const shimera::GLFramebuffer huge(1'000'000, kHeight); });
    shimera::EffectPipeline pipeline(kWidth, kHeight);
    pipeline.add<shimera::Vignette>();
    return threw && rendersFrame("next frame", pipeline, kWidth, kHeight);
}

bool noContext() {
    say("SCENARIO", "a dependency is missing: Shimera starts before any OpenGL context exists");
    say("EXPECTED", "InitError with the fix, and the application can go on without effects");
    bool initError = false;
    try {
        static_cast<void>(shimera::Context::create());
        say("GOT", "Context::create() threw nothing");
    } catch (const shimera::InitError& error) {
        say("GOT", std::string("Context::create() threw InitError: ") + error.what());
        initError = true;
    }
    say("GOT", "the application is still running");
    return initError;
}

struct Window {
        GLFWwindow* handle = nullptr;

        Window() {
            if (glfwInit() == GLFW_FALSE)
                return;
            glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
            glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
            glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
            handle = glfwCreateWindow(kWidth, kHeight, "resilience", nullptr, nullptr);
            if (handle != nullptr)
                glfwMakeContextCurrent(handle);
        }
        ~Window() {
            if (handle != nullptr)
                glfwDestroyWindow(handle);
            glfwTerminate();
        }
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        Window(Window&&) = delete;
        Window& operator=(Window&&) = delete;
};

template<typename TScenario>
int runWithContext(TScenario scenario) {
    const Window window;
    if (window.handle == nullptr) {
        say("GOT", "no OpenGL window, the scenario cannot run");
        return 2;
    }
    const shimera::Context context = shimera::Context::create();
    say("GOT", shimera::Context::getRendererInfo());
    return scenario() ? 0 : 1;
}

int run(const std::string_view name) {
    if (name == "shader")
        return runWithContext(missingThenBrokenShader);
    if (name == "uniform")
        return runWithContext(missingUniform);
    if (name == "depth")
        return runWithContext(missingDepth);
    if (name == "resize")
        return runWithContext(zeroSize);
    if (name == "gpu-limit")
        return runWithContext(aboveGpuLimit);
    if (name == "no-context")
        return noContext() ? 0 : 1;
    std::cerr << "unknown scenario '" << name
              << "': shader, uniform, depth, resize, gpu-limit or no-context\n";
    return 2;
}

} // namespace

// The standard signature of main takes char**.
// NOLINTNEXTLINE(misc-const-correctness)
int main(const int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: resilience <shader|uniform|depth|resize|gpu-limit|no-context>\n";
        return 2;
    }
    try {
        const int status = run(argv[1]);
        say("RESULT", status == 0 ? "as expected" : "not as expected");
        return status;
    } catch (const std::exception& error) {
        say("RESULT", std::string("not as expected, unexpected exception: ") + error.what());
        return 1;
    }
}
