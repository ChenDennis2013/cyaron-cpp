# 序列 Sequence

[文档目录](USAGE.md) · 头文件 `<cyaron/sequence.hpp>`

`Sequence<T>` 用公式生成第 `i` 项，并缓存已经求过的项。递推公式可以用第二个参数 `get` 访问其他项。

```cpp
cyaron::Sequence<long long> fib(
    [](long long i, const auto& get) { return get(i - 1) + get(i - 2); },
    {0, 1});  // 分别是下标 0 和 1 的初值

auto fifth = fib.get(5);        // 5
auto same = fib.get_one(5);     // 同样访问单个下标
auto values = fib.get(3, 7);    // 从第 3 项到第 7 项，包含两端
fib.set(10, 55);                // 直接写入或覆盖缓存项
```

`Sequence(formula)` 只接收公式，`Sequence(formula, initial)` 还接收从下标 0 开始的初值向量。`Sequence<T>::Formula` 接收当前 `long long` 下标和单项查询函数，返回一个 `T`。公式不能为空，并且递推必须有能到达的终止项。反向区间 `get(first, last)` 返回空向量。`set` 只修改指定项，依赖它的其他已缓存项不会自动重算。

初值也可以传 `std::map<long long, T>`，用键指定任意下标。
