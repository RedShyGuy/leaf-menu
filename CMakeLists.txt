# leaf-menu: town, player, shops, house and buildings. A project that uses leaf-menu-framework.
cmake_minimum_required(VERSION 3.24)

# the framework: from the folder beside this one (or -DLEAF_FRAMEWORK=<path>), or else its release from GitHub
set(LEAF_FRAMEWORK_VERSION 1.1.0)
set(LEAF_FRAMEWORK "${CMAKE_CURRENT_SOURCE_DIR}/../leaf-menu-framework" CACHE PATH "Repository of leaf-menu-framework")
if(NOT EXISTS "${LEAF_FRAMEWORK}/framework/cmake/LeafMenu.cmake")
    include(FetchContent)
    FetchContent_Declare(leaf_framework SOURCE_SUBDIR none
        URL "https://github.com/RedShyGuy/leaf-menu-framework/archive/refs/tags/v${LEAF_FRAMEWORK_VERSION}.zip")
    FetchContent_MakeAvailable(leaf_framework)
    set(LEAF_FRAMEWORK "${leaf_framework_SOURCE_DIR}")
endif()
message(STATUS "leaf-menu-framework: ${LEAF_FRAMEWORK}")
set(CMAKE_TOOLCHAIN_FILE "${LEAF_FRAMEWORK}/framework/cmake/toolchains/devkitarm.cmake")
project(leaf-menu VERSION 1.1.1 LANGUAGES CXX ASM)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory("${LEAF_FRAMEWORK}/framework" framework)
leaf_require_framework(${LEAF_FRAMEWORK_VERSION})

# game: headers of the game that the framework does not have
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
leaf_add_menu(leaf-menu
    VERSION ${PROJECT_VERSION}
    SOURCES ${SOURCES}
    INCLUDES src game
    MESSAGES assets/Str/LEAF_MAIN.json
    CONFIG config
    UPDATE_REPOSITORY RedShyGuy/leaf-menu
    UPDATE_KEY config/update_key.pem)
