cmake_minimum_required(VERSION 3.15)
project(ascii-breakcore VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# RtAudio
pkg_check_modules(RTAUDIO REQUIRED rtaudio)

# libsndfile
pkg_check_modules(SNDFILE REQUIRED sndfile)

# ncurses
find_package(Curses REQUIRED)

# nlohmann/json (header-only)
find_package(nlohmann_json 3.0 REQUIRED)

# Source files
set(SOURCES
    src/main.cpp
    src/audio/AudioEngine.cpp
    src/audio/Sample.cpp
    src/ui/TerminalUI.cpp
    src/core/Sequencer.cpp
    src/core/AsciiMapper.cpp
    src/core/PatternSequencer.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${RTAUDIO_INCLUDE_DIRS}
    ${SNDFILE_INCLUDE_DIRS}
    ${CURSES_INCLUDE_DIRS}
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${RTAUDIO_LIBRARIES}
    ${SNDFILE_LIBRARIES}
    ${CURSES_LIBRARIES}
    nlohmann_json::nlohmann_json
)

# Compiler flags
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Wpedantic
    ${RTAUDIO_CFLAGS_OTHER}
    ${SNDFILE_CFLAGS_OTHER}
)

# Link directories
target_link_directories(${PROJECT_NAME} PRIVATE
    ${RTAUDIO_LIBRARY_DIRS}
    ${SNDFILE_LIBRARY_DIRS}
)

# Copy assets and config to build directory
file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/config DESTINATION ${CMAKE_BINARY_DIR})

# Installation rules
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/assets DESTINATION share/${PROJECT_NAME})
install(DIRECTORY ${CMAKE_SOURCE_DIR}/config DESTINATION share/${PROJECT_NAME})

