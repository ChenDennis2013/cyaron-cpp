#pragma once

#include <cmath>
#include <variant>

#include "cyaron/random.hpp"

namespace cyaron {

enum class VectorRandomMode { unique, repeatable, floating };

class Vector {
public:
    using IntVector = std::vector<std::vector<long long>>;
    using FloatVector = std::vector<std::vector<double>>;
    using IntRange = PositionRange<long long, 0>;
    using FloatRange = PositionRange<double, 0>;

    struct Position {
        std::variant<IntRange, FloatRange> range;

        template <std::integral T>
        Position(T upper) : range(IntRange(static_cast<long long>(upper))) {}
        template <std::integral T, std::integral U>
        Position(T lower, U upper) : range(IntRange(static_cast<long long>(lower), static_cast<long long>(upper))) {}
        Position(double upper) : range(FloatRange(upper)) {}
        Position(double lower, double upper) : range(FloatRange(lower, upper)) {}
    };

    static std::variant<IntVector, FloatVector> random(std::size_t num = 5,
        const std::vector<Position>& position_range = {10}, VectorRandomMode mode = VectorRandomMode::unique,
        Random& rng = default_random()) {
        if (mode == VectorRandomMode::floating) {
            std::vector<FloatRange> ranges;
            ranges.reserve(position_range.size());
            for (const auto& position : position_range) {
                std::visit([&](const auto& range) {
                    ranges.emplace_back(static_cast<double>(range.low), static_cast<double>(range.high));
                }, position.range);
            }
            return random_float_vector(num, ranges, rng);
        }
        std::vector<IntRange> bounds;
        bounds.reserve(position_range.size());
        for (const auto& position : position_range) {
            if (const auto* range = std::get_if<IntRange>(&position.range)) {
                bounds.push_back(*range);
                continue;
            }
            const auto [low, high] = std::get<FloatRange>(position.range);
            const auto as_integer = [](double value) {
                if (!(value >= -0x1p63 && value < 0x1p63 && std::trunc(value) == value)) {
                    throw std::invalid_argument("integer vector bounds must be integers");
                }
                return static_cast<long long>(value);
            };
            bounds.emplace_back(as_integer(low), as_integer(high));
        }
        return mode == VectorRandomMode::repeatable ? random_repeatable_vector(num, bounds, rng)
                                                     : random_unique_vector(num, bounds, rng);
    }

    static IntVector random_unique_vector(std::size_t num = 5, const std::vector<IntRange>& position_range = {10},
                                           Random& rng = default_random()) {
        if (position_range.empty() && num <= 1) return IntVector(num);
        return rng.unique_vectors(num, bounds(position_range));
    }

    static IntVector random_repeatable_vector(std::size_t num = 5, const std::vector<IntRange>& position_range = {10},
                                               Random& rng = default_random()) {
        if (position_range.empty()) return IntVector(num);
        return rng.repeatable_vectors(num, bounds(position_range));
    }

    static FloatVector random_float_vector(std::size_t num = 5, const std::vector<FloatRange>& position_range = {10},
                                            Random& rng = default_random()) {
        if (position_range.empty()) return FloatVector(num);
        return rng.real_vectors(num, bounds(position_range));
    }

    static std::vector<std::uint64_t> get_vector(std::size_t dimension,
        const std::vector<std::uint64_t>& position_range, std::uint64_t hashcode) {
        if (dimension > position_range.size()) throw std::invalid_argument("missing vector dimension bounds");
        std::vector<std::uint64_t> result;
        result.reserve(dimension);
        for (std::size_t i = 0; i < dimension; ++i) {
            const auto width = position_range[i] + 1;
            result.push_back(width ? hashcode % width : hashcode);
            hashcode = width ? hashcode / width : 0;
        }
        return result;
    }

private:
    template <class T>
    static std::vector<Range<T>> bounds(const std::vector<PositionRange<T, 0>>& ranges) {
        return {ranges.begin(), ranges.end()};
    }
};

}  // namespace cyaron
