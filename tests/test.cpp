#include <iostream>
#include "geoxyz_hdf5/geoxyz_hdf5.hpp"

int main() {
    std::string fpath = "/home/artem/Dev/geoxyz-hdf5/tests/test1_plan.xyz";
    geoxyz_hdf5::xyz_to_hdf5(fpath, ' ');
}