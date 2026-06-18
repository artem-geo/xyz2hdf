#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <highfive/highfive.hpp>
#include <map>
#include <sstream>
#include <stdexcept>
#include <variant>
#include <vector>

namespace {
    struct LineMetas {
        std::vector<std::string> ids;
        std::vector<int> idxs;
        std::vector<int> sizes;
    };

    struct ChannelData {
        std::map<std::string, std::vector<double>> ddata;
        std::map<std::string, std::vector<std::string>> sdata;
    };

    struct Datasets {
        bool is_initialised {false};
        std::map<std::string, HighFive::DataSet> datasets;
    };

    std::vector<std::string> tokenise(std::string& line, char sep) 
    {
        line.erase(std::remove(line.begin(), line.end(), '/'), line.end());
        line.erase(std::remove(line.begin(), line.end(), '\n'), line.end());
        line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());
        
        std::vector<std::string> tokens;
        std::string token;
        std::stringstream ss(line);
        while (std::getline(ss, token, sep)) {
            if (!token.empty())
                tokens.push_back(token);
        }
        return std::move(tokens);
    }

    void write_channel_data(const std::vector<std::string>& tokens, const std::map<std::string, HighFive::DataType>& datatypes,
        ChannelData& channel_data)
    {
        int i {0};
        for (const auto& [channel, datatype] : datatypes) {
            if (datatype == HighFive::AtomicType<double>() || datatype == HighFive::AtomicType<float>())
                channel_data.ddata[channel].push_back(std::stod(tokens[i]));
            else
                channel_data.sdata[channel].push_back(tokens[i]);
            ++i;
        }
    }

    std::vector<std::string> get_channel_names(const Datasets& datasets)
    {
        std::vector<std::string> channels;
        for (const auto& [channel_name, ds] : datasets.datasets)
            channels.push_back(channel_name);
        return channels;
    }

    void init_channel_data(const std::map<std::string, HighFive::DataType>& datatypes,
        ChannelData& channel_data)
    {
        for (const auto& [channel, datatype] : datatypes) {
            if (datatype == HighFive::AtomicType<double>() || datatype == HighFive::AtomicType<float>())
                channel_data.ddata[channel] = std::vector<double>();
            else
                channel_data.sdata[channel] = std::vector<std::string>();
        }
    }

    std::map<std::string, HighFive::DataType> get_datatypes(const Datasets& datasets)
    {
        std::map<std::string, HighFive::DataType> datatypes;
        for (const auto& [channel, dataset] : datasets.datasets)
            datatypes[channel] = dataset.getDataType();
        return datatypes;
    }

    void set_dataset_types(const std::vector<std::string>& tokens, Datasets& datasets, 
        HighFive::File& ofile) 
    {
        HighFive::DataSetCreateProps props;
        props.add(HighFive::Chunking({10'000}));
        props.add(HighFive::Deflate(5));
        HighFive::DataSpace space({0}, {HighFive::DataSpace::UNLIMITED});
        
        std::vector<std::string> channels = get_channel_names(datasets);
        std::map<std::string, HighFive::DataType> datatypes;

        for (int i {0}; i < channels.size(); ++i) {
            try {
                double token_d = std::stod(tokens[i]);
                datasets.datasets[channels[i]] = ofile.createDataSet<double>(
                    std::format("/survey/data/{}", channels[i]), space, props
                );
            } 
            catch (std::exception& e) {
                datasets.datasets[channels[i]] = ofile.createDataSet<std::string>(
                    std::format("/survey/data/{}", channels[i]), space, props
                );
            }
        }
        datasets.is_initialised = true;
    }

    void write_data(const std::string& line_id, const ChannelData& channel_data, 
        Datasets& datasets, LineMetas& line_metas)
    {
        bool first_pass {true};
        for (const auto& [channel, data] : channel_data.ddata) {
            auto& ds = datasets.datasets.at(channel);
            auto old_size = ds.getDimensions()[0];
            auto new_size = old_size + data.size();
            ds.resize({new_size});
            ds.select({old_size}, {data.size()}).write(data);
            if (first_pass) {
                line_metas.ids.push_back(line_id);
                if (old_size == 0)
                    line_metas.idxs.push_back(old_size);
                else
                    line_metas.idxs.push_back(old_size);
                line_metas.sizes.push_back(data.size());
                first_pass = false;
            }
        }
        for (const auto& [channel, data] : channel_data.sdata) {
            auto& ds = datasets.datasets.at(channel);
            auto old_size = ds.getDimensions()[0];
            auto new_size = old_size + data.size();
            ds.resize({new_size});
            ds.select({old_size}, {data.size()}).write(data);
        }
    }

    void parse_line(std::ifstream& ifile, const std::string& line_id, 
        char sep, int ncols, HighFive::File& ofile, LineMetas& line_metas,
        Datasets& datasets) 
    {
        std::streampos position;
        std::string line;
        std::map<std::string, HighFive::DataType> datatypes;
        ChannelData channel_data;

        for (int i {0}; position = ifile.tellg(), std::getline(ifile, line); ++i) {
            auto tokens = tokenise(line, sep);
            if ((tokens[0] == "LINE" || tokens[0] == "TIE") && i == 0)
                std::runtime_error("LINE can't be followed by another LINE");
            if (((tokens[0] == "LINE" || tokens[0] == "TIE") && i != 0) || tokens[0] == "FLIGHT" || tokens[0] == "DATE") {
                ifile.seekg(position);
                write_data(line_id, channel_data, datasets, line_metas);
                return;
            } else {
                if (tokens.size() == ncols) {
                    if (i == 0) {
                        if (!datasets.is_initialised)
                            set_dataset_types(tokens, datasets, ofile);
                        datatypes = get_datatypes(datasets);
                        init_channel_data(datatypes, channel_data);
                    }
                    write_channel_data(tokens, datatypes, channel_data);
                }
            }
        }
        write_data(line_id, channel_data, datasets, line_metas);
    }

    void write_vector(const std::string& dataset_name, const std::string& group_name,
        const std::vector<std::string>& data_instances, HighFive::File& ofile) 
    {
        auto dataset = ofile.createDataSet<std::string>(
            std::format("{}/{}", group_name, dataset_name),
            HighFive::DataSpace::From(data_instances)
        );
        dataset.write(data_instances);
    }

    void parse_flight(std::ifstream& ifile, const std::string& flight, char sep, int ncols,
        HighFive::File& ofile, LineMetas& line_metas, Datasets& datasets) 
    {
        std::vector<std::string> flight_lines;
        std::streampos position;
        std::string line;
        for (int i {0}; position = ifile.tellg(), std::getline(ifile, line); ++i) {
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "FLIGHT" && i == 0)
                throw std::runtime_error("FLIGHT line can't be followed by another FLIGHT line");
            if (tokens[0] == "LINE" || tokens[0] == "TIE") {
                if (tokens.size() == 2) {
                    flight_lines.push_back(line);
                    parse_line(ifile, line, sep, ncols, ofile, line_metas, datasets);
                } 
                else
                    std::runtime_error("LINE/TIE line should contain two items only");
            } 
            else if ((tokens[0] == "FLIGHT" && i != 0) || tokens[0] == "DATE") {
                write_vector(flight, "/survey/flight_lines", flight_lines, ofile);
                ifile.seekg(position);
                return;
            }
        }
        write_vector(flight, "/survey/flight_lines", flight_lines, ofile);
    }

    void parse_date(std::ifstream& ifile, const std::string& date, char sep, int ncols,
        HighFive::File& ofile, LineMetas& line_metas, Datasets& datasets) 
    {
        std::vector<std::string> date_flights;
        std::streampos position;
        std::string line;
        for (int i {0}; position = ifile.tellg(), std::getline(ifile, line); ++i) {
            auto tokens = tokenise(line, sep);
            if ((tokens[0] == "DATE") && i == 0)
                std::runtime_error("DATE line can't be followed by another DATE line");
            if (tokens[0] == "FLIGHT") {
                if (tokens.size() == 2) {
                    date_flights.push_back(tokens[1]);
                    parse_flight(ifile, tokens[1], sep, ncols, ofile, line_metas, datasets);
                } 
                else
                    throw std::runtime_error("FLIGHT line should contain two items only");
            } 
            else if ((tokens[0] == "DATE") && i != 0) {
                write_vector(date, "/survey/date_flights", date_flights, ofile);
                ifile.seekg(position);
                return;
            }
        }
        write_vector(date, "/survey/date_flights", date_flights, ofile);
    }

    void init_datasets(const std::vector<std::string>& tokens, Datasets& datasets) 
    {
        for (const auto& token : tokens)
            datasets.datasets[token] = HighFive::DataSet();
    }

    HighFive::File init_hdf5_file(const std::filesystem::path& xyz_file) 
    {
        std::filesystem::path hdf5_file = xyz_file;
        hdf5_file.replace_extension("hdf5");
        HighFive::File ofile(hdf5_file.string(), HighFive::File::Truncate);
        ofile.createGroup("/survey");
        ofile.createGroup("/survey/data");
        ofile.createGroup("/survey/date_flights");
        ofile.createGroup("/survey/flight_lines");
        ofile.createGroup("/survey/line_metas");
        return ofile;
    }

    void write_line_metas(const LineMetas& line_metas, HighFive::File& ofile)
    {
        HighFive::DataSetCreateProps props;
        
        auto ids = ofile.createDataSet<std::string>("/survey/line_metas/ids", HighFive::DataSpace::From(line_metas.ids), props);
        ids.write(line_metas.ids);
        auto idxs = ofile.createDataSet<int>("/survey/line_metas/idxs", HighFive::DataSpace::From(line_metas.idxs), props);
        idxs.write(line_metas.idxs);
        auto sizes = ofile.createDataSet<int>("/survey/line_metas/sizes", HighFive::DataSpace::From(line_metas.sizes), props);
        sizes.write(line_metas.sizes);
    }
}

void geoxyz_hdf5::xyz_to_hdf5(const std::filesystem::path& xyz_file, char sep) 
{
    try {
        std::ifstream ifile(xyz_file.string());
        if (!ifile)
            throw std::runtime_error(std::format("Can't open file {}", xyz_file.string()));
        auto ofile = init_hdf5_file(xyz_file);
        int ncols;
        std::string line;
        LineMetas line_metas;
        Datasets datasets;
        for (int i {0}; std::getline(ifile, line); ++i) {
            if (i == 0 || i == 1)
                continue;
            else if (i == 2) { // column headers line
                auto tokens = tokenise(line, sep);
                init_datasets(tokens, datasets);
                ncols = tokens.size();
                continue;
            }
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "DATE") {
                if (tokens.size() == 2)
                    parse_date(ifile, tokens[1], sep, ncols, ofile, line_metas, datasets);
                else
                    std::runtime_error("DATE line should contain two items only");
            }
        }
        write_line_metas(line_metas, ofile);
    } 
    catch (std::exception& e) {
        throw std::runtime_error(std::format("Problem converting xyz file: {}", e.what()));
    }
}
