#pragma once

#include <algorithm>
#include <array>
#include <concepts>
#include <cstdint>
#include <limits>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cyaron {

namespace detail {
using U64 = std::uint64_t;

inline U64 modular_add(U64 a, U64 b, U64 modulus) {
    return a >= modulus - b ? a - (modulus - b) : a + b;
}

inline U64 modular_product(U64 a, U64 b, U64 modulus) {
#if defined(__SIZEOF_INT128__)
    return static_cast<U64>(static_cast<__uint128_t>(a) * b % modulus);
#else
    U64 result = 0;
    while (b != 0) {
        if (b & 1) result = modular_add(result, a, modulus);
        b >>= 1;
        a = modular_add(a, a, modulus);
    }
    return result;
#endif
}

inline U64 modular_power(U64 a, U64 exponent, U64 modulus) {
    U64 result = 1;
    while (exponent != 0) {
        if (exponent & 1) result = modular_product(result, a, modulus);
        exponent >>= 1;
        a = modular_product(a, a, modulus);
    }
    return result;
}

inline U64 checked_add(U64 a, U64 b) {
    if (a > std::numeric_limits<U64>::max() - b) throw std::overflow_error("integer sum overflow");
    return a + b;
}

inline U64 checked_product(U64 a, U64 b) {
    if (b != 0 && a > std::numeric_limits<U64>::max() / b) throw std::overflow_error("integer product overflow");
    return a * b;
}
}  // namespace detail

class BigUnsigned {
public:
    BigUnsigned(std::uint64_t value = 0) {
        do {
            digits_.push_back(value % base);
            value /= base;
        } while (value);
    }

    [[nodiscard]] std::string to_string() const {
        std::string result = std::to_string(digits_.back());
        for (auto i = digits_.size() - 1; i > 0; --i) {
            const auto part = std::to_string(digits_[i - 1]);
            result.append(9 - part.size(), '0');
            result += part;
        }
        return result;
    }

    friend std::ostream& operator<<(std::ostream& out, const BigUnsigned& value) {
        return out << value.to_string();
    }

    bool operator==(const BigUnsigned&) const = default;

    BigUnsigned& operator+=(const BigUnsigned& other) {
        digits_.resize(std::max(digits_.size(), other.digits_.size()));
        std::uint32_t carry = 0;
        for (std::size_t i = 0; i < digits_.size(); ++i) {
            const auto sum = digits_[i] + carry + (i < other.digits_.size() ? other.digits_[i] : 0);
            digits_[i] = sum % base;
            carry = sum / base;
        }
        if (carry) digits_.push_back(carry);
        return *this;
    }

    BigUnsigned& operator*=(std::uint32_t multiplier) {
        std::uint64_t carry = 0;
        for (auto& digit : digits_) {
            const auto product = std::uint64_t(digit) * multiplier + carry;
            digit = product % base;
            carry = product / base;
        }
        while (carry) {
            digits_.push_back(carry % base);
            carry /= base;
        }
        trim();
        return *this;
    }

    BigUnsigned& operator/=(std::uint32_t divisor) {
        if (divisor == 0) throw std::invalid_argument("cannot divide by zero");
        std::uint64_t remainder = 0;
        for (auto i = digits_.rbegin(); i != digits_.rend(); ++i) {
            const auto dividend = remainder * base + *i;
            *i = dividend / divisor;
            remainder = dividend % divisor;
        }
        trim();
        return *this;
    }

private:
    void trim() {
        while (digits_.size() > 1 && digits_.back() == 0) digits_.pop_back();
    }

    static constexpr std::uint32_t base = 1'000'000'000;
    std::vector<std::uint32_t> digits_;
};

inline bool is_perm(std::int64_t a, std::int64_t b) {
    auto first = std::to_string(a);
    auto second = std::to_string(b);
    std::sort(first.begin(), first.end());
    std::sort(second.begin(), second.end());
    return first == second;
}

inline bool is_palindromic(std::string_view value) {
    return std::equal(value.begin(), value.begin() + value.size() / 2, value.rbegin());
}
inline bool is_palindromic(std::int64_t value) { return is_palindromic(std::to_string(value)); }

