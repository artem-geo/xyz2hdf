add_executable(geoxyz_hdf5_test)

target_sources(geoxyz_hdf5_test
    PUBLIC test.cpp    
)

target_link_libraries(geoxyz_hdf5_test
    PRIVATE
        geoxyz_hdf5
)