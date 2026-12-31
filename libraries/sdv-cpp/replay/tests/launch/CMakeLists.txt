# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
cmake_minimum_required(VERSION 3.31)
project(SDVSBVBridge LANGUAGES CXX)
if(NOT UNIX OR NOT IS_ABSOLUTE "${SYMPHONY_SOURCE}" OR NOT IS_ABSOLUTE "${HiveDB_DIR}")
  message(FATAL_ERROR "Select absolute SYMPHONY_SOURCE and full HiveDB_DIR on Linux or macOS")
endif()
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(selected "${HiveDB_DIR}")
find_package(HiveDB 0.1.0 EXACT CONFIG REQUIRED CONFIGS HiveDBConfig.cmake
  PATHS "${selected}" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
get_target_property(definitions HiveDB::hivedb INTERFACE_COMPILE_DEFINITIONS)
if(NOT HiveDB_CONFIG STREQUAL "${selected}/HiveDBConfig.cmake" OR
   "HIVEDB_READER_ONLY=1" IN_LIST definitions)
  message(FATAL_ERROR "Expected the selected full HiveDB SDK")
endif()
find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
set(BUILD_TESTING OFF)
set(SDV_SYMPHONY_SOURCE_DIR "${SYMPHONY_SOURCE}" CACHE PATH "Provider ABI source" FORCE)
set(SDV_REPLAY_SDK ON)
add_subdirectory("${SYMPHONY_SOURCE}/libraries/sdv-cpp/replay" replay EXCLUDE_FROM_ALL)
add_executable(sdv-sbv-bridge bridge.cpp)
target_link_libraries(sdv-sbv-bridge PRIVATE SDV::replay_sbv SDV::replay_sdk
  HiveDB::hivedb OpenSSL::Crypto)
