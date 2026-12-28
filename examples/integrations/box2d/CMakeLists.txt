cmake_minimum_required(VERSION 3.21)
project(sdl_painter_box2d LANGUAGES CXX)

# Bu proje SDLPainter'ı dışarıdan bir kullanıcı gibi tüketir: kök build'e
# girmez, bağımlılıkları kendi conanfile.txt'sinden gelir.
find_package(sdl_painter CONFIG REQUIRED)
find_package(box2d CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)

# Bütün hedeflerde ortak ayarlar: C++20, derleyici uzantıları kapalı, uyarılar.
function(box2d_set_options target)
  target_compile_features(${target} PRIVATE cxx_std_20)
  set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

# Örneklerin ortak kodu: Box2D sarmalayıcıları (bölüm 1'den itibaren).
add_library(box2d_common STATIC
  common/body.cpp
  common/debug_draw.cpp
  common/demo_app.cpp
  common/joint.cpp
  common/mouse_dragger.cpp
  common/scene_app.cpp
  common/system_font.cpp
  common/world.cpp)
box2d_set_options(box2d_common)
target_include_directories(box2d_common PUBLIC common)
target_link_libraries(box2d_common PUBLIC box2d::box2d sdl_painter::app)

# Bir örnek uygulama ekler: box2d_add_example(<ad> <kaynaklar...>)
function(box2d_add_example name)
  add_executable(${name} ${ARGN})
  box2d_set_options(${name})
  target_link_libraries(${name} PRIVATE box2d_common)
  # Windows: bağlanılan DLL'leri exe'nin yanına kopyala. Varsayılan statik
  # paketlerde liste boştur, bir şey kopyalanmaz.
  if(WIN32)
    add_custom_command(TARGET ${name} POST_BUILD
      COMMAND "$<$<BOOL:$<TARGET_RUNTIME_DLLS:${name}>>:${CMAKE_COMMAND};-E;copy_if_different;$<TARGET_RUNTIME_DLLS:${name}>;$<TARGET_FILE_DIR:${name}>>"
      COMMAND_EXPAND_LISTS
      VERBATIM)
  endif()
endfunction()

box2d_add_example(01_hello_world 01_hello_world.cpp)
box2d_add_example(02_shapes 02_shapes.cpp)
box2d_add_example(03_joints 03_joints.cpp)

# Birim testleri: pencere açmaz, CTest ile koşar.
enable_testing()
add_executable(box2d_tests
  tests/body_test.cpp
  tests/camera_test.cpp
  tests/debug_draw_test.cpp
  tests/interpolation_test.cpp
  tests/joint_test.cpp
  tests/mouse_dragger_test.cpp
  tests/scene_test.cpp
  tests/world_test.cpp)
box2d_set_options(box2d_tests)
target_link_libraries(box2d_tests PRIVATE box2d_common GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(box2d_tests)
