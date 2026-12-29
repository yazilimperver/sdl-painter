# SDLPainter + Box2D

Example programs that simulate with [Box2D](https://box2d.org) 3.1.1 and draw
with SDLPainter. SDLPainter itself knows nothing about Box2D: this directory
is a **standalone project** that consumes `sdl_painter` as a Conan package,
the way your own application would. It is not part of the repository's root
build, and it is not shipped in the SDLPainter package.

The code is C++20 (`std::format`, `std::span`, designated initializers).
SDLPainter only requires C++17 from its consumers.

## Build

Requirements: Conan 2, CMake 3.21+, and a C++20 compiler with `std::format`
(Visual Studio 2022, GCC 13+). Windows with MSVC 194 is tested, in Release
and Debug. A full build on Linux has not been tried yet.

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
ctest --preset conan-release
```

On Windows the executables are in `build\Release\`, on Linux in
`build/Release/`.

> **The program does not start because of a missing DLL?** The package in your
> Conan cache was probably created with `conan create .` from the repository
> root. That recipe has the same name and version but builds the SDL chain as
> DLLs on Windows. Run the `conan create` command above again, then repeat the
> install and build.

## Examples

### `01_hello_world`

A ground, a pyramid of boxes and a bouncing ball. Physics runs at a fixed
60 Hz; drawing interpolates between the last two physics states, so motion
stays smooth at any frame rate. The shapes are drawn with ordinary `Painter`
calls. **D** overlays Box2D's own debug drawing for comparison.

Two on-screen lines explain what **I** and **D** currently do. With both on, a
fast body shows two slightly offset outlines: the debug drawing is at the
latest physics step, the interpolated one up to one step behind. Turn
interpolation off and they coincide.

| Input | Action |
|---|---|
| Left click | Add a body under the cursor |
| 1 / 2 | Add boxes / circles |
| Space | Pause |
| I | Interpolation on/off |
| D | Box2D debug drawing on/off |
| R | Reset the scene and the camera |

### `02_shapes`

Three scenes drawn entirely by the debug draw adapter: every Box2D shape type
side by side, a terrain made of one closed chain, and a container that fills
with up to 200 random shapes. Bodies turn grey when they fall asleep.

| Input | Action |
|---|---|
| 1 / 2 / 3 | Shapes / chain terrain / rain |
| Space | Drop a random shape; in the rain scene, start or stop the rain |
| B | Bounding boxes on/off |
| C | Contact points on/off |
| P | Pause |
| R | Rebuild the scene |

### `03_joints`

Three scenes built from joints: pendulums (including a double one), a hanging
bridge of 16 hinged planks, and a car with sprung, motor-driven wheels on
hilly ground. The camera follows the car.

| Input | Action |
|---|---|
| 1 / 2 / 3 | Pendulums / bridge / car |
| Space | Bridge: drop a load |
| Left / Right arrow | Car: drive; release to brake |
| B, C, P, R | Same as in `02_shapes` |

In every example the mouse wheel zooms at the cursor, dragging with the right
button pans, and Esc quits. In `02_shapes` and `03_joints` you can also grab
any dynamic body with the left button and drag it.

## How the two libraries meet

The shared code is in [`common/`](common/):

| File | Role |
|---|---|
| [`camera.h`](common/camera.h) | Box2D uses metres with y up, SDLPainter uses pixels with y down. The camera is the only place that converts, including the sign of angles. |
| [`debug_draw.h`](common/debug_draw.h) | Connects the `b2DebugDraw` callbacks to `Painter` calls. |
| [`world.h`](common/world.h), [`body.h`](common/body.h) | `World` owns the Box2D world (RAII). `Body` is a non-owning handle. `CreateBox`, `CreateCircle` and the others take small spec structs. |
| [`joint.h`](common/joint.h) | `CreateHinge` and `CreateWheel`; the hinge takes one world-space pivot instead of two local anchors. |
| [`mouse_dragger.h`](common/mouse_dragger.h) | Drags a body with a Box2D mouse joint (RAII). |
| [`interpolation.h`](common/interpolation.h) | Blends two physics states for drawing. |
| [`scene.h`](common/scene.h) | A selectable scene that owns its world. |
| [`demo_app.h`](common/demo_app.h), [`scene_app.h`](common/scene_app.h) | Application bases: camera, input and on-screen text; scene list and debug drawing. |
| [`system_font.h`](common/system_font.h) | Finds a system font for the on-screen text; without one the examples run without text. |

Two choices worth copying:

- **Convert to pixels on the CPU, do not use `Painter::Scale`.** SDLPainter
  applies the pen width before the transform, so at 50 pixels per metre a
  2-unit pen would become 100 pixels wide.
- **Draw rounded polygons with a thick pen.** A Box2D rounded polygon is a
  core polygon grown by a radius. Stroking the core with a round-join pen of
  twice the radius, then filling it, gives exactly that shape. Capsules are a
  single line with round caps.

## Tests

`box2d_tests` covers the shared code (ownership, unit conversion, shape
creation, joints, dragging, interpolation) and opens no window. The repository's CI checks only
the formatting of this directory; run the tests locally.
