set_project("shimera-poc")
set_version("0.1.0")
set_xmakever("2.9.0")

add_rules("mode.debug", "mode.release")

set_languages("cxx20")
set_warnings("all")
set_encodings("utf-8")

if is_mode("debug") then
    set_symbols("debug")
    set_optimize("none")
end

-- we have the choice to not use certains host libraries: xmake f --sfml=n --raylib=n
option("sfml",   {default = true,  description = "Build the SFML host shim and example"})
option("raylib", {default = true,  description = "Build the raylib host shim and example"})
option("sdl",    {default = true,  description = "Build SDL3 target and example"})
option("slangc", {default = "",    description = "Path to slangc, when it is not in PATH", type = "string"})

add_requires("glew 2.2.0", "glm 1.0.1", "glfw 3.4")
-- PNG loading for the OpenGL example, which has no host library to decode images.
add_requires("stb")
-- Build-time only, converts Slang's Vulkan-flavoured SPIR-V into desktop GLSL 330.
add_requires("spirv-cross 1.3.268+0")
add_requires("gtest")
if #os.files(path.join(os.projectdir(), "tests", "benchmark", "**.cpp")) > 0 then
    add_requires("benchmark")
end

if has_config("sfml") then
    -- graphics + window only. the libs used by Shimera never plays a sound or opens a socket.
    add_requires("sfml 3.0.1", {configs = {audio = false, network = false}})
end
if has_config("raylib") then
    add_requires("raylib 5.5")
end
if has_config("sdl") then
    add_requires("libsdl3")
    add_requires("shimera_libsdl3_image", {alias = "libsdl3_image"})
end

-- The xmake-repo libsdl3_image recipe keeps SDL_image's defaults.
package("shimera_libsdl3_image")
    set_base("libsdl3_image")
    on_install(function (package)
        local configs = {"-DSDLIMAGE_SAMPLES=OFF", "-DSDLIMAGE_TESTS=OFF", "-DSDLIMAGE_VENDORED=OFF",
                         "-DSDLIMAGE_BACKEND_STB=ON", "-DSDLIMAGE_PNG_LIBPNG=OFF"}
        table.insert(configs, "-DCMAKE_BUILD_TYPE=" .. (package:debug() and "Debug" or "Release"))
        table.insert(configs, "-DBUILD_SHARED_LIBS=" .. (package:config("shared") and "ON" or "OFF"))
        import("package.tools.cmake").install(package, configs)
    end)
package_end()

