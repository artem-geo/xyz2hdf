# Geosoft XYZ to HDF5
Very simple small library to convert Geosoft XYZ files to HDF5. Nothing special at all, it was written to investigat HDF5 file format, and in particular HighFive library.

## Dependencies

- CMake 3.21 or newer
- A C++23 compiler

HighFive is fetched automatically by CMake at configure time. HDF5 is found from
the system when available; otherwise CMake fetches and builds HDF5 1.14.6 from
source.

On Ubuntu/Debian, installing system HDF5 is still recommended because it avoids a
larger first build:

```sh
sudo apt install libhdf5-dev
```

To require a system HDF5 installation and disable the source fallback:

```sh
cmake --preset debug -DXYZ2HDF_FETCH_MISSING_HDF5=OFF
```

Then configure and build:

```sh
cmake --preset debug
cmake --build --preset debug
```
