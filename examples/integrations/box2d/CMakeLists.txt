cmake_minimum_required(VERSION 3.21)
project(sdl_painter_box2d LANGUAGES CXX)

find_package(sdl_painter CONFIG REQUIRED)
find_package(box2d CONFIG REQUIRED)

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

# Bir örnek uygulama ekler: box2d_add_example(<ad> <kaynaklar...>)
function(box2d_add_example name)
  add_executable(${name} ${ARGN})
  box2d_set_options(${name})
  target_link_libraries(${name} PRIVATE sdl_painter::app box2d::box2d)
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
