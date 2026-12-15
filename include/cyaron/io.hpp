#pragma once

#include <concepts>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "cyaron/process.hpp"
#include "cyaron/random.hpp"

namespace cyaron {

struct IOOptions {
    std::optional<std::filesystem::path> input_file;
    std::optional<std::filesystem::path> output_file;
    std::optional<std::string> file_prefix;
    std::optional<long long> data_id;
    std::string input_suffix = ".in";
    std::string output_suffix = ".out";
    bool disable_output = false;
    bool make_dirs = false;
    std::string separator = " ";
};

struct OutputGenOptions {
    std::optional<double> time_limit;
    bool replace_EOL = true;
};

class IO {
public:
    IO() : IO(IOOptions{}) {}

    explicit IO(std::filesystem::path input_file,
                std::optional<std::filesystem::path> output_file = std::nullopt,
                bool make_dirs = false)
        : IO(IOOptions{.input_file = std::move(input_file),
                       .output_file = std::move(output_file),
                       .make_dirs = make_dirs}) {}

    explicit IO(IOOptions options) {
        separator_ = std::move(options.separator);
        if (options.file_prefix) {
            const auto id = options.data_id ? std::to_string(*options.data_id) : "";
            options.input_file = *options.file_prefix + id + options.input_suffix;
            if (!options.disable_output) {
                options.output_file = *options.file_prefix + id + options.output_suffix;
            }
        } else if (options.data_id) {
            const auto replacement = std::filesystem::path(std::to_string(*options.data_id)).native();
            const auto marker = std::filesystem::path("{}").native();
            const auto fill = [&](std::optional<std::filesystem::path>& path) {
                if (!path) return;
                auto name = path->native();
                for (std::size_t pos = 0; (pos = name.find(marker, pos)) != name.npos;) {
                    name.replace(pos, marker.size(), replacement);
                    pos += replacement.size();
                }
                path = std::filesystem::path(std::move(name));
            };
            fill(options.input_file);
            fill(options.output_file);
        }
        if (!options.input_file) {
            temporary_ = std::make_unique<TemporaryFiles>();
            options.input_file = temporary_->directory / "input";
            if (!options.disable_output && !options.output_file) {
                options.output_file = temporary_->directory / "output";
            }
        }
        input_filename_ = *options.input_file;
        open_input(options.make_dirs);
        if (!options.disable_output && options.output_file) {
            output_filename_ = *options.output_file;
            open_output(options.make_dirs);
        }
    }

    IO(const IO&) = delete;
    IO& operator=(const IO&) = delete;
    IO(IO&&) = default;
    IO& operator=(IO&& other) {
        if (this == &other) return *this;
        IO old(std::move(*this));
        temporary_ = std::move(other.temporary_);
        input_filename_ = std::move(other.input_filename_);
        output_filename_ = std::move(other.output_filename_);
        separator_ = std::move(other.separator_);
        input_ = std::move(other.input_);
        output_ = std::move(other.output_);
        input_at_line_start_ = other.input_at_line_start_;
        output_at_line_start_ = other.output_at_line_start_;
        return *this;
    }

    [[nodiscard]] const std::filesystem::path& input_filename() const noexcept { return input_filename_; }
    [[nodiscard]] const std::optional<std::filesystem::path>& output_filename() const noexcept { return output_filename_; }
    [[nodiscard]] bool output_enabled() const noexcept { return static_cast<bool>(output_); }

    template <class... Args>
    void input_write(const Args&... args) { (write_value(input_, args), ...); }

    template <class... Args>
    void input_writeln(const Args&... args) {
        input_write(args...);
        input_ << '\n';
        input_at_line_start_ = true;
    }

    template <class... Args>
    void output_write(const Args&... args) {
        ensure_output();
        (write_value(*output_, args), ...);
    }

    template <class... Args>
    void output_writeln(const Args&... args) {
        output_write(args...);
        *output_ << '\n';
        output_at_line_start_ = true;
    }

    void flush() {
        input_.flush();
        if (output_) output_->flush();
    }

    void flush_buffer() { flush(); }

    void close() {
        if (input_.is_open()) input_.close();
        if (output_ && output_->is_open()) output_->close();
    }

    void input_clear_content(std::uintmax_t position = 0) {
        truncate(input_, input_filename_, position, input_at_line_start_);
    }

    void output_clear_content(std::uintmax_t position = 0) {
        ensure_output();
        truncate(*output_, *output_filename_, position, output_at_line_start_);
    }

    // Runs a reference program with this object's input file as stdin and
    // overwrites its output file with the program's stdout. The command is
    // interpreted by the platform shell, so arguments may be included in it.
    // Returns the child process exit code.
    int output_gen(const std::string& command) {
        return output_gen(command, std::nullopt).exit_code;
    }

    ProcessResult output_gen(const std::string& command, std::chrono::milliseconds timeout) {
        return output_gen(command, std::optional<std::chrono::milliseconds>(timeout));
    }

    template <class Rep, class Period>
    ProcessResult output_gen(const std::string& command, std::chrono::duration<Rep, Period> timeout) {
        return output_gen(command, std::chrono::duration_cast<std::chrono::milliseconds>(timeout));
    }

