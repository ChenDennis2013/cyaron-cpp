#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "cyaron/cyaron.hpp"

int main() {
    const auto root = std::filesystem::temp_directory_path() / "cyaron_cpp_test";
    std::filesystem::remove_all(root);
    {
        cyaron::IO io({.file_prefix = (root / "cases" / "data").string(), .data_id = 2, .make_dirs = true});
        io.input_writeln(5, std::vector{1, 2, 3});
        io.output_writeln("answer", 42);
        io.flush();
    }
    std::ifstream input(root / "cases" / "data2.in");
    assert(std::string(std::istreambuf_iterator<char>(input), {}) == "5 1 2 3\n");
    std::ifstream output(root / "cases" / "data2.out");
    assert(std::string(std::istreambuf_iterator<char>(output), {}) == "answer 42\n");
    input.close();
    output.close();

    {
        cyaron::IO io(root / "reference.in", root / "reference.out");
        io.input_writeln(123);
        assert(io.output_gen("echo 233") == 0);
    }
    std::ifstream generated_output(root / "reference.out");
    const std::string reference_text(std::istreambuf_iterator<char>(generated_output), {});
    assert(reference_text.starts_with("233"));
    generated_output.close();

    cyaron::Random rng(7);
    assert(rng.string(50, "ab").find_first_not_of("ab") == std::string::npos);
    const auto values = rng.unique_vectors(10, {{0, 4}, {0, 4}});
    assert(values.size() == 10);
    std::set<std::vector<long long>> distinct(values.begin(), values.end());
    assert(distinct.size() == values.size());
    const auto permutation = rng.permutation(1, 8);
    assert(permutation.size() == 8);
    std::filesystem::remove_all(root);
}
