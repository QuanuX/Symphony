# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
cmake_minimum_required(VERSION 3.31)
project(SymphonySDV VERSION 0.1.0 LANGUAGES CXX)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(SDV_WITH_HIVEDB "Build HiveDB record-store conformance checks" OFF)
add_library(sdv_sdk INTERFACE)
add_library(SDV::sdk ALIAS sdv_sdk)
set_target_properties(sdv_sdk PROPERTIES EXPORT_NAME sdk)
target_compile_features(sdv_sdk INTERFACE cxx_std_26)
target_include_directories(sdv_sdk INTERFACE
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
install(TARGETS sdv_sdk EXPORT SymphonySDVConfig)
install(DIRECTORY include/sdv DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
set(config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/SymphonySDV")
install(EXPORT SymphonySDVConfig NAMESPACE SDV:: DESTINATION "${config_dir}")
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/SymphonySDVConfigVersion.cmake"
  COMPATIBILITY ExactVersion ARCH_INDEPENDENT)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/SymphonySDVConfigVersion.cmake"
  DESTINATION "${config_dir}")

if(BUILD_TESTING)
  set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
  set(CMAKE_CXX_EXTENSIONS OFF)
  add_executable(sdv-conformance tests/conformance.cpp)
  target_link_libraries(sdv-conformance PRIVATE SDV::sdk)
  add_test(NAME sdv-reference COMMAND sdv-conformance)
  if(SDV_WITH_HIVEDB)
    if(NOT UNIX OR NOT IS_ABSOLUTE "${HiveDB_DIR}" OR NOT EXISTS "${HiveDB_DIR}/HiveDBConfig.cmake")
      message(FATAL_ERROR "Select a verified full HiveDB installation with absolute HiveDB_DIR on POSIX")
    endif()
    set(selected "${HiveDB_DIR}")
    find_package(HiveDB 0.1.0 EXACT CONFIG REQUIRED CONFIGS HiveDBConfig.cmake
      PATHS "${selected}" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
    get_target_property(definitions HiveDB::hivedb INTERFACE_COMPILE_DEFINITIONS)
    if(NOT HiveDB_CONFIG STREQUAL "${selected}/HiveDBConfig.cmake" OR
        "HIVEDB_READER_ONLY=1" IN_LIST definitions)
      message(FATAL_ERROR "Expected the selected, full HiveDB installation")
    endif()
    add_executable(sdv-hivedb-conformance tests/records.cpp)
    target_link_libraries(sdv-hivedb-conformance PRIVATE SDV::sdk HiveDB::hivedb)
    add_test(NAME sdv-hivedb-records COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/scratch.sh"
      "$<TARGET_FILE:sdv-hivedb-conformance>")
    set_tests_properties(sdv-hivedb-records PROPERTIES RUN_SERIAL TRUE)
  endif()
endif()
