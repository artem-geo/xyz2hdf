#pragma once

#include <string>

namespace geoxyz_hdf5 {
    void xyz_to_hdf5(const std::string& xyz_path, char sep);
    void hdf5_to_xyz(const std::string& hdf5_path);
}