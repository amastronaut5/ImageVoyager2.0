# Image Voyager pipeline benchmark

Standalone C++17, OpenCV 4 core/imgproc target. No Qt dependency and no change to the existing Visual Studio GUI solution.

## Build and run

From the repository root, with an OpenCV development installation:

```sh
cmake -S benchmarks -B benchmarks/build -DCMAKE_BUILD_TYPE=Release
cmake --build benchmarks/build --config Release
# Linux/macOS (single-config generator)
./benchmarks/build/bench_pipeline
# Windows (Visual Studio multi-config generator)
# .\\benchmarks\\build\\Release\\bench_pipeline.exe
```

On Windows, pass `-DOpenCV_DIR=C:/opencv/build` (or the directory containing OpenCVConfig.cmake), and ensure the OpenCV DLL directory is in PATH. Use matching compiler/architecture for OpenCV. The executable writes to the benchmark source directory by default. Supply one argument to override the output directory.

Minimal SDK installations can set all three CMake cache options: `BENCH_OPENCV_INCLUDE_DIR`, `BENCH_OPENCV_CORE_LIBRARY`, and `BENCH_OPENCV_IMGPROC_LIBRARY`. Ensure any shared-library dependencies are available at runtime.

## Scope

The standalone State class mirrors the relevant expressions and state transitions in miniproj.cpp rather than calling Qt slots. This keeps Qt and the existing build unchanged; if the GUI algorithms change, update the mirror. Inversion is included although the GUI has no corresponding button. The tests do not measure Qt image conversion/rendering, UI events, file I/O, image preparation, or cleanup.

For each operation at 720p, 1080p, and 4K, the harness performs 20 warmups plus 200 measurements using steady_clock. Every timed edit includes the current-state clone and native transform. Undo/redo are timed with a valid previous/next state. Percentiles are nearest rank; effective FPS is 1000 divided by mean latency, not a measured GUI refresh rate. Seeded 8-bit BGR images and fixed filter parameters make the workload repeatable.

Memory test: freshly loaded 1080p image, 25 consecutive brightness edits (slider 1–25), 25 undo, 25 redo and a branch edit. Logical pixel storage in the two stacks is measured from Mat sizes; it is not a full heap-allocation measurement. Windows/Linux process RSS is also sampled and includes active images, libraries and allocator effects. MB is decimal. Existing history bugs are intentionally not fixed in this benchmark.

Generated files:
- results.json: all 7,200 recorded timings, aggregate statistics and 78 memory samples.
- RESULTS.md: readable results, methodology and source audit.

Results are hardware/build/workload specific. Re-run locally for a machine-specific claim.
