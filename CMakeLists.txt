cmake_minimum_required(VERSION 3.11.3)

# Silence CMake deprecation warnings emitted by the vendored thirdparty submodules
# (their old cmake_minimum_required < 3.10 and the CMP0148 OLD policy below). These
# are upstream's to fix; suppress them so our configure output stays clean.
set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)

# Allow building against the older CMakeLists in thirdparty submodules (pugixml,
# googletest) and the io2d package with CMake 4.x, which dropped compatibility
# for cmake_minimum_required < 3.5. Propagates into add_subdirectory() calls.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# The vendored googletest calls the legacy find_package(PythonInterp), removed
# under policy CMP0148 in CMake 3.27+, only to locate Python for its own test
# suite (which we don't build). Set the policy to OLD so the legacy module stays
# available; the submodule then configures and finds Python normally.
if(POLICY CMP0148)
    cmake_policy(SET CMP0148 OLD)
    set(CMAKE_POLICY_DEFAULT_CMP0148 OLD)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

project(OSM_A_star_search)

# Default to a Debug build (-g debug symbols) when no build type is given, so
# gdb/valgrind backtraces show file:line. Override with -DCMAKE_BUILD_TYPE=Release.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Emit build/compile_commands.json so clangd (and other LSP tooling) can resolve
# includes and symbols. Symlinked to the project root for clangd to discover it.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Project Output Paths
set(MAINFOLDER ${PROJECT_SOURCE_DIR})
set(LIBRARY_OUTPUT_PATH "${MAINFOLDER}/lib")

# Locate Project Prerequisites
find_package(io2d REQUIRED)

# Run find_package(Cairo) inside a function so a child scope exists. FindCairo.cmake
# exports CAIRO_PATH via `set(... PARENT_SCOPE)`; without an enclosing scope that
# call warns ("current scope has no parent"). The function body is that parent, so
# the export lands here and we forward the results back to the top level.
function(_find_cairo)
    find_package(Cairo)
    set(CAIRO_FOUND ${CAIRO_FOUND} PARENT_SCOPE)
    set(CAIRO_PATH ${CAIRO_PATH} PARENT_SCOPE)
    set(CAIRO_INCLUDE_DIRS ${CAIRO_INCLUDE_DIRS} PARENT_SCOPE)
    set(CAIRO_LIBRARIES ${CAIRO_LIBRARIES} PARENT_SCOPE)
endfunction()
_find_cairo()

find_package(GraphicsMagick)

# Add Build Targets
set(IO2D_WITHOUT_SAMPLES 1)
set(IO2D_WITHOUT_TESTS 1)
add_subdirectory(thirdparty/pugixml)
add_subdirectory(thirdparty/googletest)

# Find all executables
file(GLOB project_SRCS src/*.cpp src/*.h)

# Add project executable
add_executable(OSM_A_star_search ${project_SRCS})

target_link_libraries(OSM_A_star_search PRIVATE io2d::io2d PUBLIC pugixml)

if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
    target_link_libraries(OSM_A_star_search PUBLIC pthread)
endif()

if(MSVC)
    target_compile_options(
        OSM_A_star_search
        PUBLIC /D_SILENCE_CXX17_ALLOCATOR_VOID_DEPRECATION_WARNING /wd4459
    )
endif()

# Create a library for unit tests
add_library(
    route_planner
    OBJECT
    src/route_planner.cpp
    src/model.cpp
    src/route_model.cpp
)
target_include_directories(route_planner PRIVATE thirdparty/pugixml/src)

# Add testing executable
add_executable(test test/utest_rp_a_star_search.cpp)
target_link_libraries(test gtest_main route_planner pugixml)
add_test(NAME test COMMAND test)
unset(TESTING CACHE)
