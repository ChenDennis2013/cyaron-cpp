#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "cyaron/process.hpp"

namespace cyaron {

enum class CompareMode { exact, trim_trailing_whitespace, tokens };

struct CompareResult {
    bool accepted = false;
    bool timed_out = false;
    int exit_code = -1;
    std::filesystem::path output_file;
};

class Compare {
public:
    static CompareResult run(const std::filesystem::path& input,
                             const std::filesystem::path& expected,
                             const std::string& command,
                             const std::filesystem::path& actual,
                             CompareMode mode = CompareMode::tokens,
                             std::optional<std::chrono::milliseconds> timeout = std::nullopt) {
        const auto process = detail::run_process(command, input, actual, timeout);
        CompareResult result{false, process.timed_out, process.exit_code, actual};
        if (process.timed_out || process.exit_code != 0) return result;
        result.accepted = normalize(read_file(expected), mode) == normalize(read_file(actual), mode);
        return result;
    }

    static bool equal(const std::filesystem::path& expected,
                      const std::filesystem::path& actual,
                      CompareMode mode = CompareMode::tokens) {
        return normalize(read_file(expected), mode) == normalize(read_file(actual), mode);
    }

private:
    static std::string read_file(const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        if (!stream) throw std::runtime_error("cannot read comparison file: " + path.string());
        return {std::istreambuf_iterator<char>(stream), {}};
    }

    static std::string normalize(std::string text, CompareMode mode) {
        if (mode == CompareMode::exact) return text;
        if (mode == CompareMode::tokens) {
            std::istringstream input(text);
            std::ostringstream output;
            std::string token;
            bool first = true;
            while (input >> token) {
                if (!first) output << '\n';
                first = false;
                output << token;
            }
            return output.str();
        }
        std::istringstream input(text);
        std::ostringstream output;
        std::string line;
        while (std::getline(input, line)) {
            while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) line.pop_back();
            output << line << '\n';
        }
        return output.str();
    }
};

}  // namespace cyaron