-- Slang -> SPIR-V -> desktop GLSL 330, run as part of the build.
target("shaders")
    set_kind("phony")
    add_packages("spirv-cross")
    on_build(function (target)
        import("core.project.depend")
        import("lib.detect.find_program")

        local slangc = get_config("slangc")
        if slangc == "" then
            slangc = find_program("slangc", {check = "-v", force = true})
        end

        if not slangc then
            cprint("${yellow}warning: slangc not found, skipping Slang shaders " ..
                   "(install Slang or pass --slangc=<path>)")
            return
        end

        local outputdir = path.join(os.projectdir(), "res", "shader", "generated")
        local spvdir = path.join(target:autogendir(), "spv")
        os.mkdir(outputdir)
        os.mkdir(spvdir)

        -- spirv-cross ships with the package rather than being installed system-wide.
        local spirvcross = nil
        for _, pkg in ipairs(target:orderpkgs()) do
            if pkg:name() == "spirv-cross" then
                for _, exe in ipairs({"spirv-cross.exe", "spirv-cross"}) do
                    local candidate = path.join(pkg:installdir(), "bin", exe)
                    if os.isfile(candidate) then
                        spirvcross = candidate
                        break
                    end
                end
            end
        end
        if not spirvcross then
            cprint("${yellow}warning: spirv-cross not found, skipping Slang shaders")
            return
        end

        local slangdir = path.join(os.projectdir(), "res", "shader", "postprocessing")
        local sharedvertex = path.join(slangdir, "postprocess.slang")

        -- slangc => SPIR-V -> spirv-cross => GLSL 330.
        -- opts.includedirs: extra -I search paths for `import` and #include.
        -- opts.outdir: where the GLSL lands (default: res/shader/generated).
        -- opts.varyings: names given to the stage's varyings, by location (default: v_texCoords).
        local function compile(sourcefile, entry, stage, ext, io_dir, opts)
            opts = opts or {}
            local outdir = opts.outdir or outputdir
            local glsl = path.join(outdir, path.basename(sourcefile) .. "." .. ext)
            local spv = path.join(spvdir, path.relative(glsl, outputdir) .. ".spv")
            os.mkdir(path.directory(spv))

            -- -no-mangle keeps the original uniform names, which is what lets GLShader find
            -- them through OpenGL's own uses instead of a generated layout table.
            local args = {sourcefile, "-entry", entry, "-stage", stage,
                          "-target", "spirv", "-no-mangle", "-o", spv}
            for _, dir in ipairs(opts.includedirs or {}) do
                table.insert(args, "-I")
                table.insert(args, dir)
            end
            os.vrunv(slangc, args)

            local crossargs = {spv, "--version", "330", "--no-es", "--no-420pack-extension"}
            for location, name in ipairs(opts.varyings or {"v_texCoords"}) do
                table.join2(crossargs, {"--rename-interface-variable", io_dir, tostring(location - 1), name})
            end
            table.join2(crossargs, {"--output", glsl})
            os.vrunv(spirvcross, crossargs)
        end

        -- The shared vertex half, compiled once for every effect (see postprocess.slang).
        if os.isfile(sharedvertex) then
            depend.on_changed(function ()
                cprint("${color.build.object}[slang]${clear} %s (shared vertex)", path.filename(sharedvertex))
                compile(sharedvertex, "vertMain", "vertex", "vert", "out")
            end, {files = {sharedvertex},
                  dependfile = path.join(target:autogendir(), "postprocess.slang.d")})
        end

        -- Every other .slang is an effect, and is only a fragment shader.
        for _, sourcefile in ipairs(os.files(path.join(slangdir, "*.slang"))) do
            if sourcefile ~= sharedvertex then
                local name = path.basename(sourcefile)
                depend.on_changed(function ()
                    cprint("${color.build.object}[slang]${clear} %s", path.filename(sourcefile))
                    compile(sourcefile, "fragMain", "fragment", "frag", "in")
                end, {files = {sourcefile, sharedvertex},
                      dependfile = path.join(target:autogendir(), name .. ".slang.d")})
            end
        end

        -- Multi-layered shaders "res/shader/multi_layered/<effect>/", one folder per effect
        -- too big for a single file.
        local multidir = path.join(os.projectdir(), "res", "shader", "multi_layered")
        for _, effectdir in ipairs(os.dirs(path.join(multidir, "*"))) do
            local effectname = path.filename(effectdir)
            local effectout = path.join(outputdir, effectname)
            os.mkdir(effectout)

            local includedirs = {effectdir, slangdir}
            for _, sub in ipairs(os.dirs(path.join(effectdir, "*"))) do
                table.insert(includedirs, sub)
            end
            local modules = os.files(path.join(effectdir, "**.slang"))
            table.insert(modules, sharedvertex)

            for _, sourcefile in ipairs(os.files(path.join(effectdir, "passes", "*.slang"))) do
                local name = path.basename(sourcefile)
                depend.on_changed(function ()
                    cprint("${color.build.object}[slang]${clear} %s/%s", effectname, path.filename(sourcefile))
                    compile(sourcefile, "fragMain", "fragment", "frag", "in",
                            {includedirs = includedirs, outdir = effectout})
                end, {files = modules,
                      dependfile = path.join(target:autogendir(), effectname .. "." .. name .. ".slang.d")})
            end
        end

        -- Materials "res/shader/material/*.slang", one file per material holding both stages.
        local materialdir = path.join(os.projectdir(), "res", "shader", "material")
        local materialshared = path.join(materialdir, "material.slang")
        local materialout = path.join(outputdir, "material")
        local materialvaryings = {"v_worldPos", "v_worldNormal"}
        os.mkdir(materialout)

        for _, sourcefile in ipairs(os.files(path.join(materialdir, "*.slang"))) do
            if sourcefile ~= materialshared then
                local name = path.basename(sourcefile)
                depend.on_changed(function ()
                    cprint("${color.build.object}[slang]${clear} material/%s", path.filename(sourcefile))
                    local opts = {outdir = materialout, varyings = materialvaryings}
                    compile(sourcefile, "vertMain", "vertex", "vert", "out", opts)
                    compile(sourcefile, "fragMain", "fragment", "frag", "in", opts)
                end, {files = {sourcefile, materialshared},
                      dependfile = path.join(target:autogendir(), "material." .. name .. ".slang.d")})
            end
        end
    end)

