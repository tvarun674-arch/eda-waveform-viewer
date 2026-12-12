# EDA Waveform Explorer

C++17 and Qt6 independent educational waveform viewer.

## Build
Install cmake, g++ and qt6-base-dev on Ubuntu. Run `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, `cmake --build build`, then `ctest --test-dir build --output-on-failure`.

## Usage
Launch `./build/eda_tool`, open a VCD, filter hierarchical signal names, Ctrl-wheel to zoom, Shift-wheel to pan, and wheel to scroll. Fit resets the time window.

## Architecture
Token parser, per-signal sorted event vectors, binary-search lookup, visible-row rendering and pixel sampling. Multiple transitions within a pixel are marked in amber. Parsing currently loads events into memory; disk-backed lazy loading remains future work. Bus values are parsed but not individually labeled. Time is expressed in raw VCD ticks.

## Benchmark
`./build/eda_tool --benchmark` measures construction of one million synthetic events and 100,000 lookups. CI uploads benchmark.csv. This is not a GUI frame-rate or memory benchmark.

## Tests
Parser hierarchy, scalar and vector values, timestamp lookup boundaries and nonmonotonic timestamp rejection. No claim of complete VCD standard compliance or Siemens affiliation.
