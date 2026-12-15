# 字符串 String

[文档目录](USAGE.md) · 头文件 `<cyaron/string.hpp>`

```cpp
auto letters = cyaron::String::random({3, 5}, cyaron::ALPHABET_SMALL);
auto word = cyaron::String::random(1, std::vector<std::string>{"ONE", "TWO"});
auto sentence = cyaron::String::random_sentence(4, {.word_length_range = {2, 4}});
auto paragraph = cyaron::String::random_paragraph({2, 4}, {.word_count_range = {3, 5}});
auto code = cyaron::String::random_regular(R"([A-Z]{2}-\d{4})");
```

长度和数量支持固定值或闭区间。字符集可用字符序列或词表，词表模式每次选一个完整的词。`StringOptions` 支持设置 `word_count_range`、`word_length_range`、`first_letter_uppercase`、`charset`、`word_separators`、`termination_percentage`、`sentence_joiners`、`sentence_separators` 和 `sentence_terminators`。词数和词长默认分别为 6 至 10、3 至 8，段落中途结束的概率默认为 0.3。

`random_regular` 可传一个模式或模式列表，默认重复上限为 10。支持的语法见 [Regex](REGEX.md)。所有入口最后都可以传显式的 `Random&`。
