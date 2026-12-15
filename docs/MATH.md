# 数学 Math

[文档目录](USAGE.md) · 头文件 `<cyaron/math.hpp>`

## 组合数和大整数

下面三个函数返回任意精度的非负整数 `BigUnsigned`，可以直接输出。

```cpp
auto f = cyaron::fibonacci(100);       // 从 F(0)=0、F(1)=1 开始
auto ways = cyaron::binomial(100, 50); // C(100, 50)
auto catalan = cyaron::catalan_number(10);
io.input_writeln(f, ways, catalan);

cyaron::BigUnsigned value(10);         // 可从 uint64_t 构造，省略时为 0
value += ways;
value *= 3u;                          // 支持乘以 uint32_t
value /= 2u;                          // 支持除以非零 uint32_t，向下取整
bool same = value == ways;
std::string decimal = value.to_string();
```

负的斐波那契下标会抛出 `std::invalid_argument`。`binomial(n, k)` 在 `k > n` 时返回 0。`BigUnsigned` 也可以用 `<<` 写入输出流。

## 素数和因数

```cpp
bool prime = cyaron::is_prime(1000000007);
bool tested = cyaron::miller_rabin(1000000009); // 64 位范围内使用确定底数
auto primes = cyaron::prime_sieve(100);        // 小于 100 的所有素数
auto decomposition = cyaron::factor(360);    // {(2, 3), (3, 2), (5, 1)}
auto sum = cyaron::d(28);                     // 真因数之和，结果为 28
auto totient = cyaron::phi(36);               // 欧拉函数，结果为 12
auto mobius = cyaron::miu(30);                // 莫比乌斯函数，结果为 -1
auto records = cyaron::anti_primes_up_to(50);  // 1、2、4、6、12、24、36、48
```

`factor(n)` 返回按素因数排序的二元组，第二项是指数。分解 1 返回空列表。`factor`、`d`、`phi`、`miu` 要求正整数。`anti_primes_up_to(limit, prime_limit = 47)` 找出不超过上界、因数个数严格超过所有更小正整数的候选。第二个参数限制枚举所用素数的上界。`miller_rabin` 也接受兼容参数 `rounds`，在当前实现中不会改变所用底数。

## 最大公约数和模逆元

```cpp
auto [gcd, x, y] = cyaron::exgcd(78, 30);  // 78*x + 30*y == gcd
auto inverse = cyaron::mod_inverse(3, 11); // 4
```

`exgcd(a, b)` 返回 `ExtendedGcd{gcd, x, y}`。输入不得是最小的 64 位有符号整数。`mod_inverse(a, modulus)` 需要模数大于 1 且与 `a` 互质，否则抛出 `std::invalid_argument`。

## 数位和表示

```cpp
bool permuted = cyaron::is_perm(123, 321);         // 十进制表示字符重新排列后相同
bool palindrome = cyaron::is_palindromic(1221);  // 也可以传字符串
bool pandigital = cyaron::is_pandigital("321", 3); // 数字 1 到 3 各出现一次
auto palindromes = cyaron::pal_list(3);           // 所有三位数回文
auto digit_factorials = cyaron::sof_digits(145); // 数位阶乘之和
auto squared_digits = cyaron::sos_digits(123);   // 数位平方之和
auto cubed_digits = cyaron::pow_digits(123, 3);   // 数位立方之和
auto permutation = cyaron::perm(30, "abcde");    // 枚举顺序从给定字符顺序开始，从 0 编号
auto hex = cyaron::dec2base(255, 16);             // FF
auto words = cyaron::n2words(1002);              // One Thousand Two
auto word_list = cyaron::n2words_split(1002);    // 分别返回三个词
```

`is_pandigital(n, digits = 9)` 可传整数或字符串，`digits = 10` 时要求 0 到 9 各出现一次。`pal_list(digits)` 接受 1 到 19 位并返回完整列表，位数大时要留意输出规模。`dec2base(n, base)` 支持 2 至 16 进制。`n2words` 和 `n2words_split` 接受 64 位有符号整数。
