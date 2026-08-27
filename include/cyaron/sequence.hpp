#pragma once

#include <functional>
#include <map>
#include <stdexcept>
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

    T get(long long index) {
        if (auto it = values_.find(index); it != values_.end()) return it->second;
        auto getter = [this](long long i) { return get(i); };
        const T value = formula_(index, getter);
        values_[index] = value;
        return value;
    }

    std::vector<T> get(long long first, long long last) {
        if (last < first) return {};
        std::vector<T> result;
        result.reserve(static_cast<std::size_t>(last - first + 1));
        for (long long i = first; i <= last; ++i) result.push_back(get(i));
        return result;
    }

    void set(long long index, T value) { values_[index] = std::move(value); }

private:
    Formula formula_;
    std::map<long long, T> values_;
};

}  // namespace cyaron
