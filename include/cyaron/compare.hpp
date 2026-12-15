#pragma once

#include <algorithm>
#include <chrono>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <locale>
#include <set>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <variant>

#include "cyaron/io.hpp"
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
    std::optional<std::chrono::milliseconds> timeout;
};

struct GradeResult {
    bool accepted;
    std::string message;
};

class CompareMismatch : public std::runtime_error {
public:
    CompareMismatch(std::string name, std::string mismatch)
        : std::runtime_error(name + ": " + mismatch), name(std::move(name)), mismatch(std::move(mismatch)) {}

    std::string name;
    std::string mismatch;
};

class CompareFile {
public:
    CompareFile(const char* path) : CompareFile(std::filesystem::path(path)) {}
    CompareFile(const std::string& path) : CompareFile(std::filesystem::path(path)) {}
    CompareFile(std::filesystem::path path) : source_(std::move(path)) {}
    CompareFile(IO& io) : source_(&io) {}

    std::filesystem::path path() const {
        if (const auto* path = std::get_if<std::filesystem::path>(&source_)) return *path;
        auto& io = *std::get<IO*>(source_);
        if (!io.output_filename()) throw std::invalid_argument("comparison IO has no output file");
        io.flush_buffer();
        return *io.output_filename();
    }

private:
    std::variant<std::filesystem::path, IO*> source_;
};

struct CompareOutputOptions {
    CompareFile std;
    ::std::string_view grader = DEFAULT_GRADER;
    int max_workers = -1;
};

struct CompareProgram {
    std::string command;
    std::optional<std::chrono::milliseconds> timeout;

    CompareProgram(const char* command) : command(command) {}
    CompareProgram(std::string command, std::optional<std::chrono::milliseconds> timeout = std::nullopt)
        : command(std::move(command)), timeout(timeout) {}
};

struct CompareProgramOptions {
    IO* input = nullptr;
    ::std::optional<CompareFile> std;
    ::std::optional<::std::string> std_program;
    ::std::string_view grader = DEFAULT_GRADER;
    int max_workers = -1;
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
        const bool accepted = equal_text(expected, actual, mode);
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
        result.accepted = equal(expected, actual, mode);
        return result;
    }

    static bool equal(const std::filesystem::path& expected,
                      const std::filesystem::path& actual,
                      CompareMode mode = CompareMode::tokens) {
        return equal_text(read_file(expected), read_file(actual), mode);
    }

    static std::vector<bool> output(const std::filesystem::path& expected,
                                    const std::vector<std::filesystem::path>& candidates,
                                    CompareMode mode = CompareMode::tokens) {
        const auto answer = read_file(expected);
        std::vector<bool> results;
        results.reserve(candidates.size());
        for (const auto& candidate : candidates) results.push_back(equal_text(answer, read_file(candidate), mode));
        return results;
    }

    static void output(const std::vector<CompareFile>& files, const CompareOutputOptions& options) {
        const auto answer = read_file(options.std.path());
        const auto mode = grader_mode(options.grader);
        if (options.max_workers == 0) throw std::invalid_argument("comparison needs at least one worker");
        std::vector<std::filesystem::path> paths;
        paths.reserve(files.size());
        for (const auto& file : files) paths.push_back(file.path());
        std::vector<GradeResult> results(files.size());
        run_parallel(files.size(), options.max_workers > 0 ? static_cast<std::size_t>(options.max_workers) : 1,
            [&](std::size_t i) { results[i] = grade(answer, read_file(paths[i]), mode); });
        for (std::size_t i = 0; i < results.size(); ++i) {
            if (!results[i].accepted) throw CompareMismatch(paths[i].string(), results[i].message);
        }
    }

    static void program(const std::vector<CompareProgram>& programs, const CompareProgramOptions& options) {
        if (!options.input || (!options.std && !options.std_program)) {
            throw std::invalid_argument("comparison requires input and std or std_program");
        }
        options.input->flush_buffer();
        const auto mode = grader_mode(options.grader);
        std::optional<IO> reference;
        std::filesystem::path expected;
        if (options.std_program) {
            reference.emplace();
            expected = *reference->output_filename();
            reference->close();
            const auto process = detail::run_process(*options.std_program, options.input->input_filename(), expected);
            if (process.exit_code != 0) throw std::runtime_error("reference program failed");
        } else {
            expected = options.std->path();
        }
        std::vector<IO> files;
        std::vector<CompareJob> jobs;
        files.reserve(programs.size());
        jobs.reserve(programs.size());
        for (const auto& candidate : programs) {
            auto& file = files.emplace_back();
            jobs.push_back({candidate.command, *file.output_filename(), candidate.timeout});
            file.close();
        }
        const auto workers = options.max_workers < 0 ? 1 : static_cast<std::size_t>(options.max_workers);
        const auto results = program(options.input->input_filename(), expected, jobs, mode, std::nullopt, workers);
        for (std::size_t i = 0; i < results.size(); ++i) {
            if (results[i].accepted) continue;
            if (results[i].timed_out) throw std::runtime_error("candidate program timed out");
            if (results[i].exit_code != 0) throw std::runtime_error("candidate program failed");
            throw CompareMismatch(programs[i].command, "output differs");
        }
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
        const auto answer = read_file(expected);
        std::vector<CompareResult> results(jobs.size());
        run_parallel(jobs.size(), workers, [&](std::size_t i) {
            const auto& job = jobs[i];
            const auto process = detail::run_process(job.command, input, job.output_file,
                                                     job.timeout ? job.timeout : timeout);
            const bool accepted = !process.timed_out && process.exit_code == 0 &&
                equal_text(answer, read_file(job.output_file), mode);
            results[i] = {accepted, process.timed_out, process.exit_code, job.output_file};
        });
        return results;
    }