inline bool is_pandigital(std::string_view value, std::size_t digits = 9) {
    if (digits > 10 || digits != value.size()) return false;
    std::string sorted(value);
    std::sort(sorted.begin(), sorted.end());
    return sorted == (digits == 10 ? std::string_view("0123456789") : std::string_view("123456789").substr(0, digits));
}
inline bool is_pandigital(std::int64_t value, std::size_t digits = 9) {
    return is_pandigital(std::to_string(value), digits);
}

inline std::vector<std::uint64_t> pal_list(unsigned digits) {
    if (digits == 0 || digits > 19) throw std::invalid_argument("palindrome length must be 1 through 19");
    std::uint64_t first = 1;
    for (unsigned i = 1; i < (digits + 1) / 2; ++i) first *= 10;
    std::vector<std::uint64_t> result;
    result.reserve(9 * first);
    for (auto prefix = first; prefix < 10 * first; ++prefix) {
        auto value = prefix;
        for (auto tail = digits % 2 ? prefix / 10 : prefix; tail > 0; tail /= 10) {
            value = value * 10 + tail % 10;
        }
        result.push_back(value);
    }
    return result;
}

inline unsigned sof_digits(std::uint64_t n) {
    constexpr unsigned factorials[]{1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880};
    unsigned sum = 0;
    do {
        sum += factorials[n % 10];
        n /= 10;
    } while (n);
    return sum;
}

inline std::uint64_t pow_digits(std::uint64_t n, unsigned exponent) {
    std::uint64_t sum = 0;
    while (n) {
        std::uint64_t digit = n % 10;
        std::uint64_t power = 1;
        for (auto e = exponent; e; e >>= 1) {
            if (e & 1) power = detail::checked_product(power, digit);
            if (e > 1) digit = detail::checked_product(digit, digit);
        }
        sum = detail::checked_add(sum, power);
        n /= 10;
    }
    return sum;
}
inline std::uint64_t sos_digits(std::uint64_t n) { return pow_digits(n, 2); }

inline BigUnsigned fibonacci(int n) {
    if (n < 0) throw std::invalid_argument("negative Fibonacci index");
    BigUnsigned a(0), b(1);
    for (int i = 0; i < n; ++i) {
        a += b;
        std::swap(a, b);
    }
    return a;
}

inline BigUnsigned binomial(unsigned n, unsigned k) {
    if (k > n) return 0;
    k = std::min(k, n - k);
    BigUnsigned result(1);
    for (unsigned i = 1; i <= k; ++i) {
        result *= n - k + i;
        result /= i;
    }
    return result;
}

inline BigUnsigned catalan_number(unsigned n) {
    if (n > std::numeric_limits<unsigned>::max() / 2) throw std::length_error("Catalan index is too large");
    auto result = binomial(2 * n, n);
    result /= n + 1;
    return result;
}

inline bool miller_rabin(std::uint64_t n, unsigned = 20) {
    if (n < 2 || n % 2 == 0) return n == 2;
    auto odd = n - 1;
    unsigned twos = 0;
    while (!(odd & 1)) {
        odd >>= 1;
        ++twos;
    }
    for (auto base : {2ULL, 325ULL, 9375ULL, 28178ULL, 450775ULL, 9780504ULL, 1795265022ULL}) {
        if (base % n == 0) continue;
        auto residue = detail::modular_power(base % n, odd, n);
        if (residue == 1) continue;
        for (unsigned i = 1; i < twos && residue != n - 1; ++i) {
            residue = detail::modular_product(residue, residue, n);
        }
        if (residue != n - 1) return false;
    }
    return true;
}
inline bool is_prime(std::uint64_t n) { return miller_rabin(n); }
template <std::signed_integral T>
bool is_prime(T n) { return n >= 2 && is_prime(static_cast<std::uint64_t>(n)); }

template <std::signed_integral T>
bool miller_rabin(T n, unsigned rounds = 20) {
    return n >= 2 && miller_rabin(static_cast<std::uint64_t>(n), rounds);
}

