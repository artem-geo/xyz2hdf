#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <stdexcept>

void geoxyz_hdf5::xyz_to_hdf5(const std::string& xyz_path) {

    try {
        std::ifstream ifile(xyz_path);
        if (!ifile) {
            throw std::runtime_error(std::format("Can't open file {}", 
                std::filesystem::path(xyz_path).filename().string()));
        }

        
    } catch (std::exception& e) {
        throw std::runtime_error(std::format("Problem opening file: {}",
            e.what()));
    }
}
