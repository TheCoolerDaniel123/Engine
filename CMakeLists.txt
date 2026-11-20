cmake_minimum_required(VERSION 3.26)
project(Engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# ---------------------------------------------------------------- GLFW
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE)

# ---------------------------------------------------------------- GLM
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    TRUE)

# ---------------------------------------------------------------- GLEW 
set(ONLY_LIBS OFF CACHE BOOL "" FORCE)
set(glew-cmake_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(glew-cmake_BUILD_STATIC ON  CACHE BOOL "" FORCE)
set(glew-cmake_BUILD_MULTI_CONTEXT OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glew
    GIT_REPOSITORY https://github.com/Perlmint/glew-cmake.git
    GIT_TAG        glew-cmake-2.2.0
    GIT_SHALLOW    TRUE)

# ---------------------------------------------------------------- SDL2 / SDL2_mixer (disabled for now)
# To enable: uncomment every block marked "SDL" in this file (4 places).
# set(SDL_SHARED ON  CACHE BOOL "" FORCE)
# set(SDL_STATIC OFF CACHE BOOL "" FORCE)
# set(SDL_TEST   OFF CACHE BOOL "" FORCE)
# FetchContent_Declare(SDL2
#     GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
#     GIT_TAG        release-2.32.8
#     GIT_SHALLOW    TRUE)
#
# set(SDL2MIXER_VENDORED ON  CACHE BOOL "" FORCE)
# set(SDL2MIXER_DEPS_SHARED OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_SAMPLES  OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_INSTALL  OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_CMD      OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_MIDI     OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_MOD      OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_OPUS     OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_FLAC     OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_WAVPACK  OFF CACHE BOOL "" FORCE)
# set(SDL2MIXER_MP3      ON  CACHE BOOL "" FORCE)
# set(SDL2MIXER_VORBIS   STB CACHE STRING "" FORCE)
# FetchContent_Declare(SDL2_mixer
#     GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
#     GIT_TAG        release-2.8.1
#     GIT_SHALLOW    TRUE)

# ---------------------------------------------------------------- Assimp
set(ASSIMP_BUILD_TESTS          OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL              OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT            ON  CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_VIEW    OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES        OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS   OFF CACHE BOOL "" FORCE)
set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)
FetchContent_Declare(assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG        v5.4.3
    GIT_SHALLOW    TRUE)

# SDL: SDL2 and SDL2_mixer must both be shared
# set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
# FetchContent_MakeAvailable(SDL2 SDL2_mixer)
# set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# ---------------------------------------------------------------- Bullet 3
set(BUILD_BULLET2_DEMOS        OFF CACHE BOOL "" FORCE)
set(BUILD_CPU_DEMOS            OFF CACHE BOOL "" FORCE)
set(BUILD_OPENGL3_DEMOS        OFF CACHE BOOL "" FORCE)
set(BUILD_UNIT_TESTS           OFF CACHE BOOL "" FORCE)
set(BUILD_EXTRAS               OFF CACHE BOOL "" FORCE)
set(BUILD_BULLET3              OFF CACHE BOOL "" FORCE)
set(BUILD_PYBULLET             OFF CACHE BOOL "" FORCE)
set(INSTALL_LIBS               OFF CACHE BOOL "" FORCE)
set(USE_GRAPHICAL_BENCHMARK    OFF CACHE BOOL "" FORCE)
set(USE_MSVC_RUNTIME_LIBRARY_DLL ON CACHE BOOL "" FORCE) # match /MD, /MDd
FetchContent_Declare(bullet3
    GIT_REPOSITORY https://github.com/bulletphysics/bullet3.git
    GIT_TAG        3.25
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(glfw glm glew assimp bullet3)

find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------- App
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h)

add_executable(Engine ${ENGINE_SOURCES})

target_include_directories(Engine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party     # stb/stb_image.h
    ${bullet3_SOURCE_DIR}/src
)

target_compile_definitions(Engine PRIVATE
    GLFW_INCLUDE_NONE
    GLEW_STATIC
    $<$<CXX_COMPILER_ID:MSVC>:UNICODE _UNICODE>)

target_link_libraries(Engine PRIVATE
    OpenGL::GL
    glfw
    glm::glm
    libglew_static
    BulletDynamics
    BulletCollision
    LinearMath
    # SDL (disabled for now):
    # SDL2::SDL2
    # SDL2::SDL2main
    # SDL2_mixer::SDL2_mixer
    assimp::assimp)

if(MSVC)
    target_compile_options(Engine PRIVATE /W3 /permissive- /MP)
    set_property(TARGET Engine PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Engine)
else()
    target_compile_options(Engine PRIVATE -Wall -Wextra)
endif()

set_target_properties(Engine PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Engine>")

# Assets are copied on EVERY build, even if the exe itself did not change,
# so edited shaders/textures show up right after F5.
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Engine>/assets
    COMMENT "Copying assets")
add_dependencies(Engine copy_assets)

# SDL: copy runtime DLLs next to the exe (disabled together with SDL; with no DLLs
# the command would have no source files and fail)
# if(WIN32)
#     add_custom_command(TARGET Engine POST_BUILD
#         COMMAND ${CMAKE_COMMAND} -E copy_if_different
#                 $<TARGET_RUNTIME_DLLS:Engine> $<TARGET_FILE_DIR:Engine>
#         COMMAND_EXPAND_LISTS
#         COMMENT "Copying runtime DLLs")
# endif()
