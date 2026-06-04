#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <highfive/highfive.hpp>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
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
    std::vector<std::string> get_tokens(std::ifstream& ifile, char sep) {
        std::string line;
        std::getline(ifile, line, sep);
        return std::move(tokenise(line, sep));
    }
    int get_ncols(std::string line, char sep) {
        std::vector<std::string> columns = tokenise(line, sep);
        return columns.size();
    }
    void parse_line(std::ifstream& ifile, const std::string& line, char sep, int ncols,
        std::string& group_str, HighFive::File& ofile) {
        group_str = std::format("{}/{}", group_str, line);
        while (true) {
            auto position = ifile.tellg();
            auto tokens = get_tokens(ifile, sep);
            if (tokens[0] == "LINE" || tokens[0] == "TIE" ||
                tokens[0] == "FLIGHT" || tokens[0] == "DATE") {
                ifile.seekg(position);
                return;
            } else {
                if (tokens )
            }
        }

    }
    void parse_flight(std::ifstream& ifile, const std::string& flight, char sep, int ncols,
        std::string& group_str, HighFive::File& ofile) {
        group_str = std::format("{}/{}", group_str, flight);
        while (true) {
            auto position = ifile.tellg();
            auto tokens = get_tokens(ifile, sep);
            if (tokens[0] == "LINE" || tokens[0] == "TIE") {
                parse_line(ifile, tokens[1], sep, ncols, group_str, ofile);
            } else if (tokens[0] == "FLIGHT" || tokens[0] == "DATE") {
                // if next FLIGHT or DATE are met get position back and return
                ifile.seekg(position);
                return;
            }
        }
    }
    void parse_date(std::ifstream& ifile, const std::string& date, char sep, int ncols,
        HighFive::File& ofile) {
        std::string group_str = std::format("/survey/{}", date);
        auto position = ifile.tellg();
        std::string line;
        for (std::string line; std::getline(ifile, line);) {
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "FLIGHT") {
                if (tokens.size() == 2)
                    parse_flight(ifile, tokens[1], sep, ncols, group_str, ofile);
            } else if (tokens[0] == "DATE") {
                ifile.seekg()
            }
        }
    }
}

void geoxyz_hdf5::xyz_to_hdf5(const std::string& xyz_spath, char sep) {
    try {
        std::filesystem::path ifpath (xyz_spath);
        std::ifstream ifile(ifpath);
        if (!ifile) {
            throw std::runtime_error(std::format("Can't open file {}", 
                ifpath.filename().string()));
        }
        std::filesystem::path ofile_path = ifpath.replace_extension("hdf5"); 
        HighFive::File ofile(ofile_path, HighFive::File::Truncate);
        ofile.createGroup("/survey");
        std::string line;
        int ncols;
        for (int i {0}; std::getline(ifile, line); ++i) {
            if (i == 0 || i == 1) {
                continue;
            } else if (i == 2) {
                ncols = tokenise(line, sep).size();
                continue;
            }
            auto tokens = tokenise(line, sep);
            if (tokens[0] == "DATE") {
                if (tokens.size() == 2) {
                    parse_date(ifile, tokens[1], sep, ncols, ofile);
                } else {
                    throw Error(ofile,
                        std::runtime_error("DATE line should contain two items only"));
                }
            }
        }
    } catch (std::exception& e) {
        throw std::runtime_error(std::format("Problem opening file: {}",
            e.what()));
    } catch (Error& e) {
        std::filesystem::remove(e.ofile.getPath());
        throw std::runtime_error(std::format("Problem opening file: {}",
            e.error.what()));
    }
}
