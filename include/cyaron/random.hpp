#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <concepts>
#include <unordered_set>
#include <bit>
#include <limits>
#include <numbers>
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
inline constexpr std::string_view sentence_separators = ",,,,,,,;;:";
inline constexpr std::string_view sentence_terminators = "....!";
inline constexpr double pi = std::numbers::pi;
inline constexpr double e = std::numbers::e;
inline constexpr auto ALPHABET_SMALL = alphabet_lower;
inline constexpr auto ALPHABET_CAPITAL = alphabet_upper;
inline constexpr auto ALPHABET = alphabet;
inline constexpr auto NUMBERS = numbers;
inline constexpr auto SENTENCE_SEPARATORS = sentence_separators;
inline constexpr auto SENTENCE_TERMINATORS = sentence_terminators;
inline constexpr auto PI = pi;
inline constexpr auto E = e;
inline constexpr std::string_view DEFAULT_GRADER = "NOIPStyle";

template <class T>
struct Range {
    T low;
    T high;
};

template <class T, int DefaultLow>
struct PositionRange {
    T low;
    T high;

    constexpr PositionRange(T upper) : low(DefaultLow), high(upper) {}
    constexpr PositionRange(T lower, T upper) : low(lower), high(upper) {}
    constexpr PositionRange(Range<T> range) : low(range.low), high(range.high) {}
    constexpr operator Range<T>() const { return {low, high}; }
};

struct ParagraphOptions {
    Range<std::size_t> word_count = {6, 10};
    Range<std::size_t> word_length = {3, 8};
    double termination_probability = 0.3;
    bool capitalize = true;
    std::string_view charset = alphabet_lower;
    std::string_view word_separators = " ";
    std::string_view sentence_joiners = " ";
    std::string_view sentence_separators = cyaron::sentence_separators;
    std::string_view sentence_terminators = cyaron::sentence_terminators;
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
    decltype(auto) choice(const Container& values) {
        if (values.empty()) throw std::invalid_argument("cannot choose from an empty container");
        const auto index = integer<std::size_t>(0, values.size() - 1);
        return values[index];
    }

    template <std::random_access_iterator Iterator>
    void shuffle(Iterator first, Iterator last) { std::shuffle(first, last, engine_); }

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
        if (count == values.size()) {
            shuffle(values);
            return values;
        }
        for (std::size_t i = 0; i < count; ++i) {
            std::iter_swap(values.begin() + i, values.begin() + integer(i, values.size() - 1));
        }
        values.erase(values.begin() + count, values.end());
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

    std::string sentence(Range<std::size_t> word_count, Range<std::size_t> word_length = {3, 8},
                         bool first_letter_uppercase = true, std::string_view charset = alphabet_lower,
                         std::string_view separators = " ", std::string_view terminators = ".") {
        return sentence(integer(word_count.low, word_count.high), word_length,
                        first_letter_uppercase, charset, separators, terminators);
    }

    std::string word(const std::vector<std::string>& dictionary) { return choice(dictionary); }

    std::string paragraph(std::size_t sentence_count, ParagraphOptions options = {}) {
        const double probability = options.termination_probability;
        if (!(probability >= 0 && probability <= 1) || options.word_count.low == 0 ||
            options.word_count.low > options.word_count.high ||
            options.word_length.low == 0 || options.word_length.low > options.word_length.high ||
            options.charset.empty()) {
            throw std::invalid_argument("invalid paragraph options");
        }
        std::string result;
        bool capitalize = options.capitalize;
        for (std::size_t i = 0; i < sentence_count; ++i) {
            if (i != 0 && !options.sentence_joiners.empty()) result += choice(options.sentence_joiners);
            const auto start = result.size();
            const auto words = integer(options.word_count.low, options.word_count.high);
            for (std::size_t word = 0; word < words; ++word) {
                if (word != 0 && !options.word_separators.empty()) result += choice(options.word_separators);
                const auto length = integer(options.word_length.low, options.word_length.high);
                for (std::size_t j = 0; j < length; ++j) result += choice(options.charset);
            }
            if (capitalize) result[start] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[start])));
            const bool terminate = i + 1 == sentence_count || real(0.0, 1.0) < probability;
            const auto punctuation = terminate ? options.sentence_terminators : options.sentence_separators;
            if (!punctuation.empty()) result += choice(punctuation);
            capitalize = options.capitalize && terminate;
        }
        return result;
    }

    std::string paragraph(Range<std::size_t> sentence_count, ParagraphOptions options = {}) {
        return paragraph(integer(sentence_count.low, sentence_count.high), options);
    }

    std::vector<std::vector<long long>> unique_vectors(
        std::size_t count, const std::vector<Range<long long>>& ranges) {
        validate_ranges(ranges);
        std::set<std::vector<long long>> seen;
        if (count == 0) return {};
        std::vector<std::uint64_t> widths;
        widths.reserve(ranges.size());
        std::uint64_t capacity = 1;
        for (const auto& [low, high] : ranges) {
            const auto width = std::uint64_t(high) - std::uint64_t(low) + 1;
            if (width == 0 || capacity > std::numeric_limits<std::uint64_t>::max() / width) {
                capacity = 0;
                break;
            }
            capacity *= width;
            widths.push_back(width);
        }
        if (capacity != 0) {
            if (count > capacity) throw std::invalid_argument("vector space is too small for unique vectors");
            std::unordered_set<std::uint64_t> ranks;
            if (count != capacity) ranks.reserve(count);
            std::vector<std::vector<long long>> result;
            result.reserve(count);
            for (auto last = capacity - count; last < capacity; ++last) {
                auto rank = last;
                if (count != capacity) {
                    rank = integer<std::uint64_t>(0, last);
                    if (!ranks.insert(rank).second) {
                        rank = last;
                        ranks.insert(rank);
                    }
                }
                auto& point = result.emplace_back();
                point.reserve(widths.size());
                for (std::size_t j = 0; j < widths.size(); ++j) {
                    point.push_back(std::bit_cast<long long>(std::uint64_t(ranges[j].low) + rank % widths[j]));
                    rank /= widths[j];
                }
            }
            shuffle(result);
            return result;
        }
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

    std::mt19937_64 engine_;
};

inline Random& default_random() {
    thread_local Random rng;
    return rng;
}

template <class Container>
decltype(auto) choice(const Container& values) { return default_random().choice(values); }

template <std::integral T>
T randint(T low, T high) { return default_random().integer(low, high); }

inline double random() { return default_random().real(0.0, 1.0); }

inline double uniform(double low, double high) {
    return default_random().real(std::min(low, high), std::max(low, high));
}

inline int randrange(int start, int stop, int step = 1) {
    const auto distance = std::int64_t(stop) - start;
    if (step == 0 || distance == 0 || (distance > 0) != (step > 0)) {
        throw std::invalid_argument("empty random range");
    }
    const auto last = (distance - (step > 0 ? 1 : -1)) / step;
    return static_cast<int>(start + default_random().integer<std::int64_t>(0, last) * step);
}

inline int randrange(int stop) { return randrange(0, stop); }

}  // namespace cyaron
