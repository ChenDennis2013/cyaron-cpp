# 随机数、字符串和向量 Random

[文档目录](USAGE.md) · 头文件 `<cyaron/random.hpp>`

先创建一个随机数生成器。直接构造 `Random()` 会用系统随机源初始化。写死种子方便复现，同一构建下从同一个种子按相同顺序调用，就能重新生成同一组数据。

```cpp
cyaron::Random rng(42);
int n = rng.integer(3, 8);    // 从闭区间 [3, 8] 取整数
double p = rng.real(0.0, 1.0); // 通常从 [0, 1) 取浮点数
rng.seed(123);                 // 重设种子
```

`integer` 的上下界要同为一种整数类型，`real` 同理，浮点上下界相等时返回该值。`Range<T>{low, high}` 保存一对上下界，整数生成接口将其当作闭区间。

## 抽样和打乱

```cpp
auto values = rng.permutation(1, 100); // 生成 1 到 100 的随机排列
auto picked = rng.choice(values);    // 从非空容器中选一项
auto subset = rng.sample(values, 3);  // 无放回抽三个位置，values 不变
rng.shuffle(values);                 // 原地打乱
rng.shuffle(values.begin(), values.begin() + 5); // 只打乱前五个
```

`choice` 的返回类型由容器的下标访问决定，返回引用时须遵循原容器的生命周期。`sample` 按值接收向量，也可传 `std::move(values)` 避免复制。输入中存在相同值时，虽然位置不会重复选择，结果仍可能有相同值。

## 生成文字

```cpp
auto word1 = rng.string(10);                            // 十个小写字母
auto word2 = rng.string({5, 8}, cyaron::alphabet_upper); // 五至八个大写字母
auto word3 = rng.word({"apple", "pear", "plum"});        // 从字典中选一个词
auto sentence = rng.sentence(5);                        // 五个随机词组成一句话
auto variable = rng.sentence({3, 5}, {2, 4}, false, "ab", " ", "!");
auto paragraph = rng.paragraph({2, 4}, {.word_count = {4, 8}, .word_length = {2, 5}});
```

`string` 的字符集必须非空。用于指定字符集的常量有 `alphabet_lower`、`alphabet_upper`、`alphabet` 和 `numbers`，分别对应小写、大写、全部英文字母和数字字符。

`sentence` 依次接收单词数、单词长度、是否将首字符大写、字符集、词间分隔符和结束符。单词数可固定或给闭区间，默认词长 `{3, 8}`，默认首字符大写、词间空格、末尾句号。单词数为零时返回空串。

`paragraph` 的句数也可固定或给闭区间。`ParagraphOptions` 的 `word_count`、`word_length` 默认为 `{6, 10}`、`{3, 8}`。`termination_probability` 默认为 `0.3`，决定非末句使用结束符的概率。`capitalize` 默认开启，在段首和结束符之后转大写。`charset` 默认小写字母，`word_separators` 和 `sentence_joiners` 默认空格。默认的 `sentence_separators` 是 `",,,,,,,;;:"`，`sentence_terminators` 是 `"....!"`，重复字符增加对应标点的抽取概率。标点和连接字符集可以设为空来省略。按规则生成字符串见 [正则表达式](REGEX.md)。

## 生成多维向量

```cpp
auto distinct = rng.unique_vectors(20, {{1, 100}, {-10, 10}});     // 二维整点不重复
auto repeated = rng.repeatable_vectors(20, {{1, 100}, {-10, 10}}); // 整点可以重复
auto real = rng.real_vectors(20, {{0.0, 1.0}, {2.5, 4.5}});       // 二维浮点坐标
```

范围列表中的每一项控制一维。总点数不足时，`unique_vectors` 抛出 `std::invalid_argument`。需要圆周率或自然对数底时，也可以从这个头文件使用 `cyaron::pi` 和 `cyaron::e`。
