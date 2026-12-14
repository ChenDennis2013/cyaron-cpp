#pragma once

#include <array>
#include <charconv>
#include <cctype>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {
namespace detail {

class RegexGenerator {
public:
    RegexGenerator(std::string_view pattern, std::size_t limit)
        : pattern_(pattern), limit_(limit) {}

    std::string run(Random& rng) {
        const auto expression = parse_expression(0);
        if (position_ != pattern_.size()) fail();
        captures_.resize(group_count_ + 1);
        std::string result;
        emit(expression, rng, result);
        return result;
    }

private:
    enum class Kind { characters, sequence, alternative, capture, backreference };
    struct Node {
        Kind kind;
        std::string characters;
        std::vector<Node> children;
        std::size_t minimum = 1;
        std::size_t maximum = 1;
        std::size_t group = 0;
    };

    [[noreturn]] static void fail() {
        throw std::invalid_argument("invalid or unsupported regular expression");
    }

    char peek() const { return position_ < pattern_.size() ? pattern_[position_] : '\0'; }

    bool take(char c) {
        if (position_ == pattern_.size() || peek() != c) return false;
        ++position_;
        return true;
    }

    std::size_t number() {
        std::size_t result = 0;
        const char* start = pattern_.data() + position_;
        const auto [end, error] = std::from_chars(start, pattern_.data() + pattern_.size(), result);
        if (error != std::errc{}) fail();
        position_ += end - start;
        return result;
    }

    Node parse_expression(unsigned depth) {
        if (depth > 128) fail();
        Node branches{Kind::alternative, {}, {}};
        do {
            Node sequence{Kind::sequence, {}, {}};
            while (position_ < pattern_.size() && peek() != ')' && peek() != '|') {
                auto node = parse_atom(depth);
                const bool quantified = peek() == '?' || peek() == '*' || peek() == '+' || peek() == '{';
                if (take('?')) node.minimum = 0;
                else if (take('*')) {
                    node.minimum = 0;
                    node.maximum = limit_;
                } else if (take('+')) {
                    node.maximum = std::max<std::size_t>(1, limit_);
                } else if (take('{')) {
                    node.minimum = number();
                    node.maximum = node.minimum;
                    if (take(',')) node.maximum = peek() == '}' ? std::max(limit_, node.minimum) : number();
                    if (!take('}') || node.maximum < node.minimum) fail();
                }
                if (quantified) take('?');
                sequence.children.push_back(std::move(node));
            }
            branches.children.push_back(std::move(sequence));
        } while (take('|'));
        if (branches.children.size() == 1) return std::move(branches.children.front());
        return branches;
    }

    static std::string printable() {
        std::string result;
        for (int c = 32; c <= 126; ++c) result += static_cast<char>(c);
        return result;
    }

    std::string escape() {
        if (position_ == pattern_.size()) fail();
        const char c = pattern_[position_++];
        std::string result;
        switch (c) {
        case 'd': return "0123456789";
        case 'w': return "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_";
        case 's': return " \t\r\n\v\f";
        case 'D': case 'W': case 'S':
            for (char letter : printable()) {
                const auto item = static_cast<unsigned char>(letter);
                if ((c == 'D' && !std::isdigit(item)) ||
                    (c == 'W' && !std::isalnum(item) && letter != '_') ||
                    (c == 'S' && !std::isspace(item))) result += letter;
            }
            return result;
        case 'n': return "\n";
        case 'r': return "\r";
        case 't': return "\t";
        case 'f': return "\f";
        case 'v': return "\v";
        case 'x': {
            if (pattern_.size() - position_ < 2) fail();
            unsigned value;
            const auto start = pattern_.data() + position_;
            const auto [end, error] = std::from_chars(start, start + 2, value, 16);
            if (error != std::errc{} || end != start + 2) fail();
            position_ += 2;
            return std::string(1, static_cast<char>(value));
        }
        default:
            if (std::isalnum(static_cast<unsigned char>(c))) fail();
            return std::string(1, c);
        }
    }

    std::string class_atom() {
        if (take('\\')) return escape();
        if (position_ == pattern_.size()) fail();
        return std::string(1, pattern_[position_++]);
    }

