cmake_minimum_required(VERSION 3.21)

project(geoxyz_hdf5 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

option(GEOXYZ_HDF5_FETCH_MISSING_HDF5 "Fetch and build HDF5 when it is not installed" ON)

find_package(HDF5 COMPONENTS C QUIET)

if(NOT HDF5_FOUND AND GEOXYZ_HDF5_FETCH_MISSING_HDF5)
    message(STATUS "System HDF5 not found; fetching HDF5 from source")

    set(HDF5_EXTERNALLY_CONFIGURED ON CACHE BOOL "" FORCE)
    set(HDF5_BUILD_CPP_LIB OFF CACHE BOOL "" FORCE)
    set(HDF5_BUILD_DOC OFF CACHE BOOL "" FORCE)
    set(HDF5_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(HDF5_BUILD_FORTRAN OFF CACHE BOOL "" FORCE)
    set(HDF5_BUILD_HL_LIB OFF CACHE BOOL "" FORCE)
    set(HDF5_BUILD_JAVA OFF CACHE BOOL "" FORCE)
    set(HDF5_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
    set(HDF5_ENABLE_PLUGIN_SUPPORT OFF CACHE BOOL "" FORCE)
    set(HDF5_ENABLE_SZIP_SUPPORT OFF CACHE BOOL "" FORCE)
    set(HDF5_ENABLE_Z_LIB_SUPPORT OFF CACHE BOOL "" FORCE)

    if(DEFINED BUILD_TESTING)
        set(_geoxyz_hdf5_had_build_testing ON)
        set(_geoxyz_hdf5_build_testing "${BUILD_TESTING}")
    endif()
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        HDF5
        GIT_REPOSITORY https://github.com/HDFGroup/hdf5.git
        GIT_TAG hdf5_1.14.6
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(HDF5)

    if(_geoxyz_hdf5_had_build_testing)
        set(BUILD_TESTING "${_geoxyz_hdf5_build_testing}" CACHE BOOL "" FORCE)
    else()
        unset(BUILD_TESTING CACHE)
    endif()
    unset(_geoxyz_hdf5_had_build_testing)
    unset(_geoxyz_hdf5_build_testing)

    if(NOT TARGET HDF5::HDF5)
        foreach(_geoxyz_hdf5_hdf5_target
                hdf5-static
                hdf5-shared
                hdf5
                hdf5::hdf5-static
                hdf5::hdf5-shared
                hdf5::hdf5)
            if(TARGET ${_geoxyz_hdf5_hdf5_target})
                add_library(geoxyz_hdf5_fetched_hdf5 INTERFACE)
                target_link_libraries(geoxyz_hdf5_fetched_hdf5 INTERFACE ${_geoxyz_hdf5_hdf5_target})
                add_library(HDF5::HDF5 ALIAS geoxyz_hdf5_fetched_hdf5)
                break()
            endif()
        endforeach()

        if(NOT TARGET HDF5::HDF5)
            message(FATAL_ERROR "Fetched HDF5 did not provide a known C library target")
        endif()

        unset(_geoxyz_hdf5_hdf5_target)
    endif()
elseif(NOT HDF5_FOUND)
    find_package(HDF5 COMPONENTS C REQUIRED)
elseif(NOT TARGET HDF5::HDF5)
    add_library(geoxyz_hdf5_hdf5 INTERFACE)
    target_include_directories(geoxyz_hdf5_hdf5 INTERFACE ${HDF5_INCLUDE_DIRS})
    target_link_libraries(geoxyz_hdf5_hdf5 INTERFACE ${HDF5_LIBRARIES})
    add_library(HDF5::HDF5 ALIAS geoxyz_hdf5_hdf5)
endif()

set(HIGHFIVE_FIND_HDF5 OFF CACHE BOOL "Let geoxyz_hdf5 provide the HDF5 target" FORCE)

FetchContent_Declare(
    HighFive
    GIT_REPOSITORY https://github.com/highfive-devs/highfive.git
    GIT_TAG v3.3.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(HighFive)

add_library(geoxyz_hdf5)

target_compile_features(geoxyz_hdf5 PUBLIC cxx_std_23)

target_sources(geoxyz_hdf5
    PRIVATE
        src/xyz_to_hdf5.cpp
        src/hdf5_to_xyz.cpp
)

target_include_directories(geoxyz_hdf5
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(geoxyz_hdf5
    PUBLIC
        HighFive::Include
        HDF5::HDF5
)

add_subdirectory(tests)
# include(CTest)

# if(BUILD_TESTING)
#     add_executable(agpqc_tests
#         tests/io_tests.cpp
#     )

#     target_link_libraries(agpqc_tests
#         PRIVATE agpqc
#     )

#     add_test(NAME agpqc.io COMMAND agpqc_tests)
# endif()
