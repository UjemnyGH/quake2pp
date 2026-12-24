cmake_minimum_required(VERSION 4.0)
project(q2pp VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_EXPORT_COMPILE_COMMANDS True)

set(CMAKE_MAKE_PROGRAM Ninja)
set(CMAKE_CXX_COMPILER CACHE FORCE g++)
set(CMAKE_C_COMPILER CACHE FORCE gcc)

find_package(Vulkan REQUIRED)

include(FetchContent)

FetchContent_Declare(
  GLFW
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4
)
FetchContent_MakeAvailable(GLFW)

#FetchContent_Declare(
#  OpenAL
#  GIT_REPOSITORY https://github.com/kcat/openal-soft.git
#  GIT_TAG 1.25.2
#)
#FetchContent_MakeAvailable(OpenAL)

#set(ALSOFT_BUILD_CPP_MODULES OFF CACHE BOOL "" FORCE)

if(UNIX AND NOT APPLE)
  set(SESSION_TYPE $ENV{XDG_SESSION_TYPE})

  if(SESSION_TYPE STREQUAL "wayland")
    add_definitions(
      -DVK_USE_PLATFORM_WAYLAND_KHR
      -DGLFW_EXPOSE_NATIVE_WAYLAND
    )
  elseif(SESSION_TYPE STREQUAL "x11")
    add_definitions(
      -DVK_USE_PLATFORM_XLIB_KHR
      -DGLFW_EXPOSE_NATIVE_X11
    )
  endif()

  message(STATUS "  Building for linux ${SESSION_TYPE}")
else()
  message(STATUS "  Building for windows")
  add_definitions(
    -DVK_USE_PLATFORM_WIN32_KHR
    -DGLFW_EXPOSE_NATIVE_WIN32
  )
endif()

# Debug only
add_library(ProjectOptionsInterface INTERFACE)

target_compile_options(ProjectOptionsInterface INTERFACE
  -g
  -O1

  -fsanitize=address,undefined
  -fsanitize=bounds-strict
  -fsanitize=object-size
  -fsanitize=pointer-overflow
  -fsanitize=float-divide-by-zero
  -fsanitize=float-cast-overflow
  -fsanitize=builtin

  -fsanitize=pointer-compare
  -fsanitize=pointer-subtract

  # Expensive one
  -fanalyzer

  -fstack-protector-strong
  
  -fno-omit-frame-pointer

  -Wall
  -Wextra
  -Wpedantic
  -Werror
  -Wconversion
  -Wsign-conversion
  -Wshadow

  -Wformat=2
  -Wnull-dereference
  -Wduplicated-cond
  -Wlogical-op
)

target_link_options(ProjectOptionsInterface INTERFACE
  -fsanitize=address,undefined
)

set(DBG_POINTER ProjectOptionsInterface)

add_subdirectory(src)

# TODO: Quake 2 modules

set(Q2MOD
  RendererMod
)

set(VENDOR_LIBRARIES
  ${Vulkan_LIBRARIES}
  glfw
  #OpenAL
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  ${Q2MOD}
  ${VENDOR_LIBRARIES}
  ${DBG_POINTER}
)

# 2nd defines, safety check
if(UNIX AND NOT APPLE)
  set(SESSION_TYPE $ENV{XDG_SESSION_TYPE})

  if(SESSION_TYPE STREQUAL "wayland")
    target_compile_definitions(${PROJECT_NAME} PRIVATE
      VK_USE_PLATFORM_WAYLAND_KHR
      GLFW_EXPOSE_NATIVE_WAYLAND
    )
  elseif(SESSION_TYPE STREQUAL "x11")
    target_compile_definitions(${PROJECT_NAME} PRIVATE
      VK_USE_PLATFORM_XLIB_KHR
      GLFW_EXPOSE_NATIVE_X11
    ) 
  endif()
else()
  target_compile_definitions(${PROJECT_NAME} PRIVATE
    VK_USE_PLATFORM_WIN32_KHR
    GLFW_EXPOSE_NATIVE_WIN32
  )
endif()
