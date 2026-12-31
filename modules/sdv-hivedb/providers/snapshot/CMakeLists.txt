# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
cmake_minimum_required(VERSION 3.31)
project(SDVHiveDB VERSION 0.2.0 LANGUAGES CXX)
if(NOT UNIX)
    message(FATAL_ERROR "sdv-hivedb needs POSIX directory descriptors")
endif()

include(cmake/fingerprint.cmake)
if(NOT reader_sha256 STREQUAL "${SDV_READER_SHA256}")
    message(FATAL_ERROR "Missing or mismatched SDV_READER_SHA256 for selected HiveDB install")
endif()
if(TARGET HiveDB::hivedb)
    message(FATAL_ERROR "Refusing a pre-existing HiveDB target")
endif()
set(reader_dir "${HiveDB_DIR}")
find_package(HiveDB 0.1.0 EXACT CONFIG REQUIRED CONFIGS HiveDBConfig.cmake
             PATHS "${reader_dir}" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
get_target_property(definitions HiveDB::hivedb INTERFACE_COMPILE_DEFINITIONS)
get_target_property(archive HiveDB::hivedb IMPORTED_LOCATION_RELEASE)
get_target_property(headers HiveDB::hivedb INTERFACE_INCLUDE_DIRECTORIES)
if(NOT HiveDB_CONFIG STREQUAL "${reader_dir}/HiveDBConfig.cmake" OR
   NOT "HIVEDB_READER_ONLY=1" IN_LIST definitions OR
   NOT archive STREQUAL "${reader_prefix}/lib/libhivedb.a" OR
   NOT headers STREQUAL "${reader_prefix}/include")
    message(FATAL_ERROR "Expected the selected Release reader-only HiveDB install")
endif()

find_package(OpenSSL 3.0 REQUIRED COMPONENTS Crypto)
function(add_provider target)
    add_executable(${target} src/main.cpp src/verify.cpp ${ARGN})
    set_target_properties(${target} PROPERTIES CXX_STANDARD 26 CXX_STANDARD_REQUIRED ON
                          CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES OFF)
    target_compile_definitions(${target} PRIVATE SDV_READER_SHA256="${reader_sha256}")
    target_link_libraries(${target} PRIVATE HiveDB::hivedb OpenSSL::Crypto)
    install(TARGETS ${target} RUNTIME DESTINATION bin)
endfunction()

add_provider(sdv-hivedb)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/reader.sha256" "${reader_sha256}\n")
install(FILES SPEC.md "${CMAKE_CURRENT_BINARY_DIR}/reader.sha256"
        DESTINATION share/sdv-hivedb)
install(FILES examples/ticks.manifest DESTINATION share/sdv-hivedb/examples)
