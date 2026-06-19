#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <highfive/highfive.hpp>

namespace {
    void check_groups(HighFive::File& ifile)
    {
        try {
            ifile.getGroup("/survey/");
            ifile.getGroup("/survey/data/");
            ifile.getGroup("/survey/date_flights/");
            ifile.getGroup("/survey/flight_lines/");
            ifile.getGroup("/survey/line_metas/");
        }
        catch(HighFive::Exception& e) {
            std::cout << "HDF5 group problem: ";
            std::cout << e.what() << std::endl;
        }
    }
}

namespace geoxyz_hdf5 {
    void hdf5_to_xyz(const std::filesystem::path& hdf5_file, char sep)
    {
        H5Eset_auto(H5E_DEFAULT, nullptr, nullptr);

        try {
            if (!std::filesystem::exists(hdf5_file))
                throw std::runtime_error(std::format("File {} does not exist", hdf5_file.filename().c_str()));
            HighFive::File ifile(hdf5_file.string(), HighFive::File::ReadOnly);
            check_groups(ifile);
            
        }
        catch (std::exception& e) {
            throw std::runtime_error(std::format("Problem converting hdf5 file: {}", e.what()));
        }
    }
}