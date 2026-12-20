cmake_minimum_required(VERSION 3.21)

project(Odontary VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ODONTARY_BUILD_TESTS "Build the automated test suite" ON)
option(ODONTARY_WITH_DCMTK "Enable DICOM import (requires DCMTK)" ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Sql)

set(ODONTARY_HAS_DCMTK OFF)
if(ODONTARY_WITH_DCMTK)
    find_package(DCMTK QUIET)
    if(DCMTK_FOUND)
        set(ODONTARY_HAS_DCMTK ON)
    else()
        message(WARNING "DCMTK not found: building without DICOM support")
    endif()
endif()

function(odontary_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_subdirectory(src)
add_subdirectory(app)

if(ODONTARY_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
