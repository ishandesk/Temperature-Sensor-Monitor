# Temperature Sensor Monitor (C++) — Simulated

Hardware-free **C++** project that simulates a temperature sensor, logs readings to CSV, and renders a **proof SVG plot** — no external graphics library required.

## Features
- Configurable sampling: `--samples`, `--interval`
- Temperature model with **drift + Gaussian noise**
- CSV log: `data/readings.csv`
- Auto-generated **SVG chart**: `images/temperature_plot.svg` (alert band shown)
- Simple CLI (no dependencies beyond C++17)

## Build (CMake)
```bash
mkdir build && cd build
cmake ..
cmake --build . -j
```

## Run
```bash
./temp_monitor --samples 30 --interval 0.05 --alert-low 22 --alert-high 32 --seed 11
```

Outputs:
- `data/readings.csv`
- `images/temperature_plot.svg`

## Example (what you'll see)
```
[INFO] Starting monitor: samples=25 interval=0.04s bounds=(20,35) degC alerts=(21,33) degC
[000] 2025-08-26T17:05:06  temp=26.28 C  status=OK
...
[INFO] CSV saved -> data/readings.csv
[INFO] Plot saved -> images/temperature_plot.svg
```

## Project Structure
```
temperature-sensor-monitor-cpp/
├── CMakeLists.txt
├── README.md
├── src/
│   └── main.cpp
├── data/                 # generated
└── images/               # generated
```

## Resume bullets
- Built a **C++ temperature monitor** that simulates sensor readings (drift + noise), logs to CSV, and **auto-renders an SVG trend plot** without external libs.
- Implemented CLI with configurable thresholds and **alert band** visualization; demonstrates embedded monitoring concepts without hardware.
- Clean, portable **C++17** code with CMake build system.
