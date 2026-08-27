#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iterator>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace cyaron {

inline constexpr std::string_view alphabet_lower = "abcdefghijklmnopqrstuvwxyz";
inline constexpr std::string_view alphabet_upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
inline constexpr std::string_view alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
inline constexpr std::string_view numbers = "0123456789";

template <class T>
struct Range {
    T low;
    T high;
};

class Random {
public:
    Random() : engine_(std::random_device{}()) {}
    explicit Random(std::uint64_t seed) : engine_(seed) {}

    void seed(std::uint64_t value) { engine_.seed(value); }

    template <std::integral T>
    T integer(T low, T high) {
        if (low > high) throw std::invalid_argument("random integer range is inverted");
        return std::uniform_int_distribution<T>(low, high)(engine_);
    }

    template <std::floating_point T>
    T real(T low, T high) {
        if (low > high) throw std::invalid_argument("random real range is inverted");
        return std::uniform_real_distribution<T>(low, high)(engine_);
    }

    template <class Container>
    const typename Container::value_type& choice(const Container& values) {
        if (values.empty()) throw std::invalid_argument("cannot choose from an empty container");
        const auto index = integer<std::size_t>(0, values.size() - 1);
        return values[index];
    }

    template <class T>
    void shuffle(std::vector<T>& values) { std::shuffle(values.begin(), values.end(), engine_); }

    template <std::integral T>
    std::vector<T> permutation(T low, T high) {
        if (low > high) throw std::invalid_argument("permutation range is inverted");
        std::vector<T> result;
        for (T value = low;; ++value) {
            result.push_back(value);
            if (value == high) break;
        }
        shuffle(result);
        return result;
    }

    template <class T>
    std::vector<T> sample(std::vector<T> values, std::size_t count) {
        if (count > values.size()) throw std::invalid_argument("sample count exceeds population");
        shuffle(values);
        values.resize(count);
        return values;
    }

    std::string string(std::size_t length, std::string_view charset = alphabet_lower) {
        if (charset.empty()) throw std::invalid_argument("character set is empty");
        std::string result;
        result.reserve(length);
        for (std::size_t i = 0; i < length; ++i) result += choice(charset);
        return result;
    }

    std::string string(Range<std::size_t> length, std::string_view charset = alphabet_lower) {
        return string(integer(length.low, length.high), charset);
    }

    std::string sentence(std::size_t word_count, Range<std::size_t> word_length = {3, 8},
                         bool first_letter_uppercase = true,
                         std::string_view charset = alphabet_lower,
                         std::string_view separators = " ",
                         std::string_view terminators = ".") {
        if (word_count == 0) return {};
        if (separators.empty() || terminators.empty()) throw std::invalid_argument("sentence separators cannot be empty");
        std::string result;
        for (std::size_t i = 0; i < word_count; ++i) {
            if (i != 0) result += choice(separators);
            result += string(word_length, charset);
        }
        if (first_letter_uppercase && !result.empty()) {
            result.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(result.front())));
        }
        result += choice(terminators);
        return result;
    }

    std::vector<std::vector<long long>> unique_vectors(
        std::size_t count, const std::vector<Range<long long>>& ranges) {
        validate_ranges(ranges);
        std::set<std::vector<long long>> seen;
        const auto capacity = vector_capacity(ranges, count);
        if (capacity < count) throw std::invalid_argument("vector space is too small for unique vectors");
        while (seen.size() < count) seen.insert(random_vector(ranges));
        std::vector<std::vector<long long>> result(seen.begin(), seen.end());
        shuffle(result);
        return result;
    }

    std::vector<std::vector<long long>> repeatable_vectors(
        std::size_t count, const std::vector<Range<long long>>& ranges) {
        validate_ranges(ranges);
        std::vector<std::vector<long long>> result;
        result.reserve(count);
        for (std::size_t i = 0; i < count; ++i) result.push_back(random_vector(ranges));
        return result;
    }

    std::vector<std::vector<double>> real_vectors(
        std::size_t count, const std::vector<Range<double>>& ranges) {
        if (ranges.empty()) throw std::invalid_argument("vector must have at least one dimension");
        for (const auto& range : ranges) if (range.low > range.high) throw std::invalid_argument("vector range is inverted");
        std::vector<std::vector<double>> result(count, std::vector<double>(ranges.size()));
        for (auto& vector : result) {
            for (std::size_t j = 0; j < ranges.size(); ++j) vector[j] = real(ranges[j].low, ranges[j].high);
        }
        return result;
    }

private:
    std::vector<long long> random_vector(const std::vector<Range<long long>>& ranges) {
        std::vector<long long> result;
        result.reserve(ranges.size());
        for (const auto& range : ranges) result.push_back(integer(range.low, range.high));
        return result;
    }

    static void validate_ranges(const std::vector<Range<long long>>& ranges) {
        if (ranges.empty()) throw std::invalid_argument("vector must have at least one dimension");
        for (const auto& range : ranges) if (range.low > range.high) throw std::invalid_argument("vector range is inverted");
    }

    static std::size_t vector_capacity(const std::vector<Range<long long>>& ranges, std::size_t cap) {
        std::size_t result = 1;
        for (const auto& range : ranges) {
            const auto width = static_cast<unsigned long long>(range.high) - static_cast<unsigned long long>(range.low) + 1ULL;
            if (width > cap || result > cap / width) return cap;
            result *= static_cast<std::size_t>(width);
        }
        return result;
    }

    std::mt19937_64 engine_;
};

}  // namespace cyaron
