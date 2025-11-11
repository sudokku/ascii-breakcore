cmake_minimum_required(VERSION 3.15)
project(ascii-breakcore VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# miniaudio is header-only (included in src/audio/)

# libsndfile
pkg_check_modules(SNDFILE REQUIRED sndfile)

# aubio
pkg_check_modules(AUBIO REQUIRED aubio)

# ncurses
find_package(Curses REQUIRED)

# nlohmann/json (header-only)
find_package(nlohmann_json 3.0 REQUIRED)

# Source files
set(SOURCES
    src/main.cpp
    src/audio/AudioEngine.cpp
    src/audio/Sample.cpp
    src/audio/TempoDetector.cpp
    src/ui/TerminalUI.cpp
    src/core/Sequencer.cpp
    src/core/AsciiMapper.cpp
    src/core/TrackManager.cpp
    src/core/PartManager.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${SNDFILE_INCLUDE_DIRS}
    ${AUBIO_INCLUDE_DIRS}
    ${CURSES_INCLUDE_DIRS}
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${SNDFILE_LIBRARIES}
    ${AUBIO_LIBRARIES}
    ${CURSES_LIBRARIES}
    nlohmann_json::nlohmann_json
)

# macOS-specific frameworks for miniaudio
if(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework CoreFoundation"
        "-framework CoreAudio"
        "-framework AudioToolbox"
    )
endif()

# Compiler flags
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Wpedantic
    ${SNDFILE_CFLAGS_OTHER}
)

# Link directories
target_link_directories(${PROJECT_NAME} PRIVATE
    ${SNDFILE_LIBRARY_DIRS}
    ${AUBIO_LIBRARY_DIRS}
)

# Copy assets and config to build directory
file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/config DESTINATION ${CMAKE_BINARY_DIR})

# Installation rules
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/assets DESTINATION share/${PROJECT_NAME})
install(DIRECTORY ${CMAKE_SOURCE_DIR}/config DESTINATION share/${PROJECT_NAME})

