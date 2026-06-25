# geoxyz-hdf5

`geoxyz-hdf5` is a tiny C++ library that converts Geosoft-style XYZ files to HDF5 and back. The project was supposed to be a test of the HDF5 file format and the [HighFive](https://github.com/highfive-devs/highfive) library for manipulating it.

## Dependencies

- CMake 3.21 or newer
- Ninja, when using the provided presets
- A C++23-capable compiler
- HDF5 C library

CMake fetches HighFive automatically. If an HDF5 system installation is found, it is used. Otherwise, CMake can fetch and build HDF5 1.14.6 from source.

On Ubuntu/Debian, installing HDF5 first is recommended because it avoids a much larger first configure/build:

```sh
sudo apt install libhdf5-dev
```

To require a system HDF5 installation and disable the source fallback:

```sh
cmake --preset debug -DGEOXYZ_HDF5_FETCH_MISSING_HDF5=OFF
```

## Build

Configure and build a debug build:

```sh
cmake --preset debug
cmake --build --preset debug
```

Or build a release configuration:

```sh
cmake --preset release
cmake --build --preset release
```

The main build target is the `geoxyz_hdf5` library. The `tests` directory also builds a small `geoxyz_hdf5_test` executable, currently intended as a manual driver for local experiments with the sample files.

## Expected XYZ Format

The parser expects a whitespace-separated XYZ file with the following structure:

```text
/
/
/ COLUMN1 COLUMN2 COLUMN3 ...
//DATE YYYY/MM/DD
//FLIGHT FFFF
LINE LLLL
 value1 value2 value3 ...
 value1 value2 value3 ...
TIE TTTT
 value1 value2 value3 ...
```

Notes:

- The first two lines are ignored.
- The third line defines channel names.
- Dates are written as `//DATE YYYY/MM/DD`.
- Flights are written as `//FLIGHT <flight-id>`.
- Survey groups are written as `LINE <line-id>` or `TIE <tie-id>`.
- Data rows must contain the same number of values as the header contains channels.
- A date may contain multiple flights, and a flight may contain multiple lines or ties.

See the sample files in `tests/` for concrete examples.

## HDF5 Layout

Converted files use the following hierarchy:

```text
/survey
 /data         Merged channel values for all lines/ties
 /date_flights                 Flight ids belonging to the date, stored as YYYYMMDD
 /flight_lines            Line/tie ids belonging to the flight
 /line_metas
 ids                   Line/tie ids
 idxs                  Start index of each line/tie in /survey/data datasets
 sizes                 Number of rows in each line/tie
```

All channel values are merged by channel under `/survey/data`. To read one line, find its entry in `/survey/line_metas`, then slice each channel dataset from `idxs[i]` for `sizes[i]` values.
