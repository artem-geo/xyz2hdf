#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <highfive/highfive.hpp>

namespace {

}

namespace geoxyz_hdf5 {
    void hdf5_to_xyz(const std::filesystem::path& hdf5_file, char sep)
    {
        try {
            if (!std::filesystem::exists(hdf5_file))
                throw std::runtime_error(std::format("File {} does not exist", hdf5_file.filename().c_str()));
            HighFive::File ifile(hdf5_file.string());
            
        }
        catch (std::exception& e) {
            throw std::runtime_error(std::format("Problem converting hdf5 file: {}", e.what()));
        }
    }
}