# Geosoft XYZ to HDF5
Very simple, small library to convert Geosoft XYZ files to HDF5. Nothing special at all, it was written to investigate the HDF5 file format, and in particular the HighFive library.

## Dependencies

- CMake 3.21 or newer
- A C++23 compiler

HighFive is fetched automatically by CMake at configure time. HDF5 is found in the system when available; otherwise, CMake fetches and builds HDF5 1.14.6 from source.

On Ubuntu/Debian, installing the system HDF5 is still recommended because it avoids a larger first build:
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
## Geosoft XYZ file format

To be read, XYZ files should have the following structure:

Line 1 = /  
Line 2 = /  
Line 3 = / COLUMN1 COLUMN2 ..... etc (column headers separated by spaces)  
Line 4 = /DATE YYYY/MM/DD (where YYYY = year, MM = month, DD = day)  
Line 5 = /FLIGHT FFFF (FFFF = integer flight number)  
Line 6 = /LINE LLLL or /TIE TTTT (LLLL or TTTT = line or tie numbers (floats or integers))  
Line 7 = VALUE1 VALUE2 ..... (data values, #items = #column headers)  
Line ... => structure repeats ()  

A date can contain several FLIGHTS + A flight can contain several LINES.
All entities should be separated by spaces.

## Resultant HDF5 hierarchy

As a result of the conversion, the HDF5 file will have the following structure:

|-/survey  
|----/data -> holds either float or string datasets where all data for a corresponding column are merged together  
|----/date_flights -> holds string datasets containing flights from a certain date  
|----/flight_lines -> holds string datasets containing lines from a certain flight  
|----/line_metas -> holds line meta-information. Contains three datasets' ids (line ids), idxs (line indexes), and size (line sizes).  
If a specific data column needs to be accessed, the user should obtain the index and size of the corresponding line, then slice the data from the datasets in /data.  
