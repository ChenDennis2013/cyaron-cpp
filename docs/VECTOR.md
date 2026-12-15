# 向量 Vector

[文档目录](USAGE.md) · 头文件 `<cyaron/vector.hpp>`

```cpp
auto points = cyaron::Vector::random_unique_vector(5, {10, {-5, 5}});
auto repeated = cyaron::Vector::random_repeatable_vector(100, {10});
auto reals = cyaron::Vector::random_float_vector(10, {{0.5, 1.5}, 100});
auto by_mode = cyaron::Vector::random(5, {10}, cyaron::VectorRandomMode::repeatable);
auto digits = cyaron::Vector::get_vector(2, {2, 3}, 7);  // {1, 2}
```

默认生成 5 个一维向量，默认范围为 `[0, 10]`。每一维可用单个上界表示 `[0, x]`，或传 `{low, high}`。`random` 默认选择 `unique`，也接受 `repeatable` 或 `floating`。C++ 关键字 `float` 对应这里的 `floating`。统一入口以 `std::variant` 返回 `IntVector` 或 `FloatVector`。明确知道类型时可以直接调用三个专用接口。

`get_vector(dimension, position_range, hashcode)` 以各维上界加一为基数，从最低维开始解出坐标。
