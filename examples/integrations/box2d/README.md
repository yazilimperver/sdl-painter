# SDLPainter + Box2D: project template

A starting point for a program that simulates with [Box2D](https://box2d.org)
3.1.1 and draws with SDLPainter. For now it only opens an empty
1280 x 720 window; Esc closes it.

This directory is a **standalone project**. It consumes `sdl_painter` and
`box2d` as Conan packages, the way your own application would. It is not part
of the repository's root build, and the root `conanfile.py` leaves it out of
the SDLPainter package (`"!examples/integrations/*"` in `exports_sources`).

## Files

| File | Contents |
|---|---|
| [`conanfile.txt`](conanfile.txt) | Dependencies: `sdl_painter/1.5.1` and `box2d/3.1.1`. SDL3 and the other libraries come through `sdl_painter`. |
| [`CMakeLists.txt`](CMakeLists.txt) | Target-based setup. `box2d_set_options` sets C++20, turns compiler extensions off and enables warnings; `box2d_add_example` adds an executable. |
| [`01_hello_world.cpp`](01_hello_world.cpp) | An `sdl_painter::Application` subclass that clears the screen and quits on Esc. |

The code is C++20. SDLPainter itself is built as C++17; its headers compile
without warnings as C++20 as well.

## Build

Requirements: Conan 2, CMake 3.21+ and a C++20 compiler. Tested on Windows
with Visual Studio 2022 (MSVC 194), Release. A Linux build has not been tried
yet.

Until SDLPainter is available on Conan Center, create the package once from
the repository root:

```bash
conan create packaging/conan-center/all --version=1.5.1 --build=missing -s compiler.cppstd=17
```

Then, in this directory:

```bash
conan install . --build=missing -s compiler.cppstd=20
cmake --preset conan-default          # Linux: cmake --preset conan-release
cmake --build --preset conan-release
build\Release\01_hello_world.exe      # Linux: ./build/Release/01_hello_world
```

The first `conan install` takes a while: `compiler.cppstd` is part of a C++
package's identity, so SDLPainter is built again for C++20. C libraries such
as Box2D and SDL are not. Always configure this project with the same
setting.

- **Windows:** MSBuild can hit the 260-character path limit; clone the
  repository to a short path.
- **Linux:** if SDL's X11/Wayland development packages are missing, add
  `-c tools.system.package_manager:mode=install -c tools.system.package_manager:sudo=True`
  to both Conan commands.

> **The program does not start because of a missing DLL?** The package in your
> Conan cache was probably created with `conan create .` from the repository
> root. That recipe has the same name and version but builds the SDL chain as
> DLLs on Windows. Run the `conan create` command above again, then repeat the
> install and build.

## Adding your own program

Add a source file and one line to `CMakeLists.txt`:

```cmake
box2d_add_example(my_scene my_scene.cpp)
```

It gets the same C++20 and warning settings, links `sdl_painter::app` (which
brings in the drawing library) and `box2d::box2d`, and on Windows copies any
DLLs it needs next to the executable.

## A note on Box2D versions

Box2D 3.0 is a rewrite with a C API that is not compatible with 2.4. Most
tutorials online are for 2.4: if you see `b2Body*`, `world.CreateBody(...)`
or `b2Fixture`, the code is for the old version. In 3.x you call C functions
and pass ids such as `b2BodyId` by value.
