# 图合并 Merger

[文档目录](USAGE.md) · 头文件 `<cyaron/merger.hpp>`

先分别构造两张图，再用 `Merger` 把它们拼起来。它会复制各图的边和边权，依次为顶点编号。

```cpp
auto a = cyaron::Graph::chain(5, rng);
auto b = cyaron::Graph::tree(3, rng);
cyaron::Merger merged({a, b});

int number = merged.label({1, 2});  // 第二张图的 2 号点，合并后编号为 7
merged.add_edge({0, 3}, {1, 2}, 10); // 从第一张图的 3 号点连到第二张图的 2 号点
const auto& graph = merged.graph();
for (const auto& edge : graph.edges()) io.input_writeln(edge);
```

`Merger::Vertex{graph, label}` 的 `graph` 编号从 0 开始，`label` 是从 1 开始的子图顶点编号。`add_edge(from, to, weight = 1)` 可以连接同一子图或不同子图。`graph()` 返回合并结果的常量引用。构造函数也接收装有图常量引用的 `std::span<const std::reference_wrapper<const Graph>>`，所有源图必须同为有向图或同为无向图。

要直接创建若干连通分量，可以给出每个分量的顶点数和边数。

```cpp
auto g = cyaron::Merger::component(10, 12, rng, {2, 4});  // 二至四个分量
auto directed = cyaron::Merger::component(10, 12, rng, {3, 3}, {.directed = true});
```

`component` 的分量数默认是 `{2, 2}`。最后一个是 [GraphOptions](GRAPH.md)，选择有向图时各分量保证弱连通。

原版风格可写 `Merger(a, b)`，合并后可直接输出对象，或调用 `to_str(shuffle, output)` 自定义边格式。省略随机源时，`Merger::component(10, 12, 3)` 按原版对每组调用 `Graph::graph`，仅保证组间没有边。