    std::string character_class() {
        const bool inverted = take('^');
        std::array<bool, 256> included{};
        bool first = true;
        while (first || peek() != ']') {
            first = false;
            const auto start = class_atom();
            if (peek() == '-' && position_ + 1 < pattern_.size() && pattern_[position_ + 1] != ']') {
                ++position_;
                const auto end = class_atom();
                if (start.size() != 1 || end.size() != 1) fail();
                const int low = static_cast<unsigned char>(start.front());
                const int high = static_cast<unsigned char>(end.front());
                if (low > high) fail();
                for (int c = low; c <= high; ++c) included[c] = true;
            } else {
                for (unsigned char c : start) included[c] = true;
            }
        }
        if (!take(']')) fail();
        std::string result;
        for (int c = inverted ? 32 : 0; c <= (inverted ? 126 : 255); ++c) {
            if (included[c] != inverted) result += static_cast<char>(c);
        }
        if (result.empty()) fail();
        return result;
    }

    Node parse_atom(unsigned depth) {
        if (take('(')) {
            const bool capture = !take('?');
            if (!capture && !take(':')) fail();
            const auto group_id = capture ? ++group_count_ : 0;
            auto group = parse_expression(depth + 1);
            if (!take(')')) fail();
            if (!capture) return group;
            Node node{Kind::capture, {}, {}};
            node.group = group_id;
            node.children.push_back(std::move(group));
            return node;
        }
        if (take('[')) return {Kind::characters, character_class(), {}};
        if (take('.')) return {Kind::characters, printable(), {}};
        if (take('\\')) {
            if (peek() >= '1' && peek() <= '9') {
                Node reference{Kind::backreference, {}, {}};
                reference.group = number();
                if (reference.group > group_count_) fail();
                return reference;
            }
            return {Kind::characters, escape(), {}};
        }
        if ((position_ == 0 && take('^')) || (position_ + 1 == pattern_.size() && take('$'))) {
            return {Kind::sequence, {}, {}};
        }
        if (std::string_view("*+?{}^$").find(peek()) != std::string_view::npos) fail();
        return {Kind::characters, std::string(1, pattern_[position_++]), {}};
    }

    void emit(const Node& node, Random& rng, std::string& result) {
        const auto count = node.minimum == node.maximum ? node.minimum : rng.integer(node.minimum, node.maximum);
        for (std::size_t i = 0; i < count; ++i) {
            if (++steps_ > 16'000'000) throw std::length_error("regular expression expansion is too large");
            switch (node.kind) {
            case Kind::characters: result += rng.choice(node.characters); break;
            case Kind::sequence:
                for (const auto& child : node.children) emit(child, rng, result);
                break;
            case Kind::alternative: emit(rng.choice(node.children), rng, result); break;
            case Kind::capture: {
                const auto start = result.size();
                emit(node.children.front(), rng, result);
                captures_[node.group] = std::pair{start, result.size() - start};
                break;
            }
            case Kind::backreference: {
                if (!captures_[node.group]) fail();
                const auto [start, length] = *captures_[node.group];
                if (length > 16'000'000 - result.size()) {
                    throw std::length_error("regular expression expansion is too large");
                }
                result.append(result, start, length);
                break;
            }
            }
        }
    }

    std::string_view pattern_;
    std::size_t limit_;
    std::size_t position_ = 0;
    std::size_t steps_ = 0;
    std::size_t group_count_ = 0;
    std::vector<std::optional<std::pair<std::size_t, std::size_t>>> captures_;
};

}  // namespace detail

inline std::string random_regular(std::string_view pattern, Random& rng, std::size_t repeat_limit = 10) {
    return detail::RegexGenerator(pattern, repeat_limit).run(rng);
}

inline std::string random_regular(std::initializer_list<std::string_view> patterns,
                                  Random& rng, std::size_t repeat_limit = 10) {
    if (patterns.size() == 0) throw std::invalid_argument("no regular expression to generate");
    return random_regular(patterns.begin()[rng.integer<std::size_t>(0, patterns.size() - 1)], rng, repeat_limit);
}

}  // namespace cyaron
