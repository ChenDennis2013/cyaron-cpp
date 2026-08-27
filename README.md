# cyaron-cpp

A C++20 test-data generator inspired by [CYaRon](https://github.com/luogu-dev/cyaron).

This initial release supplies file IO plus the random helpers that are not conveniently covered by the C++ standard library: reproducible random strings and sentences, unique sampling, shuffled permutations, and unique/repeatable multidimensional vectors.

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
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`IO` creates named input/output files and supports `file_prefix`, `data_id`, custom suffixes, output disabling, directory creation, nested standard containers, and content truncation. Running a reference solution (`output_gen` in Python CYaRon) is intentionally deferred: it needs a robust cross-platform process and timeout API.

`IO::output_gen(command)` is available for the common workflow: it runs `command` through the platform shell, redirects the generated `.in` file to its standard input, and writes standard output into the matching `.out` file. It returns the command's platform exit status.

```cpp
cyaron::IO io({.file_prefix = "data", .data_id = 1});
io.input_writeln(10);
const int status = io.output_gen(".\\standard_solution.exe");
if (status != 0) throw std::runtime_error("standard solution failed");
```

## Example generator

[`examples/generate_points.cpp`](examples/generate_points.cpp) generates five files under `generated/`. Compile and run it directly:

```powershell
clang++ -std=c++20 -Iinclude examples/generate_points.cpp -o generate_points.exe
.\generate_points.exe
```

Or add `-DCYARON_BUILD_EXAMPLES=ON` to the CMake configure command and run `build-ninja/generate_points.exe`.
