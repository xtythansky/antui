# Copyright (c) 2025 AntUI Authors
#
# Licensed under the MIT License. See LICENSE in the project root for details.

cmake_minimum_required(VERSION 3.25)

project(antui VERSION 1.0.0 LANGUAGES CXX)

# C++23 Standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
  add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
  add_compile_options(/W4 /permissive-)
endif()

# Build type
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Options
option(ANTUI_BUILD_EXAMPLES "Build examples" ON)
option(ANTUI_BUILD_TESTS "Build tests" ON)
option(ANTUI_INSTALL "Enable installation" ON)

# Source files
set(ANTUI_SOURCES
  src/terminal.cc
  src/screen.cc
  src/element.cc
  src/event.cc
  src/component.cc
  src/conch.cc
)

# Header files
set(ANTUI_HEADERS
  include/antui/terminal.h
  include/antui/screen.h
  include/antui/element.h
  include/antui/event.h
  include/antui/component.h
  include/antui/conch.h
  include/antui/antui.h
)

# Create library
add_library(antui ${ANTUI_SOURCES})
add_library(antui::antui ALIAS antui)

target_include_directories(antui
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Platform-specific libraries
if(NOT WIN32)
  target_link_libraries(antui PUBLIC pthread)
endif()

target_compile_features(antui PUBLIC cxx_std_23)

# Set library properties
set_target_properties(antui PROPERTIES
  VERSION ${PROJECT_VERSION}
  SOVERSION ${PROJECT_VERSION_MAJOR}
  PUBLIC_HEADER "${ANTUI_HEADERS}"
)

# Examples
if(ANTUI_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

# Tests
if(ANTUI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# Installation
if(ANTUI_INSTALL)
  include(GNUInstallDirs)
  include(CMakePackageConfigHelpers)

  # Install library
  install(TARGETS antui
    EXPORT antui-targets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/antui
  )

  # Install export targets
  install(EXPORT antui-targets
    FILE antui-targets.cmake
    NAMESPACE antui::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/antui
  )

  # Generate config file
  configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/antui-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/antui-config.cmake
    @ONLY
  )

  # Generate version file
  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/antui-config-version.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
  )

  # Install config files
  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/antui-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/antui-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/antui
  )
endif()
