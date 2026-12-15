#pragma once

#include <charconv>
#include <cctype>
#include <cstdint>
#include <ostream>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {

template <std::ranges::input_range Range>
std::vector<int> ati(Range&& values) {
    std::vector<int> result;
    if constexpr (std::ranges::sized_range<Range>) result.reserve(std::ranges::size(values));
    for (const auto& value : values) {
        if constexpr (std::convertible_to<decltype(value), std::string_view>) {
            const std::string_view input(value);
            int number = 0;
            const auto [end, error] = std::from_chars(input.data(), input.data() + input.size(), number);
            if (error != std::errc{} || end != input.data() + input.size()) {
                throw std::invalid_argument("invalid integer");
            }
            result.push_back(number);
        } else {
            result.push_back(static_cast<int>(value));
        }
    }
    return result;
}

inline std::vector<std::string_view> strtolines(std::string_view text) {
    std::vector<std::string_view> lines;
    for (;;) {
        const auto newline = text.find('\n');
        auto line = text.substr(0, newline);
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.remove_suffix(1);
        lines.push_back(line);
        if (newline == text.npos) break;
        text.remove_prefix(newline + 1);
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

template <class T>
std::string make_unicode(const T& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

inline bool process_args(int argc, const char* const* argv, Random& rng) {
    constexpr std::string_view prefix = "--randseed=";
    bool found = false;
    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (!arg.starts_with(prefix)) continue;
        arg.remove_prefix(prefix.size());
        std::uint64_t seed = 0;
        const auto [end, error] = std::from_chars(arg.data(), arg.data() + arg.size(), seed);
        if (error != std::errc{} || end != arg.data() + arg.size()) {
            seed = 14695981039346656037ULL;
            for (unsigned char c : arg) seed = (seed ^ c) * 1099511628211ULL;
        }
        rng.seed(seed);
        found = true;
    }
    return found;
}

inline bool process_args(int argc, const char* const* argv) {
    return process_args(argc, argv, default_random());
}

inline std::string escape_path(std::string_view path) {
#ifdef _WIN32
    if (path.find_first_of("\"%\r\n") != path.npos) {
        throw std::invalid_argument("path cannot be represented safely as a cmd.exe argument");
    }
    return "\"" + std::string(path) + "\"";
#else
    std::string result = "'";
    for (char letter : path) {
        if (letter == '\'') result += "'\\''";
        else result += letter;
    }
    result += '\'';
    return result;
#endif
}

}  // namespace cyaron
