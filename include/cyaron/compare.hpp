#pragma once

#include <algorithm>
#include <chrono>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <set>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "cyaron/process.hpp"
#include "cyaron/utils.hpp"

namespace cyaron {

enum class CompareMode { exact, trim_trailing_whitespace, tokens, noip_style };

struct CompareResult {
    bool accepted = false;
    bool timed_out = false;
    int exit_code = -1;
    std::filesystem::path output_file;
};

struct CompareJob {
    std::string command;
    std::filesystem::path output_file;
};

struct GradeResult {
    bool accepted;
    std::string message;
};

class Compare {
public:
    using Grader = std::function<GradeResult(std::string_view actual, std::string_view expected)>;

    static GradeResult grade(std::string_view expected, std::string_view actual,
                             CompareMode mode = CompareMode::tokens) {
        if (mode == CompareMode::noip_style) {
            const auto left = strtolines(expected);
            const auto right = strtolines(actual);
            const auto lines = std::min(left.size(), right.size());
            for (std::size_t i = 0; i < lines; ++i) {
                if (left[i] == right[i]) continue;
                const auto [want, got] = std::mismatch(left[i].begin(), left[i].end(),
                                                       right[i].begin(), right[i].end());
                return {false, "output differs at line " + std::to_string(i + 1) +
                               ", column " + std::to_string(want - left[i].begin() + 1)};
            }
            if (left.size() != right.size()) return {false, "output line count differs"};
            return {true, {}};
        }
        const bool accepted = normalize(std::string(expected), mode) == normalize(std::string(actual), mode);
        return {accepted, accepted ? "" : "output differs"};
    }

    static GradeResult grade_files(const std::filesystem::path& expected,
                                   const std::filesystem::path& actual, const Grader& grader) {
        return grader(read_file(actual), read_file(expected));
    }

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

    static std::vector<bool> output(const std::filesystem::path& expected,
                                    const std::vector<std::filesystem::path>& candidates,
                                    CompareMode mode = CompareMode::tokens) {
        const auto answer = normalize(read_file(expected), mode);
        std::vector<bool> results;
        results.reserve(candidates.size());
        for (const auto& candidate : candidates) results.push_back(normalize(read_file(candidate), mode) == answer);
        return results;
    }

    static std::vector<CompareResult> program(const std::filesystem::path& input,
        const std::filesystem::path& expected, const std::vector<CompareJob>& jobs,
        CompareMode mode = CompareMode::tokens,
        std::optional<std::chrono::milliseconds> timeout = std::nullopt, std::size_t workers = 1) {
        if (workers == 0) throw std::invalid_argument("comparison needs at least one worker");
        if (jobs.empty()) return {};
        std::set<std::filesystem::path> paths{std::filesystem::weakly_canonical(input),
                                             std::filesystem::weakly_canonical(expected)};
        for (const auto& job : jobs) {
            if (!paths.insert(std::filesystem::weakly_canonical(job.output_file)).second) {
                throw std::invalid_argument("comparison outputs must use distinct files");
            }
        }
        const auto answer = normalize(read_file(expected), mode);
        std::vector<CompareResult> results(jobs.size());
        std::atomic_size_t next{0};
        const auto run_jobs = [&] {
            for (auto i = next.fetch_add(1); i < jobs.size(); i = next.fetch_add(1)) {
                const auto& job = jobs[i];
                const auto process = detail::run_process(job.command, input, job.output_file, timeout);
                const bool accepted = !process.timed_out && process.exit_code == 0 &&
                    normalize(read_file(job.output_file), mode) == answer;
                results[i] = {accepted, process.timed_out, process.exit_code, job.output_file};
            }
        };
        std::vector<std::future<void>> tasks;
        for (std::size_t i = 1; i < std::min(workers, jobs.size()); ++i) {
            tasks.push_back(std::async(std::launch::async, run_jobs));
        }
        run_jobs();
        for (auto& task : tasks) task.get();
        return results;
    }

private:
    static std::string read_file(const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        if (!stream) throw std::runtime_error("cannot read comparison file: " + path.string());
        return {std::istreambuf_iterator<char>(stream), {}};
    }

    static std::string normalize(std::string text, CompareMode mode) {
        if (mode == CompareMode::exact) return text;
        if (mode == CompareMode::noip_style) {
            std::string result;
            for (auto line : strtolines(text)) {
                result.append(line);
                result += '\n';
            }
            return result;
        }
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
