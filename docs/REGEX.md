# 正则表达式 Regex

[文档目录](USAGE.md) · 头文件 `<cyaron/regex.hpp>`

给一个模式，`random_regular` 就能按这个模式生成一个随机字符串。使用 C++ 原始字符串字面量时，正则中的反斜杠不需要再转义。

```cpp
auto code = cyaron::random_regular(R"(^[A-Z]{2}-\d{4}$)", rng); // 例如 AB-2061
auto word = cyaron::random_regular({R"(cat[0-9])", R"(dog[0-9])"}, rng);
auto doubled = cyaron::random_regular(R"(([a-z]{3}):\1)", rng); // 例如 abc:abc
auto short_word = cyaron::random_regular(R"([a-z]+)", rng, 5);   // 最多抽五个字符
```

第一个参数可以是一个模式，也可以是非空的模式列表，后一种会先等概率选择一个模式。第三个参数 `repeat_limit` 默认为 10，用于限制无上界的重复次数，并保留模式规定的最少次数。

支持 ASCII 字面量和字符组、字符区间、交替、捕获组和非捕获组、已参与匹配的数字反向引用，以及整条模式首尾的锚点。前后查找、内联标志、Unicode 字符类不在支持范围内。无效或不支持的模式会抛出 `std::invalid_argument`，展开过大时抛出 `std::length_error`。