private:
    template <class Work>
    static void run_parallel(std::size_t count, std::size_t workers, Work work) {
        if (workers == 1) {
            for (std::size_t i = 0; i < count; ++i) work(i);
            return;
        }
        std::atomic_size_t next{0};
        const auto run = [&] {
            for (auto i = next.fetch_add(1); i < count; i = next.fetch_add(1)) work(i);
        };
        std::vector<std::future<void>> tasks;
        for (std::size_t i = 1; i < std::min(workers, count); ++i) {
            tasks.push_back(std::async(std::launch::async, run));
        }
        run();
        for (auto& task : tasks) task.get();
    }

    static CompareMode grader_mode(std::string_view grader) {
        if (grader == "NOIPStyle") return CompareMode::noip_style;
        if (grader == "FullText") return CompareMode::exact;
        throw std::invalid_argument("unknown comparison grader");
    }

    static std::string read_file(const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        if (!stream) throw std::runtime_error("cannot read comparison file: " + path.string());
        std::string result;
        char buffer[32 * 1024];
        while (stream.read(buffer, sizeof(buffer))) result.append(buffer, sizeof(buffer));
        if (!stream.eof() || stream.bad()) throw std::runtime_error("cannot read comparison file: " + path.string());
        result.append(buffer, static_cast<std::size_t>(stream.gcount()));
        return result;
    }

    static bool equal_text(std::string_view expected, std::string_view actual, CompareMode mode) {
        if (mode == CompareMode::exact) return expected == actual;
        if (mode == CompareMode::tokens) {
            const std::locale locale;
            const auto& ctype = std::use_facet<std::ctype<char>>(locale);
            const auto next_token = [&](std::string_view& text) {
                if (text.empty()) return std::string_view{};
                const char* end = text.data() + text.size();
                const char* start = ctype.scan_not(std::ctype_base::space, text.data(), end);
                const char* stop = ctype.scan_is(std::ctype_base::space, start, end);
                text.remove_prefix(static_cast<std::size_t>(stop - text.data()));
                return std::string_view(start, static_cast<std::size_t>(stop - start));
            };
            for (;;) {
                const auto left = next_token(expected);
                const auto right = next_token(actual);
                if (left != right) return false;
                if (left.empty()) return true;
            }
        }
        const bool noip = mode == CompareMode::noip_style;
        const auto trim = [noip](std::string_view text) {
            while (!text.empty()) {
                const char back = text.back();
                if (noip ? !std::isspace(static_cast<unsigned char>(back))
                         : (back != ' ' && back != '\t' && back != '\r')) break;
                text.remove_suffix(1);
            }
            return text;
        };
        if (noip) {
            expected = trim(expected);
            actual = trim(actual);
        }
        const auto next_line = [&](std::string_view& text) {
            const auto newline = text.find('\n');
            const auto line = trim(text.substr(0, newline));
            text.remove_prefix(newline == text.npos ? text.size() : newline + 1);
            return line;
        };
        while (!expected.empty() && !actual.empty()) {
            if (next_line(expected) != next_line(actual)) return false;
        }
        return expected.empty() && actual.empty();
    }
};

}  // namespace cyaron
