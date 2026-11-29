cmake_minimum_required(VERSION 3.24)

project(TakeoverReborn
    VERSION 1.1.5 # version number of the original Flash release
    DESCRIPTION "C++ port of the Flash strategy game Take Over"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # for clangd / IDE tooling

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

option(TAKEOVER_BUILD_GAME "Build the game executable (needs SDL3 and OpenGL)" ON)

# Kiln, the engine and the SWF tools (assetpack makes the asset pack), is a
# git submodule.
if(NOT EXISTS ${PROJECT_SOURCE_DIR}/kiln/CMakeLists.txt)
    message(FATAL_ERROR "Kiln is missing. Run ./install-deps.sh, or git submodule update --init.")
endif()

set(KILN_BUILD_ENGINE ${TAKEOVER_BUILD_GAME})
add_subdirectory(kiln)

if(TAKEOVER_BUILD_GAME)
    add_subdirectory(game)
endif()

# --- Release archive: cpack -G TGZ (see tools/package.sh) ----------------------
set(CPACK_GENERATOR TGZ)
set(CPACK_PACKAGE_NAME takeover)
set(CPACK_PACKAGE_VENDOR "Iriysoft, ArmorGames, Doruo")
set(CPACK_PACKAGE_FILE_NAME "takeover-${PROJECT_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_STRIP_FILES ON)
include(CPack)
