cmake_minimum_required(VERSION 3.21)
project(ApocalypseHook CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "ViceHook plugins are x64 only")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(VICEHOOK_SDK "${CMAKE_SOURCE_DIR}/SDK" CACHE PATH "ViceHook SDK folder (inc/ and lib/)")

add_library(ApocalypseHook SHARED src/plugin.cpp)
set_target_properties(ApocalypseHook PROPERTIES SUFFIX ".asi")
target_include_directories(ApocalypseHook PRIVATE "${VICEHOOK_SDK}/inc" "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(ApocalypseHook PRIVATE "${VICEHOOK_SDK}/lib/ViceHook.lib" user32)
target_compile_definitions(ApocalypseHook PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
  target_compile_options(ApocalypseHook PRIVATE /W4 /utf-8)
else()
  target_compile_options(ApocalypseHook PRIVATE -Wall -Wextra -Wno-class-memaccess -Wno-cast-function-type)
endif()
