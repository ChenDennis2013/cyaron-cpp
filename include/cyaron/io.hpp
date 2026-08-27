#pragma once

#include <concepts>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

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
};

class IO {
public:
    explicit IO(std::filesystem::path input_file,
                std::optional<std::filesystem::path> output_file = std::nullopt,
                bool make_dirs = false)
        : IO(IOOptions{.input_file = std::move(input_file),
                       .output_file = std::move(output_file),
                       .make_dirs = make_dirs}) {}

    explicit IO(IOOptions options) {
        if (options.file_prefix) {
            const auto id = options.data_id ? std::to_string(*options.data_id) : "";
            options.input_file = *options.file_prefix + id + options.input_suffix;
            if (!options.disable_output) {
                options.output_file = *options.file_prefix + id + options.output_suffix;
            }
        }
        if (!options.input_file) {
            throw std::invalid_argument("IO requires input_file or file_prefix");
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
    IO& operator=(IO&&) = default;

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

    void input_clear_content() {
        input_.close();
        input_.open(input_filename_, std::ios::out | std::ios::trunc);
        if (!input_) throw std::runtime_error("cannot truncate input file");
        input_at_line_start_ = true;
    }

    void output_clear_content() {
        ensure_output();
        output_->close();
        output_->open(*output_filename_, std::ios::out | std::ios::trunc);
        if (!*output_) throw std::runtime_error("cannot truncate output file");
        output_at_line_start_ = true;
    }

    // Runs a reference program with this object's input file as stdin and
    // overwrites its output file with the program's stdout. The command is
    // interpreted by the platform shell, so arguments may be included in it.
    // Returns the platform-specific exit status from std::system().
    int output_gen(const std::string& command) {
        ensure_output();
        flush();
        input_.close();
        output_->close();

        // Do not add spaces before redirection operators: cmd.exe includes a
        // preceding space in the argument of built-ins such as `echo`.
        const auto shell_command = command + "<" + shell_quote(input_filename_) +
                                   ">" + shell_quote(*output_filename_);
        const int status = std::system(shell_command.c_str());

        input_.open(input_filename_, std::ios::out | std::ios::app);
        if (!input_) throw std::runtime_error("cannot reopen input file");
        output_->open(*output_filename_, std::ios::out | std::ios::app);
        if (!*output_) throw std::runtime_error("cannot reopen output file");
        input_at_line_start_ = false;
        output_at_line_start_ = false;
        return status;
    }

private:
    template <class T>
    static constexpr bool string_like = std::convertible_to<T, std::string_view>;

    template <class Stream, class T>
    void write_value(Stream& stream, const T& value) {
        if constexpr (std::ranges::input_range<T> && !string_like<T>) {
            for (const auto& item : value) write_value(stream, item);
        } else {
            bool& at_line_start = stream_ptr(stream) == &input_ ? input_at_line_start_ : output_at_line_start_;
            if (!at_line_start) stream << ' ';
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

    static std::string shell_quote(const std::filesystem::path& path) {
        const auto text = path.string();
#ifdef _WIN32
        std::string result = "\"";
        for (const char ch : text) {
            if (ch == '\"') result += '\\';
            result += ch;
        }
        return result + "\"";
#else
        std::string result = "'";
        for (const char ch : text) {
            if (ch == '\'') result += "'\\''";
            else result += ch;
        }
        return result + "'";
#endif
    }

    void ensure_output() const {
        if (!output_) throw std::logic_error("output file is disabled");
    }

    std::filesystem::path input_filename_;
    std::optional<std::filesystem::path> output_filename_;
    std::ofstream input_;
    std::unique_ptr<std::ofstream> output_;
    bool input_at_line_start_ = true;
    bool output_at_line_start_ = true;
};

}  // namespace cyaron
