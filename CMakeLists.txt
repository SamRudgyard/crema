cmake_minimum_required(VERSION 3.24)
project(Crema)

# Options
option(CREMA_BUILD_TESTS "Build tests" OFF)
option(CREMA_EDITOR "Build the Crema editor" ON)
option(CREMA_BUILD_DEMO "Build the Crema demo application" ${PROJECT_IS_TOP_LEVEL})
option(CREMA_CONSOLE_STDOUT "Route console output to stdout instead of the user interface" OFF)

if (NOT CREMA_EDITOR AND NOT CREMA_CONSOLE_STDOUT)
  message(STATUS "Unable to route console to UI with disabled CREMA_EDITOR. Enabling CREMA_CONSOLE_STDOUT.")
  set(CREMA_CONSOLE_STDOUT ON)
endif()

# Prefer the NEW behavior for FetchContent extraction timestamps
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)

# json already present in your file; keep that
FetchContent_Declare(
  json
  URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)
FetchContent_MakeAvailable(json)

# GLFW
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLM (header only)
FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG 1.0.2
)
FetchContent_MakeAvailable(glm)

# STB (header-only)
FetchContent_Declare(
  stb
  GIT_REPOSITORY https://github.com/nothings/stb.git
  GIT_TAG master
)
FetchContent_MakeAvailable(stb)

# GLAD - fetch and create a small target from the single-source generator output
FetchContent_Declare(
  glad
  GIT_REPOSITORY https://github.com/Dav1dde/glad.git
  GIT_TAG c
)
FetchContent_MakeAvailable(glad)

# The glad repo doesn't always create a CMake target usable by consumers; create one:
add_library(glad STATIC ${glad_SOURCE_DIR}/src/glad.c)
target_include_directories(glad PUBLIC ${glad_SOURCE_DIR}/include)
if(NOT WIN32)
  target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})
endif()

# ImGui
FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG v1.92.4
)
FetchContent_MakeAvailable(imgui)

# Build ImGui as a static lib from the sources we need
set(IMGUI_SRC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
)

add_library(imgui STATIC ${IMGUI_SRC})
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/misc/cpp)
# imgui backends require linking to glfw; use the glfw target from FetchContent
target_link_libraries(imgui PUBLIC glfw)

# ImGuizmo
FetchContent_Declare(
  imguizmo
  GIT_REPOSITORY https://github.com/CedricGuillemet/ImGuizmo.git
  GIT_TAG 1.10
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imguizmo)
target_link_libraries(imguizmo PUBLIC imgui)

# ImPlot (v0.17)
FetchContent_Declare(
  implot
  GIT_REPOSITORY https://github.com/epezent/implot.git
  GIT_TAG v0.17
)
FetchContent_MakeAvailable(implot)

set(IMPLOT_SRC
  ${implot_SOURCE_DIR}/implot.cpp
  ${implot_SOURCE_DIR}/implot_items.cpp
)
add_library(implot STATIC ${IMPLOT_SRC})
target_include_directories(implot PUBLIC ${implot_SOURCE_DIR})
target_link_libraries(implot PUBLIC imgui)

# --- end FetchContent block ---


if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
else()
    if(NOT WIN32)
    endif()
endif()

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
  endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")
endif()

# Set bin directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

# Set source directory
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Recursively find all source files
file(GLOB_RECURSE CPP_SOURCES CONFIGURE_DEPENDS "${SRC_DIR}/*.cpp")
file(GLOB_RECURSE C_SOURCES CONFIGURE_DEPENDS "${SRC_DIR}/*.c")

# Recursively find all header files
file(GLOB_RECURSE HPP_HEADERS CONFIGURE_DEPENDS "${SRC_DIR}/*.hpp")
file(GLOB_RECURSE H_HEADERS CONFIGURE_DEPENDS "${SRC_DIR}/*.h")

# Add all source files to the project
include_directories(${SRC_DIR})

set(ENGINE_SOURCES ${CPP_SOURCES} ${C_SOURCES} ${HPP_HEADERS} ${H_HEADERS})
list(REMOVE_ITEM ENGINE_SOURCES "${SRC_DIR}/main.cpp")

if(NOT CREMA_EDITOR)
  list(FILTER ENGINE_SOURCES EXCLUDE REGEX "/src/core/ui/")
endif()

add_library(crema STATIC ${ENGINE_SOURCES})
add_library(crema::crema ALIAS crema)

target_include_directories(crema PUBLIC ${SRC_DIR} ${stb_SOURCE_DIR})

target_compile_definitions(crema PUBLIC ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_compile_definitions(crema PUBLIC SHADERS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders")

if (CREMA_EDITOR)
  target_compile_definitions(crema PUBLIC CREMA_EDITOR)
endif()
if(CREMA_CONSOLE_STDOUT)
  target_compile_definitions(crema PUBLIC CREMA_CONSOLE_STDOUT)
endif()

target_link_libraries(crema
  PUBLIC
    glfw
    glad
    imgui
    imguizmo
    implot
    glm::glm
    nlohmann_json::nlohmann_json
)

if(CREMA_BUILD_DEMO)
  set(CREMA_APP_TARGET crema_app)
  add_executable(${CREMA_APP_TARGET} ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
  set_target_properties(${CREMA_APP_TARGET} PROPERTIES OUTPUT_NAME ${PROJECT_NAME})
  target_link_libraries(${CREMA_APP_TARGET} PRIVATE crema)
endif()

if(CREMA_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
