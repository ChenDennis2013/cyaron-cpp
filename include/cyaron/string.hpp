#pragma once

#include <variant>

#include "cyaron/regex.hpp"

namespace cyaron {

using StringCharset = std::variant<std::string_view, std::vector<std::string>>;

struct StringCount {
    std::size_t low;
    std::size_t high;

    constexpr StringCount(std::size_t fixed) : low(fixed), high(fixed) {}
    constexpr StringCount(std::size_t min, std::size_t max) : low(min), high(max) {}
    constexpr StringCount(Range<std::size_t> range) : low(range.low), high(range.high) {}
};

struct StringOptions {
    StringCount word_count_range = {6, 10};
    StringCount word_length_range = {3, 8};
    bool first_letter_uppercase = true;
    StringCharset charset = ALPHABET_SMALL;
    StringCharset word_separators = std::string_view(" ");
    double termination_percentage = 0.3;
    StringCharset sentence_joiners = std::string_view(" ");
    StringCharset sentence_separators = SENTENCE_SEPARATORS;
    StringCharset sentence_terminators = SENTENCE_TERMINATORS;
};

class String {
public:
    static std::string random(StringCount length_range, const StringCharset& charset = ALPHABET_SMALL,
                              Random& rng = default_random()) {
        const auto length = draw(length_range, rng);
        if (const auto* words = std::get_if<std::vector<std::string>>(&charset)) return rng.word(*words);
        if (length == 0) return {};
        return rng.string(length, std::get<std::string_view>(charset));
    }

    static std::string random_sentence(StringCount word_count_range, const StringOptions& options = {},
                                       Random& rng = default_random()) {
        std::string result;
        append_words(result, draw(word_count_range, rng), options.first_letter_uppercase, options, rng);
        append_choice(result, options.sentence_terminators, rng);
        return result;
    }

    static std::string random_paragraph(StringCount sentence_count_range, const StringOptions& options = {},
                                        Random& rng = default_random()) {
        const auto probability = options.termination_percentage;
        if (!(probability >= 0 && probability <= 1)) throw std::invalid_argument("invalid termination probability");
        const auto count = draw(sentence_count_range, rng);
        bool capitalize = options.first_letter_uppercase;
        std::string result;
        for (std::size_t i = 0; i < count; ++i) {
            if (i != 0) append_choice(result, options.sentence_joiners, rng);
            const auto start = result.size();
            append_words(result, draw(options.word_count_range, rng), false, options, rng);
            if (capitalize) capitalize_from(result, start);
            const bool terminate = rng.real(0.0, 1.0) < probability || i + 1 == count;
            const auto punctuation = terminate ? options.sentence_terminators : options.sentence_separators;
            append_choice(result, punctuation, rng);
            capitalize = options.first_letter_uppercase && terminate;
        }
        return result;
    }

    static std::string random_regular(std::string_view pattern, std::size_t limit = 10,
                                      Random& rng = default_random()) {
        return cyaron::random_regular(pattern, rng, limit <= 1 ? 10 : limit);
    }

    static std::string random_regular(std::initializer_list<std::string_view> patterns, std::size_t limit = 10,
                                      Random& rng = default_random()) {
        return cyaron::random_regular(patterns, rng, limit <= 1 ? 10 : limit);
    }

private:
    static void append_choice(std::string& result, const StringCharset& choices, Random& rng) {
        std::visit([&](const auto& values) {
            if (!values.empty()) result += rng.choice(values);
        }, choices);
    }

    static void capitalize_from(std::string& result, std::size_t start) {
        if (start == result.size()) return;
        result[start] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[start])));
        for (std::size_t i = start + 1; i < result.size(); ++i) {
            result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
        }
    }

    static std::size_t draw(StringCount range, Random& rng) {
        return range.low == range.high ? range.low : rng.integer(range.low, range.high);
    }

    static void append_words(std::string& result, std::size_t count, bool capitalize,
                             const StringOptions& options, Random& rng) {
        for (std::size_t i = 0; i < count; ++i) {
            if (i != 0) append_choice(result, options.word_separators, rng);
            const auto start = result.size();
            if (const auto* words = std::get_if<std::vector<std::string>>(&options.charset)) {
                result += rng.choice(*words);
            } else {
                const auto length = draw(options.word_length_range, rng);
                const auto charset = std::get<std::string_view>(options.charset);
                for (std::size_t j = 0; j < length; ++j) result += rng.choice(charset);
            }
            if (i == 0 && capitalize) capitalize_from(result, start);
        }
    }
};

}  // namespace cyaron