    ProcessResult output_gen(const std::string& command, const OutputGenOptions& options) {
        ensure_output();
        flush();
        std::optional<std::chrono::milliseconds> timeout;
        if (options.time_limit) {
            const double seconds = *options.time_limit;
            if (!(seconds >= 0 && seconds < 0x1p53)) throw std::invalid_argument("invalid time limit");
            timeout = std::chrono::ceil<std::chrono::milliseconds>(std::chrono::duration<double>(seconds));
        }
        TemporaryFiles temporary;
        const auto path = temporary.directory / "output";
        const auto result = detail::run_process(command, input_filename_, path, timeout);
        if (result.timed_out) throw std::runtime_error("reference program timed out");

        std::ifstream content(path, std::ios::binary);
        if (!content) throw std::runtime_error("cannot read reference program output");
        output_->close();
        std::ofstream bytes(*output_filename_, std::ios::binary | std::ios::app);
        if (bytes) {
            char buffer[32 * 1024];
            bool trailing_cr = false;
            while (content.read(buffer, sizeof(buffer)) || content.gcount() != 0) {
                const auto size = content.gcount();
                if (!options.replace_EOL) {
                    bytes.write(buffer, size);
                    continue;
                }
                std::streamsize start = 0;
                if (trailing_cr && buffer[0] == '\n') start = 1;
                trailing_cr = false;
                for (auto i = start; i < size; ++i) {
                    if (buffer[i] != '\r') continue;
                    bytes.write(buffer + start, i - start);
                    bytes.put('\n');
                    if (i + 1 < size && buffer[i + 1] == '\n') ++i;
                    else if (i + 1 == size) trailing_cr = true;
                    start = i + 1;
                }
                bytes.write(buffer + start, size - start);
            }
        }
        bytes.close();
        output_->open(*output_filename_, std::ios::out | std::ios::app);
        if (!*output_ || !bytes || content.bad()) throw std::runtime_error("cannot append reference program output");
        return result;
    }

    ProcessResult output_gen(const std::string& command,
                             std::optional<std::chrono::milliseconds> timeout) {
        ensure_output();
        flush();
        input_.close();
        output_->close();
        try {
            const auto result = detail::run_process(command, input_filename_, *output_filename_, timeout);
            reopen_files();
            return result;
        } catch (...) {
            reopen_files();
            throw;
        }
    }

private:
    struct TemporaryFiles {
        std::filesystem::path directory;

        TemporaryFiles() {
            Random rng;
            const auto root = std::filesystem::temp_directory_path();
            for (int attempt = 0; attempt < 32; ++attempt) {
                directory = root / ("cyaron-" + std::to_string(rng.integer<std::uint64_t>(0, UINT64_MAX)));
                if (std::filesystem::create_directory(directory)) return;
            }
            throw std::runtime_error("cannot allocate a temporary IO directory");
        }

        ~TemporaryFiles() {
            std::error_code ignored;
            std::filesystem::remove(directory / "input", ignored);
            std::filesystem::remove(directory / "output", ignored);
            std::filesystem::remove(directory, ignored);
        }
    };

    static void truncate(std::ofstream& stream, const std::filesystem::path& path,
                         std::uintmax_t position, bool& at_line_start) {
        stream.flush();
        if (!stream) throw std::runtime_error("cannot flush file before truncation");
        if (position > std::filesystem::file_size(path)) throw std::out_of_range("truncation position exceeds file size");
        bool line_start = true;
        if (position != 0) {
            std::ifstream reader(path, std::ios::binary);
            reader.seekg(static_cast<std::streamoff>(position - 1));
            const auto last = reader.get();
            if (last == std::char_traits<char>::eof()) throw std::runtime_error("cannot read truncation position");
            line_start = last == '\n';
        }
        stream.close();
        std::error_code error;
        std::filesystem::resize_file(path, position, error);
        stream.open(path, std::ios::out | std::ios::app);
        if (!stream) throw std::runtime_error("cannot reopen truncated file");
        if (error) throw std::filesystem::filesystem_error("cannot truncate file", path, error);
        at_line_start = line_start;
    }

    template <class T>
    static constexpr bool string_like = std::convertible_to<T, std::string_view>;

    template <class Stream, class T>
    void write_value(Stream& stream, const T& value) {
        if constexpr (std::ranges::input_range<T> && !string_like<T>) {
            for (const auto& item : value) write_value(stream, item);
        } else {
            bool& at_line_start = stream_ptr(stream) == &input_ ? input_at_line_start_ : output_at_line_start_;
            if (!at_line_start) stream << separator_;
            stream << value;
            at_line_start = false;
        }
    }

    std::ostream* stream_ptr(std::ofstream& stream) { return &stream; }

    void open_input(bool make_dirs) {
        create_parent(input_filename_, make_dirs);
        input_.open(input_filename_, std::ios::out | std::ios::trunc);
        if (!input_) throw std::runtime_error("cannot open input file: " + input_filename_.string());
    }

    void open_output(bool make_dirs) {
        create_parent(*output_filename_, make_dirs);
        output_ = std::make_unique<std::ofstream>(*output_filename_, std::ios::out | std::ios::trunc);
        if (!*output_) throw std::runtime_error("cannot open output file: " + output_filename_->string());
    }

    static void create_parent(const std::filesystem::path& path, bool make_dirs) {
        const auto parent = path.parent_path();
        if (!parent.empty() && make_dirs) std::filesystem::create_directories(parent);
    }

    void reopen_files() {
        input_.open(input_filename_, std::ios::out | std::ios::app);
        if (!input_) throw std::runtime_error("cannot reopen input file");
        output_->open(*output_filename_, std::ios::out | std::ios::app);
        if (!*output_) throw std::runtime_error("cannot reopen output file");
        input_at_line_start_ = false;
        output_at_line_start_ = false;
    }

    void ensure_output() const {
        if (!output_) throw std::logic_error("output file is disabled");
    }

    std::unique_ptr<TemporaryFiles> temporary_;
    std::filesystem::path input_filename_;
    std::optional<std::filesystem::path> output_filename_;
    std::ofstream input_;
    std::string separator_;
    std::unique_ptr<std::ofstream> output_;
    bool input_at_line_start_ = true;
    bool output_at_line_start_ = true;
};

}  // namespace cyaron