inline std::vector<unsigned> prime_sieve(unsigned limit) {
    std::vector<unsigned> primes;
    if (limit <= 2) return primes;
    std::vector<bool> composite(std::size_t(limit) / 2 + 1);
    primes.push_back(2);
    for (std::uint64_t p = 3; p < limit; p += 2) {
        if (composite[p / 2]) continue;
        primes.push_back(static_cast<unsigned>(p));
        if (p > limit / p) continue;
        for (auto multiple = p * p; multiple <= limit; multiple += 2 * p) composite[multiple / 2] = true;
    }
    return primes;
}

namespace detail {
inline U64 pollard_divisor(U64 n) {
    if (n % 2 == 0) return 2;
    if (n % 3 == 0) return 3;
    for (U64 constant = 1;; ++constant) {
        const auto step = [=](U64 x) { return modular_add(modular_product(x, x, n), constant % n, n); };
        U64 slow = 2, fast = 2, divisor = 1;
        while (divisor == 1) {
            slow = step(slow);
            fast = step(step(fast));
            divisor = std::gcd(slow > fast ? slow - fast : fast - slow, n);
        }
        if (divisor != n) return divisor;
    }
}

inline void factor_into(U64 n, std::vector<U64>& factors) {
    if (n == 1) return;
    if (is_prime(n)) {
        factors.push_back(n);
        return;
    }
    const auto divisor = pollard_divisor(n);
    factor_into(divisor, factors);
    factor_into(n / divisor, factors);
}
}  // namespace detail

inline std::vector<std::pair<std::uint64_t, unsigned>> factor(std::uint64_t n) {
    if (n == 0) throw std::invalid_argument("zero has no prime factorization");
    std::vector<std::uint64_t> factors;
    detail::factor_into(n, factors);
    std::sort(factors.begin(), factors.end());
    std::vector<std::pair<std::uint64_t, unsigned>> result;
    for (auto value : factors) {
        if (!result.empty() && result.back().first == value) ++result.back().second;
        else result.emplace_back(value, 1);
    }
    return result;
}

// Sum of proper divisors.
inline std::uint64_t d(std::uint64_t n) {
    if (n == 0) throw std::invalid_argument("zero has infinitely many divisors");
    std::uint64_t proper_sum = 0;
    std::uint64_t value = 1;
    for (const auto& [prime, exponent] : factor(n)) {
        std::uint64_t power = 1, proper_powers = 0;
        for (unsigned i = 0; i < exponent; ++i) {
            proper_powers += power;
            power *= prime;
        }
        if (proper_sum != 0) proper_sum = detail::checked_product(proper_sum, detail::checked_add(power, proper_powers));
        proper_sum = detail::checked_add(proper_sum, detail::checked_product(value, proper_powers));
        value *= power;
    }
    return proper_sum;
}

inline std::uint64_t phi(std::uint64_t n) {
    auto result = n;
    for (const auto& [prime, exponent] : factor(n)) result -= result / prime;
    return result;
}

inline int miu(std::uint64_t n) {
    const auto factors = factor(n);
    for (const auto& [prime, exponent] : factors) if (exponent > 1) return 0;
    return factors.size() % 2 ? -1 : 1;
}

inline std::string perm(std::uint64_t index, std::string alphabet) {
    std::vector<std::uint64_t> factorial(alphabet.size() + 1, 1);
    for (std::size_t i = 1; i < factorial.size(); ++i) {
        const auto previous = factorial[i - 1];
        factorial[i] = previous > std::numeric_limits<std::uint64_t>::max() / i ? 0 : previous * i;
    }
    if (factorial.back() != 0 && index >= factorial.back()) throw std::out_of_range("permutation index out of range");
    std::string result;
    result.reserve(alphabet.size());
    while (!alphabet.empty()) {
        const auto block = factorial[alphabet.size() - 1];
        const auto digit = block ? index / block : 0;
        if (block) index %= block;
        result += alphabet[digit];
        alphabet.erase(digit, 1);
    }
    return result;
}

struct ExtendedGcd {
    std::int64_t gcd;
    std::int64_t x;
    std::int64_t y;
};

