#pragma once

#include <concepts>
#include <functional>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace cyaron {

template <class T>
class Sequence {
public:
    using Formula = std::function<T(long long, const std::function<T(long long)>&)>;

    explicit Sequence(Formula formula) : formula_(std::move(formula)) {
        if (!formula_) throw std::invalid_argument("sequence formula cannot be empty");
    }

    explicit Sequence(Formula formula, std::vector<T> initial)
        : formula_(std::move(formula)) {
        if (!formula_) throw std::invalid_argument("sequence formula cannot be empty");
        for (std::size_t i = 0; i < initial.size(); ++i) values_[static_cast<long long>(i)] = std::move(initial[i]);
    }

    template <class Initial>
        requires std::same_as<std::remove_cvref_t<Initial>, std::map<long long, T>>
    explicit Sequence(Formula formula, Initial&& initial)
        : formula_(std::move(formula)), values_(std::forward<Initial>(initial)) {
        if (!formula_) throw std::invalid_argument("sequence formula cannot be empty");
    }

    T get(long long index) {
        if (auto it = values_.find(index); it != values_.end()) return it->second;
        auto getter = [this](long long i) { return get(i); };
        const T value = formula_(index, getter);
        values_[index] = value;
        return value;
    }

    T get_one(long long index) { return get(index); }

    std::vector<T> get(long long first, long long last) {
        if (last < first) return {};
        std::vector<T> result;
        const auto distance = std::uint64_t(last) - std::uint64_t(first);
        if (distance >= result.max_size()) throw std::length_error("sequence range is too large");
        result.reserve(static_cast<std::size_t>(distance + 1));
        for (long long i = first;; ++i) {
            result.push_back(get(i));
            if (i == last) break;
        }
        return result;
    }

    void set(long long index, T value) { values_[index] = std::move(value); }

private:
    Formula formula_;
    std::map<long long, T> values_;
};

}  // namespace cyaron
