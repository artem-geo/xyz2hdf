#pragma once

#include <filesystem>

namespace geoxyz_hdf5 {
    void xyz_to_hdf5(const std::filesystem::path& xyz_file, char sep);
    void hdf5_to_xyz(const std::filesystem::path& hdf5_file, char sep);
}