inline ExtendedGcd exgcd(std::int64_t a, std::int64_t b) {
    if (a == std::numeric_limits<std::int64_t>::min() || b == std::numeric_limits<std::int64_t>::min()) {
        throw std::overflow_error("extended gcd input exceeds supported magnitude");
    }
    const bool negative_a = a < 0, negative_b = b < 0;
    if (negative_a) a = -a;
    if (negative_b) b = -b;
    std::int64_t x = 1, y = 0, next_x = 0, next_y = 1;
    while (b) {
        const auto q = a / b;
        const auto remainder = a % b;
        a = b;
        b = remainder;
        if (b == 0) return {a, negative_a ? -next_x : next_x, negative_b ? -next_y : next_y};
        x -= q * next_x;
        y -= q * next_y;
        std::swap(x, next_x);
        std::swap(y, next_y);
    }
    return {a, negative_a ? -x : x, 0};
}

inline std::int64_t mod_inverse(std::int64_t a, std::int64_t modulus) {
    if (modulus <= 1) throw std::invalid_argument("modulus must exceed one");
    const auto [gcd, x, y] = exgcd(a % modulus, modulus);
    if (gcd != 1) throw std::invalid_argument("modular inverse does not exist");
    return x < 0 ? x + modulus : x;
}

inline std::string dec2base(std::uint64_t n, unsigned base) {
    if (base < 2 || base > 16) throw std::invalid_argument("base must be 2 through 16");
    std::string result;
    do {
        result += "0123456789ABCDEF"[n % base];
        n /= base;
    } while (n);
    std::reverse(result.begin(), result.end());
    return result;
}

inline std::vector<std::string_view> n2words_split(std::int64_t n) {
    constexpr std::string_view units[]{"", "One", "Two", "Three", "Four", "Five", "Six", "Seven",
        "Eight", "Nine", "Ten", "Eleven", "Twelve", "Thirteen", "Fourteen", "Fifteen",
        "Sixteen", "Seventeen", "Eighteen", "Nineteen"};
    constexpr std::string_view tens[]{"", "", "Twenty", "Thirty", "Forty", "Fifty",
        "Sixty", "Seventy", "Eighty", "Ninety"};
    constexpr std::string_view scale[]{"", "Thousand", "Million", "Billion", "Trillion", "Quadrillion", "Quintillion"};
    if (n == 0) return {"zero"};
    std::vector<std::string_view> result;
    auto value = static_cast<std::uint64_t>(n);
    if (n < 0) {
        result.emplace_back("Minus");
        value = 0 - value;
    }
    std::array<unsigned, 7> groups{};
    for (auto& group : groups) {
        group = value % 1000;
        value /= 1000;
    }
    for (std::size_t i = groups.size(); i-- > 0;) {
        auto group = groups[i];
        if (!group) continue;
        if (group >= 100) {
            result.push_back(units[group / 100]);
            result.emplace_back("Hundred");
            group %= 100;
        }
        if (group >= 20) {
            result.push_back(tens[group / 10]);
            group %= 10;
        }
        if (group) result.push_back(units[group]);
        if (i) result.push_back(scale[i]);
    }
    return result;
}

inline std::string n2words(std::int64_t n) {
    std::string result;
    for (auto word : n2words_split(n)) {
        if (!result.empty()) result += ' ';
        result += word;
    }
    return result;
}

inline std::vector<std::uint64_t> anti_primes_up_to(std::uint64_t limit, unsigned prime_limit = 47) {
    if (limit == 0) return {};
    const auto primes = prime_sieve(std::min(prime_limit, 54u));
    std::vector<std::pair<std::uint64_t, std::uint64_t>> values;
    const auto enumerate = [&](auto&& self, std::size_t i, unsigned max_power,
                               std::uint64_t value, std::uint64_t divisors) -> void {
        values.emplace_back(value, divisors);
        if (i == primes.size()) return;
        for (unsigned power = 1; power <= max_power && value <= limit / primes[i]; ++power) {
            value *= primes[i];
            self(self, i + 1, power, value, divisors * (power + 1));
        }
    };
    enumerate(enumerate, 0, 63, 1, 1);
    std::sort(values.begin(), values.end());
    std::vector<std::uint64_t> result;
    std::uint64_t record = 0;
    for (const auto& [value, divisors] : values) {
        if (divisors > record) {
            result.push_back(value);
            record = divisors;
        }
    }
    return result;
}

}  // namespace cyaron
