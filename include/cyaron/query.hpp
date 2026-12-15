#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>
#include <functional>
#include <ostream>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <tuple>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {

enum class RangeQueryMode { less = 0, allow_equal = 1, ALLOW_EQUAL = allow_equal, LESS = less };
using RangeQueryRandomMode = RangeQueryMode;

struct RangeQueryOptions {
    RangeQueryMode mode = RangeQueryMode::allow_equal;
    double big_query = 0.2;
};

template <class Weight>
struct WeightedRangeQuery;

template <class Query>
struct RangeQueryList {
    std::vector<Query> result;

    [[nodiscard]] std::size_t size() const noexcept { return result.size(); }
    [[nodiscard]] bool empty() const noexcept { return result.empty(); }
    const Query& operator[](std::size_t i) const { return result.at(i); }
    auto begin() const { return result.begin(); }
    auto end() const { return result.end(); }

    friend std::ostream& operator<<(std::ostream& out, const RangeQueryList& queries) {
        for (std::size_t i = 0; i < queries.result.size(); ++i) {
            if (i != 0) out << '\n';
            out << queries.result[i];
        }
        return out;
    }

    [[nodiscard]] std::string to_str() const {
        std::ostringstream out;
        out << *this;
        return out.str();
    }
};

struct RangeQuery {
    using Position = PositionRange<long long, 1>;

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

    static RangeQueryList<RangeQuery> random(std::size_t num = 1,
        const std::vector<Position>& position_range = {10}, RangeQueryOptions options = {}) {
        return {random(num, default_random(), {position_range.begin(), position_range.end()}, options)};
    }

    static RangeQuery get_one_query(const std::vector<Position>& position_range = {10},
                                    RangeQueryOptions options = {}) {
        return get_one_query(default_random(), {position_range.begin(), position_range.end()}, options);
    }

    template <class WeightGenerator>
        requires std::invocable<WeightGenerator&, std::size_t, const std::vector<long long>&,
                                const std::vector<long long>&>
    static auto random(std::size_t num, const std::vector<Position>& position_range,
                       WeightGenerator&& weight_generator, RangeQueryOptions options = {}) {
        auto result = random_weighted(num, default_random(), {position_range.begin(), position_range.end()},
                                      std::forward<WeightGenerator>(weight_generator), options);
        return RangeQueryList<typename decltype(result)::value_type>{std::move(result)};
    }

    template <class WeightGenerator>
        requires std::invocable<WeightGenerator&, std::size_t, const std::vector<long long>&,
                                const std::vector<long long>&>
    static auto get_one_query(const std::vector<Position>& position_range, WeightGenerator&& weight_generator,
                              RangeQueryOptions options = {}, std::size_t index = 1) {
        auto query = get_one_query(position_range, options);
        auto weights = std::invoke(weight_generator, index, std::as_const(query.left), std::as_const(query.right));
        return WeightedRangeQuery<decltype(weights)>{std::move(query), std::move(weights)};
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
        if constexpr (std::ranges::input_range<const Weight>) {
            for (const auto& weight : value.weights) out << ' ' << weight;
        } else {
            std::apply([&](const auto&... weight) { ((out << ' ' << weight), ...); }, value.weights);
        }
        return out;
    }
};

}  // namespace cyaron
