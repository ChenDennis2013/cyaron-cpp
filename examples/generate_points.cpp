#include <filesystem>
#include <vector>

#include "cyaron/cyaron.hpp"

// Generates five test cases for a problem that reads:
// n
// label
// x1 y1
// x2 y2
// ...
//
// To also create dataN.out, omit disable_output and call, for example:
//     io.output_gen(".\\standard_solution.exe");
int main() {
    cyaron::Random rng(20260805); // Keep this seed to reproduce the same cases.

    for (int case_id = 1; case_id <= 5; ++case_id) {
        cyaron::IO io({
            .file_prefix = "generated/data",
            .data_id = case_id,
            .disable_output = true,
            .make_dirs = true,
        });

        const int n = rng.integer(10, 30);
        const auto label = rng.string({5, 10}, cyaron::alphabet_lower);
        const auto points = rng.unique_vectors(n, {{-100, 100}, {-100, 100}});

        io.input_writeln(n);
        io.input_writeln(label);
        for (const auto& point : points) io.input_writeln(point);
    }
}
