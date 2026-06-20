#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <highfive/highfive.hpp>
#include <map>
#include <vector>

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
            throw std::runtime_error(std::format("Group content problem: {}", e.what()));
        }
    }

    void check_line_metas(HighFive::File& ifile)
    {
        try {
            ifile.getDataSet("/survey/line_metas/ids");
            ifile.getDataSet("/survey/line_metas/idxs");
            ifile.getDataSet("/survey/line_metas/sizes");
        }
        catch(HighFive::Exception& e) {
            throw std::runtime_error(std::format("Line metas content problem: {}", e.what()));
        }
    }

    std::map<std::string, HighFive::DataSet> get_data_map(HighFive::File& ifile)
    {
        try {
            std::map<std::string, HighFive::DataSet> data_map;
            auto group = ifile.getGroup("/survey/data/");
            for (const auto& data_name : group.listObjectNames(HighFive::IndexType::NAME))
                data_map[data_name] = group.getDataSet(data_name);
            return data_map;
        }
        catch (std::exception& e) {
            throw std::runtime_error(std::format("\nError exctracting data map: {}", e.what()));
        }
    }

    std::map<std::string, std::vector<std::string>> get_attr_maps(HighFive::File& ifile,
        const std::string& group_name)
    {
        try {
            std::map<std::string, std::vector<std::string>> date_flights;
            auto group = ifile.getGroup(std::format("/survey/{}/", group_name));
            for (const auto& date : group.listObjectNames(HighFive::IndexType::NAME)) {
                std::vector<std::string> flights;
                group.getDataSet(date).read(flights);
                date_flights[date] = std::move(flights);
            }
            return date_flights;
        }
        catch (std::exception& e) {
            throw std::runtime_error(std::format("\nError extracting {} map: {}", 
                group_name, e.what()));
        }
    }

    std::map<std::string, std::pair<int, int>> get_line_metas(HighFive::File& ifile)
    {
        try {
            std::map<std::string, std::pair<int, int>> line_metas;
            auto group = ifile.getGroup("/survey/line_metas/");
            std::vector<std::string> ids;
            std::vector<int> idxs;
            std::vector<int> sizes;

            group.getDataSet("ids").read(ids);
            group.getDataSet("idxs").read(idxs);
            group.getDataSet("sizes").read(sizes);

            if (ids.size() != idxs.size() || idxs.size() != sizes.size())
                throw std::runtime_error("ids, idxs and sizes datasets should be of equal size");
            for (int i {0}; i < ids.size(); ++i)
                line_metas[ids[i]] = {idxs[i], sizes[i]};
            return line_metas;
        }
        catch (std::exception& e) {
            throw std::runtime_error(std::format("\nError extracting line-metas map: {}", e.what()));
        }
    }

    std::ofstream get_ofile(const std::filesystem::path& hdf5_fpath)
    {
        auto xyz_fpath = hdf5_fpath;
        xyz_fpath.replace_extension("xyz");
        if (std::filesystem::exists(xyz_fpath)) {
            std::string new_filename = xyz_fpath.filename().replace_extension();
            new_filename += "_new.xyz";
            xyz_fpath.replace_filename(new_filename);
        }
        std::ofstream ofile(xyz_fpath, std::ios_base::trunc);
        return ofile;
    }

    void write_headers(const std::map<std::string, HighFive::DataSet>& data_map, 
        std::ofstream& ofile)
    {
        ofile << "/";
        std::for_each(data_map.begin(), data_map.end(), 
            [&](auto& data_entity) 
            {
                ofile << " " << data_entity.first;
            }
        );
        ofile << "\n";
    }

    void fill_xyz(HighFive::File& ifile, 
        const std::map<std::string, HighFive::DataSet>& data_map,
        const std::map<std::string, std::vector<std::string>>& date_flights,
        const std::map<std::string, std::vector<std::string>>& flight_lines,
        const std::map<std::string, std::pair<int, int>>& line_metas,
        std::ofstream& ofile)
    {
        try {
            ofile << "/\n/\n";
            write_headers(data_map, ofile);
        }
        catch(std::exception& e) {
            throw std::runtime_error(std::format("\nError writing to xyz: {}", e.what()));
        }
    }
}

namespace geoxyz_hdf5 {
    void hdf5_to_xyz(const std::filesystem::path& hdf5_fpath)
    {
        H5Eset_auto(H5E_DEFAULT, nullptr, nullptr);

        try {
            if (!std::filesystem::exists(hdf5_fpath))
                throw std::runtime_error(std::format("Error: Input file {} does not exist", hdf5_fpath.filename().c_str()));
            HighFive::File ifile(hdf5_fpath.string(), HighFive::File::ReadOnly);
            check_groups(ifile);
            check_line_metas(ifile);
            auto data_map = get_data_map(ifile);
            auto date_flights = get_attr_maps(ifile, "date_flights");
            auto flight_lines = get_attr_maps(ifile, "flight_lines");
            auto line_metas = get_line_metas(ifile);
            auto ofile = get_ofile(hdf5_fpath);
            fill_xyz(ifile, data_map, date_flights, flight_lines, line_metas, ofile);
        }
        catch (std::exception& e) {
            throw std::runtime_error(e.what());
        }
    }
}