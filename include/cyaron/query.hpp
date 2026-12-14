#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>
#include <functional>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {

enum class RangeQueryMode { allow_equal, less };

struct RangeQueryOptions {
    RangeQueryMode mode = RangeQueryMode::allow_equal;
    double big_query = 0.2;
};

template <class Weight>
struct WeightedRangeQuery;

struct RangeQuery {
    std::vector<long long> left;
    std::vector<long long> right;

    friend std::ostream& operator<<(std::ostream& out, const RangeQuery& query) {
        for (std::size_t i = 0; i < query.left.size(); ++i) {
            if (i != 0) out << ' ';
            out << query.left[i];
        }
        for (auto endpoint : query.right) out << ' ' << endpoint;
        return out;
    }

    static std::vector<RangeQuery> random(std::size_t count, Random& rng,
                                         const std::vector<Range<long long>>& ranges = {{1, 10}},
                                         RangeQueryOptions options = {}) {
        return generate(count, rng, ranges, options,
            [](std::size_t, RangeQuery query) { return query; });
    }

    static RangeQuery get_one_query(Random& rng, const std::vector<Range<long long>>& ranges = {{1, 10}},
                                    RangeQueryOptions options = {}) {
        return std::move(random(1, rng, ranges, options).front());
    }

    template <class WeightGenerator>
    static auto random_weighted(std::size_t count, Random& rng,
        const std::vector<Range<long long>>& ranges, WeightGenerator&& weights,
        RangeQueryOptions options = {}) {
        using Weight = std::remove_cvref_t<std::invoke_result_t<WeightGenerator&, std::size_t,
            const std::vector<long long>&, const std::vector<long long>&>>;
        return generate(count, rng, ranges, options, [&](std::size_t index, RangeQuery query) {
            auto values = std::invoke(weights, index, std::as_const(query.left), std::as_const(query.right));
            return WeightedRangeQuery<Weight>{std::move(query), std::move(values)};
        });
    }

private:
    template <class Finish>
    static auto generate(std::size_t count, Random& rng,
        const std::vector<Range<long long>>& ranges, RangeQueryOptions options, Finish finish)
        -> std::vector<std::invoke_result_t<Finish&, std::size_t, RangeQuery>> {
        if (ranges.empty()) throw std::invalid_argument("query needs at least one dimension");
        if (!(options.big_query >= 0 && options.big_query <= 1)) {
            throw std::invalid_argument("invalid probability for large queries");
        }
        const bool strict = options.mode == RangeQueryMode::less;
        for (const auto& [low, high] : ranges) {
            if (low > high || (strict && low == high)) {
                throw std::invalid_argument("query range has too few endpoints");
            }
        }

        std::vector<std::invoke_result_t<Finish&, std::size_t, RangeQuery>> queries;
        queries.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            RangeQuery query;
            query.left.reserve(ranges.size());
            query.right.reserve(ranges.size());
            for (const auto& [low, high] : ranges) {
                const auto span = std::uint64_t(high) - std::uint64_t(low);
                std::uint64_t left;
                std::uint64_t right;
                if (rng.real(0.0, 1.0) < options.big_query) {
                    const auto half_length = span / 2 + span % 2;
                    const auto min_span = std::max<std::uint64_t>(strict, half_length - (half_length != 0));
                    const auto width = rng.integer(min_span, span);
                    left = rng.integer<std::uint64_t>(0, span - width);
                    right = left + width;
                } else {
                    left = rng.integer<std::uint64_t>(0, span);
                    right = rng.integer<std::uint64_t>(0, span - strict);
                    if (strict && right >= left) ++right;
                    if (left > right) std::swap(left, right);
                }
                query.left.push_back(std::bit_cast<long long>(std::uint64_t(low) + left));
                query.right.push_back(std::bit_cast<long long>(std::uint64_t(low) + right));
            }
            queries.push_back(finish(i + 1, std::move(query)));
        }
        return queries;
    }
};

template <class Weight>
struct WeightedRangeQuery {
    RangeQuery query;
    Weight weights;

    friend std::ostream& operator<<(std::ostream& out, const WeightedRangeQuery& value) {
        out << value.query;
        for (const auto& weight : value.weights) out << ' ' << weight;
        return out;
    }
};

}  // namespace cyaron
