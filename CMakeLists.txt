cmake_minimum_required(VERSION 3.20)

project(BBStudioOS
    VERSION 1.0.0
    DESCRIPTION "BLACKBOY VFX Pipeline + Financial Intelligence System"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ─── Output directories ───────────────────────────────────────────────────────
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ─── Build type ───────────────────────────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ─── Qt6 ──────────────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    WebSockets
    Sql
    Concurrent
    Charts
    Multimedia
    MultimediaWidgets
    Svg
)

# ─── MongoDB C++ Driver ───────────────────────────────────────────────────────
find_package(mongocxx QUIET)
find_package(bsoncxx QUIET)

if(mongocxx_FOUND AND bsoncxx_FOUND)
    message(STATUS "MongoDB C++ driver found")
    set(HAS_MONGO TRUE)
    add_compile_definitions(BB_HAS_MONGO)
else()
    message(WARNING "MongoDB C++ driver NOT found - using SQLite fallback mode")
    set(HAS_MONGO FALSE)
endif()

# ─── SQLite (bundled fallback / offline cache) ────────────────────────────────
find_package(SQLite3 QUIET)
if(SQLite3_FOUND)
    message(STATUS "SQLite3 found")
else()
    message(STATUS "Using Qt SQLite plugin")
endif()

# ─── Platform detection ───────────────────────────────────────────────────────
if(WIN32)
    message(STATUS "Target: Windows (.exe / .msi)")
    add_compile_definitions(BB_PLATFORM_WINDOWS)
elseif(APPLE)
    message(STATUS "Target: macOS (.dmg / .app)")
    add_compile_definitions(BB_PLATFORM_MACOS)
elseif(ANDROID)
    message(STATUS "Target: Android (.apk)")
    add_compile_definitions(BB_PLATFORM_ANDROID)
elseif(UNIX)
    message(STATUS "Target: Linux (.AppImage / .deb)")
    add_compile_definitions(BB_PLATFORM_LINUX)
endif()

# ─── Sub-projects ─────────────────────────────────────────────────────────────
add_subdirectory(src/shared)
add_subdirectory(src/backend)
add_subdirectory(src/frontend)

# ─── Install rules ────────────────────────────────────────────────────────────
include(deploy/install_rules.cmake OPTIONAL)

message(STATUS "=== BLACKBOY Studio OS Build Configuration ===")
message(STATUS "  Version     : ${PROJECT_VERSION}")
message(STATUS "  Build type  : ${CMAKE_BUILD_TYPE}")
message(STATUS "  Qt version  : ${Qt6_VERSION}")
message(STATUS "  C++ std     : ${CMAKE_CXX_STANDARD}")
message(STATUS "  MongoDB     : ${HAS_MONGO}")
message(STATUS "==============================================")