-- core, opengl have no idea what host are used
target("shimera")
    set_kind("static")
    add_deps("shaders")

    -- src/hosts is excluded on purpose: host libs are separate targets.
    add_files("src/**.cpp|hosts/**.cpp")
    add_headerfiles("src/(**.h)", "src/(**.hpp)", "src/(**.inl)")

    add_includedirs("src", {public = true})
    add_packages("glew", "glm", {public = true})
    add_defines("SHIMERA_STATIC", {public = true})

    -- POC only: shaders are read from the source tree instead of being installed
    -- or embedded. will eventually test to embed and load shader from memory.
    add_defines("SHIMERA_RES_DIR=R\"($(projectdir)/res)\"", {public = true})

-- host targets
-- note this one links no GLFW: a pure-GL host only needs a current context.
target("shimera-glfw")
    set_kind("static")
    add_files("src/hosts/GlfwTarget.cpp")
    add_deps("shimera")

if has_config("sfml") then
target("shimera-sfml")
    set_kind("static")
    add_files("src/hosts/SfmlTarget.cpp")
    add_deps("shimera")
    add_packages("sfml", {public = true})
end

if has_config("raylib") then
target("shimera-raylib")
    set_kind("static")
    add_files("src/hosts/RaylibTarget.cpp")
    add_deps("shimera")
    add_packages("raylib", {public = true})
end

if has_config("sdl") then
target("shimera-sdl")
    set_kind("static")
    add_files("src/hosts/SdlTarget.cpp")
    add_deps("shimera")
    add_packages("libsdl3", {public = true})
end

-- examples
target("glfw_example")
    set_kind("binary")
    set_default(true)
    add_files("examples/opengl/OpenGLMain.cpp")
    add_deps("shimera-glfw")
    add_packages("glfw", "stb")
    set_rundir("$(projectdir)")

if has_config("sfml") then
target("sfml_example")
    set_kind("binary")
    add_files("examples/sfml/SfmlMain.cpp")
    add_deps("shimera-sfml")
    set_rundir("$(projectdir)")
end

if has_config("raylib") then
target("raylib_example")
    set_kind("binary")
    add_files("examples/raylib/RaylibMain.cpp")
    add_deps("shimera-raylib")
    set_rundir("$(projectdir)")
end

if has_config("sdl") then
target("sdl_example")
    set_kind("binary")
    add_files("examples/sdl/SdlMain.cpp")
    add_deps("shimera-sdl")
    add_packages("libsdl3_image")
    set_rundir("$(projectdir)")
end

local function has_tests(dir)
    return #os.files(path.join(os.projectdir(), "tests", dir, "**.cpp")) > 0
end

local function enabled_hosts()
    local hosts = {"glfw"}
    for _, host in ipairs({"sfml", "raylib", "sdl"}) do
        if has_config(host) then
            table.insert(hosts, host)
        end
    end
    return hosts
end

if has_tests("unit") then
target("unit-tests")
    set_kind("binary")
    set_default(false)
    add_files("tests/unit/**.cpp", "tests/common/Main.cpp")
    add_includedirs("tests/common")
    add_deps("shimera")
    add_packages("gtest")
end

-- integration and functional: one binary per host, each opening a hidden window
for _, level in ipairs({"integration", "functional"}) do
    if has_tests(level) then
        for _, host in ipairs(enabled_hosts()) do
            target(host .. "-" .. level .. "-tests")
                set_kind("binary")
                set_default(false)
                if os.isfile(path.join(os.projectdir(), "tests", level, "ContextTest.cpp")) then
                    add_files("tests/" .. level .. "/ContextTest.cpp")
                    add_files("tests/" .. level .. "/**.cpp|ContextTest.cpp")
                else
                    add_files("tests/" .. level .. "/**.cpp")
                end
                add_files("tests/common/Main.cpp")
                add_includedirs("tests/common")
                add_deps("shimera-" .. host)
                add_defines("SHIMERA_HOST_" .. host:upper())
                add_packages("gtest")
                if host == "glfw" then
                    add_packages("glfw")
                end
        end
    end
end

if os.isfile(path.join(os.projectdir(), "tests", "resilience", "ResilienceMain.cpp")) then
target("resilience")
    set_kind("binary")
    set_default(false)
    add_files("tests/resilience/ResilienceMain.cpp")
    add_deps("shimera-glfw")
    add_packages("glfw")
end

if has_tests("benchmark") then
    for _, host in ipairs(enabled_hosts()) do
        target(host .. "-benchmarks")
            set_kind("binary")
            set_default(false)
            add_files("tests/benchmark/**.cpp")
            add_includedirs("tests/common")
            add_deps("shimera-" .. host)
            add_defines("SHIMERA_HOST_" .. host:upper())
            add_packages("benchmark", "gtest")
            if host == "glfw" then
                add_packages("glfw")
            end
    end
end
