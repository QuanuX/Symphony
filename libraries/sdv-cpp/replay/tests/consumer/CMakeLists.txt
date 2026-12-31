# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
cmake_minimum_required(VERSION 3.31)
project(SDVReplayConsumer LANGUAGES CXX)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
find_package(SymphonySDVReplay 0.1.0 EXACT REQUIRED CONFIG)
add_executable(consume ../../examples/late.cpp)
target_link_libraries(consume PRIVATE SDV::replay)
enable_testing()
add_test(NAME sdv_replay_installed_example COMMAND consume)
