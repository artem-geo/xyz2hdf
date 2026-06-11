#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <highfive/highfive.hpp>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
    struct Dataset {
        HighFive::DataSet data;
        int idx;
        int size;
    };
    struct Schema {
        std::map<std::string, std::vector<std::string>> dates;
        std::map<std::string, std::vector<std::string>> flights;
        std::map<std::string, Dataset> columns_meta;
    };
    struct Error {
        HighFive::File ofile;
        std::runtime_error error;
    };
    std::vector<std::string> tokenise(std::string& line, char sep) {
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
    int get_ncols(std::string line, char sep) {
        std::vector<std::string> columns = tokenise(line, sep);
        return columns.size();
    }
    void fill_data_row(std::vector<std::string>& tokens, int ncols,
        std::vector<std::vector<double>>& data) {
        std::vector<double> data_row;
        if (tokens.size() != ncols) {
            return;
        }
        for (auto& token : tokens) {
            double entity_dbl;
            try {
                entity_dbl = std::stod(token);
                data_row.push_back(entity_dbl);
            } catch(std::exception& e) {
                throw std::runtime_error("Problem convering data entity to double");
            }
        }
        data.push_back(data_row);
    }
    void parse_line(std::ifstream& ifile, const std::vector<std::string>& line_attr, 
        char sep, int ncols, HighFive::Group& group) {
        // group_str = std::format("{}/{} {}", group_str, line_attr[0], line_attr[1]);
        // ofile.createGroup(group_str);
        std::streampos position;
        std::string line;
        std::vector<std::vector<double>> data;
        for (int i {0}; position = ifile.tellg(), std::getline(ifile, line); ++i) {
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "LINE" && i == 0) {
                throw Error{group.getFile(),
                    std::runtime_error("LINE can't be followed by another LINE")};
            }
            if ((tokens[0] == "LINE" && i != 0) || tokens[0] == "FLIGHT" ||
                tokens[0] == "DATE") {
                ifile.seekg(position);
                HighFive::DataSetCreateProps props;
                props.add(HighFive::Chunking({data.size() / 2 + 1, 
                                              data[0].size() / 2 + 1}));
                props.add(HighFive::Deflate(5));
                HighFive::DataSet dataset = group.createDataSet<double>(
                    std::format("{} {}", line_attr[0], line_attr[1]), 
                    HighFive::DataSpace({data.size(), data[0].size()}),
                    props);
                dataset.write(data);
                return;
            } else {
                fill_data_row(tokens, ncols, data);
            }
        }

    }
    void parse_flight(std::ifstream& ifile, const std::string& flight, char sep, int ncols,
        std::string group_str, HighFive::File& ofile) {
        group_str = std::format("{}/{}", group_str, flight);
        auto group = ofile.createGroup(group_str);
        std::streampos position;
        std::string line;
        for (int i {0};position = ifile.tellg(), std::getline(ifile, line); ++i) {
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "LINE" || tokens[0] == "TIE") {
                if (tokens.size() == 2) {
                    parse_line(ifile, tokens, sep, ncols, group);
                }
            } else if ((tokens[0] == "FLIGHT" && i != 0) || tokens[0] == "DATE") {
                ifile.seekg(position);
                // if next DATE are met get position back and return
                return;
            } else if (tokens[0] == "FLIGHT" && i == 0) {
                throw Error(ofile, 
                    std::runtime_error("DATE can't be followed by another DATE"));
            }
        }
    }
    void write_date_flights(const std::string& date,
        const std::vector<std::string>& date_flights, HighFive::File& ofile) {
        auto dataset = ofile.createDataSet<std::string>(
            std::format("/survey/date_flighs/{}", date),
            HighFive::DataSpace::From(date_flights)
        );
        dataset.write(date_flights);
    }
    void parse_date(std::ifstream& ifile, const std::string& date, char sep, int ncols,
        Schema& schema, HighFive::File& ofile) {
        // std::string group_str = std::format("/survey/data/{}", date);
        std::vector<std::string> date_flights;
        std::streampos position;
        std::string line;
        for (int i {0}; position = ifile.tellg(), std::getline(ifile, line); ++i) {
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "FLIGHT") {
                if (tokens.size() == 2) {
                    date_flights.push_back(tokens[1]);
                    // parse_flight(ifile, tokens[1], sep, ncols, group_str, ofile);
                }
            } else if ((tokens[0] == "DATE") && i == 0) {
                throw Error(ofile, 
                    std::runtime_error("DATE line can't be followed by another DATE line"));
            } else if ((tokens[0] == "DATE") && i != 0) {
                write_date_flights(date, date_flights, ofile);
                ifile.seekg(position);
                return;
            }
        }
    }
    void create_columns_meta(std::string& line, char sep, 
        Schema& schema, HighFive::File& ofile) {
        auto tokens = tokenise(line, sep);
        HighFive::DataSetCreateProps props;
        props.add(HighFive::Chunking({10'000}));
        props.add(HighFive::Deflate(5));
        HighFive::DataSpace space({0}, {HighFive::DataSpace::UNLIMITED});
        for (auto& token : tokens) {
            auto ds = ofile.createDataSet<double>(std::format("/survey/data/{}", token), 
                    space, props);
            schema.columns_meta[token] = {ds, -1, -1};
        }
    }
    HighFive::File init_hdf5_file(const std::filesystem::path& xyz_file) {
        std::filesystem::path hdf5_file = xyz_file;
        hdf5_file.replace_extension("hdf5");
        HighFive::File ofile(hdf5_file.string(), HighFive::File::Truncate);
        ofile.createGroup("/survey");
        ofile.createGroup("/survey/data");
        ofile.createGroup("/survey/date_flights");
        ofile.createGroup("/survey/flight_lines");
        ofile.createGroup("/survey/line_data_schema");
        return ofile;
    }
}
void geoxyz_hdf5::xyz_to_hdf5(const std::filesystem::path& xyz_file, char sep) {
    try {
        std::ifstream ifile(xyz_file.string());
        if (!ifile) {
            throw std::runtime_error(std::format("Can't open file {}", xyz_file.string()));
        }
        auto ofile = init_hdf5_file(xyz_file);
        Schema schema;
        int ncols;
        std::string line;
        for (int i {0}; std::getline(ifile, line); ++i) {
            if (i == 0 || i == 1) {
                continue;
            } else if (i == 2) {
                create_columns_meta(line, sep, schema, ofile);
                ncols = schema.columns_meta.size();
                continue;
            }
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "DATE") {
                if (tokens.size() == 2) {
                    parse_date(ifile, tokens[1], sep, ncols, schema, ofile);
                } else {
            //         throw Error(ofile,
            //             std::runtime_error("DATE line should contain two items only"));
                }
            }
        }
    } catch (std::exception& e) {
        throw std::runtime_error(std::format("Problem opening file: {}",
            e.what()));
    } catch (Error& e) {
        // std::string ofile_path = e.ofile.getPath();
        // std::filesystem::remove(ofile_path);
        throw std::runtime_error(std::format("Problem opening file: {}",
            e.error.what()));
    }
}
