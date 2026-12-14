# cyaron-cpp

A C++20 test-data generator inspired by [CYaRon](https://github.com/luogu-dev/cyaron).

The header-only C++20 library provides file IO, reference-solution execution,
batch output comparison, random strings and regex generation, multidimensional
vectors and range queries, graphs, polygons and math helpers. It builds with
GCC on Linux and MinGW-w64 on Windows.

```cpp
#include <cyaron/cyaron.hpp>

int main() {
    cyaron::Random rng(20260805); // fixed seed: reproducible output
    cyaron::IO io({.file_prefix = "data", .data_id = 1});

    auto order = rng.permutation(1, 100);
    auto points = rng.unique_vectors(20, {{1, 1000}, {1, 1000}});
    io.input_writeln(order);
    for (const auto& point : points) io.input_writeln(point);
}
```

## Build and test

```sh
cmake -S . -B build -DCMAKE_CXX_FLAGS=-O2 -DCMAKE_EXE_LINKER_FLAGS=-static
cmake --build build
ctest --test-dir build --output-on-failure
```

`IO` creates named input/output files and supports `file_prefix`, `data_id`, custom suffixes, output disabling, directory creation, nested standard containers, and content truncation.

`IO::output_gen(command)` runs a reference solution, while its timeout overload returns a `ProcessResult`. `Compare::run` executes a candidate solution with timeout and supports exact, trailing-whitespace, or token-based comparison. See [docs/USAGE.md](docs/USAGE.md).

```cpp
cyaron::IO io({.file_prefix = "data", .data_id = 1});
io.input_writeln(10);
const int status = io.output_gen(".\\standard_solution.exe");
if (status != 0) throw std::runtime_error("standard solution failed");
```

## Example generator

[`examples/generate_points.cpp`](examples/generate_points.cpp) generates five files under `generated/`. Compile and run it directly:

```powershell
g++ -std=c++20 -O2 -static -Iinclude examples/generate_points.cpp -o generate_points.exe
.\generate_points.exe
```

Or add `-DCYARON_BUILD_EXAMPLES=ON` to the CMake configure command and run `build-ninja/generate_points.exe`.
