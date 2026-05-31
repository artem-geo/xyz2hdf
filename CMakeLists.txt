cmake_minimum_required(VERSION 3.21)

project(xyz2hdf VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)

option(XYZ2HDF_FETCH_MISSING_HDF5 "Fetch and build HDF5 when it is not installed" ON)

find_package(HDF5 COMPONENTS C QUIET)

if(NOT HDF5_FOUND AND XYZ2HDF_FETCH_MISSING_HDF5)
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
        set(_xyz2hdf_had_build_testing ON)
        set(_xyz2hdf_build_testing "${BUILD_TESTING}")
    endif()
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        HDF5
        GIT_REPOSITORY https://github.com/HDFGroup/hdf5.git
        GIT_TAG hdf5_1.14.6
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(HDF5)

    if(_xyz2hdf_had_build_testing)
        set(BUILD_TESTING "${_xyz2hdf_build_testing}" CACHE BOOL "" FORCE)
    else()
        unset(BUILD_TESTING CACHE)
    endif()
    unset(_xyz2hdf_had_build_testing)
    unset(_xyz2hdf_build_testing)

    if(NOT TARGET HDF5::HDF5)
        foreach(_xyz2hdf_hdf5_target
                hdf5-static
                hdf5-shared
                hdf5
                hdf5::hdf5-static
                hdf5::hdf5-shared
                hdf5::hdf5)
            if(TARGET ${_xyz2hdf_hdf5_target})
                add_library(xyz2hdf_fetched_hdf5 INTERFACE)
                target_link_libraries(xyz2hdf_fetched_hdf5 INTERFACE ${_xyz2hdf_hdf5_target})
                add_library(HDF5::HDF5 ALIAS xyz2hdf_fetched_hdf5)
                break()
            endif()
        endforeach()

        if(NOT TARGET HDF5::HDF5)
            message(FATAL_ERROR "Fetched HDF5 did not provide a known C library target")
        endif()

        unset(_xyz2hdf_hdf5_target)
    endif()
elseif(NOT HDF5_FOUND)
    find_package(HDF5 COMPONENTS C REQUIRED)
elseif(NOT TARGET HDF5::HDF5)
    add_library(xyz2hdf_hdf5 INTERFACE)
    target_include_directories(xyz2hdf_hdf5 INTERFACE ${HDF5_INCLUDE_DIRS})
    target_link_libraries(xyz2hdf_hdf5 INTERFACE ${HDF5_LIBRARIES})
    add_library(HDF5::HDF5 ALIAS xyz2hdf_hdf5)
endif()

set(HIGHFIVE_FIND_HDF5 OFF CACHE BOOL "Let xyz2hdf provide the HDF5 target" FORCE)

FetchContent_Declare(
    HighFive
    GIT_REPOSITORY https://github.com/highfive-devs/highfive.git
    GIT_TAG v3.3.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(HighFive)

add_library(xyz2hdf)

target_compile_features(xyz2hdf PUBLIC cxx_std_20)

target_sources(xyz2hdf
    PRIVATE
        src/xyz2hdf.cpp
)

target_include_directories(xyz2hdf
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(xyz2hdf
    PUBLIC
        HighFive::Include
        HDF5::HDF5
)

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
