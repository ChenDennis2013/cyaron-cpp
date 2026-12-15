# 区间询问 RangeQuery

[文档目录](USAGE.md) · 头文件 `<cyaron/query.hpp>`

每个询问有两个向量，`left` 和 `right` 分别保存各维的左右端点。比如给二维平面生成矩形查询时，可以为两维传不同的坐标范围。

```cpp
auto queries = cyaron::RangeQuery::random(5, rng, {{1, 100}, {-10, 10}});
for (const auto& q : queries) {
    auto xmin = q.left[0];
    auto ymax = q.right[1];
    io.input_writeln(q);  // 依次输出 xmin ymin xmax ymax
}
auto one = cyaron::RangeQuery::get_one_query(rng);  // 默认一维，坐标范围 [1, 10]
```

`random(count, rng, ranges = {{1, 10}}, options = {})` 返回一组询问，`get_one_query(rng, ranges, options)` 只返回一个。坐标范围使用闭区间，`RangeQueryOptions::mode` 默认为 `RangeQueryMode::allow_equal`，允许左右端点相等。改为 `RangeQueryMode::less` 时，每一维都必须有至少两个可选端点。`big_query` 默认为 `0.2`，是每维生成长区间的概率。

## 让询问带上额外参数

下例为每条询问追加一个从 1 开始的编号，以及区间覆盖的元素个数。回调每条调用一次，三个参数依次是询问编号、左端点向量、右端点向量。

```cpp
auto updates = cyaron::RangeQuery::random_weighted(5, rng, {{1, 100}},
    [](std::size_t index, const auto& left, const auto& right) {
        return std::array{static_cast<long long>(index), right[0] - left[0] + 1};
    }, {.mode = cyaron::RangeQueryMode::less});

for (const auto& update : updates) io.input_writeln(update);
```

`random_weighted(count, rng, ranges, callback, options = {})` 返回 `WeightedRangeQuery<Weight>` 的向量。`query` 是区间本身，`weights` 是回调返回的容器。用 `<<` 或 `IO` 输出时，先输出坐标，再逐项输出权值。上面的示例需包含 `<array>`。

原版风格的入口可省略随机源。例如 `RangeQuery::random(5, {100, {-10, 10}})` 中的 `100` 表示闭区间 `[1, 100]`。返回值支持遍历、按下标访问和调用 `to_str()`。回调可直接作为 `random` 或 `get_one_query` 的参数，返回容器或元组。`RangeQueryRandomMode::LESS` 和 `ALLOW_EQUAL` 对应原版的枚举名。
