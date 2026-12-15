# 图 Graph

[文档目录](USAGE.md) · 头文件 `<cyaron/graph.hpp>`

可以先建一个空图，再手动填边。顶点编号从 1 开始，默认是无向图。

```cpp
cyaron::Graph graph(5);
graph.add_edge(1, 3);      // 权值默认为 1
graph.add_edge(1, 4, 7);   // 权值为 7

bool directed = graph.directed();
int n = graph.vertex_count();
auto m = graph.edge_count();
for (const auto& edge : graph.edges()) {
    auto u = edge.from;
    auto v = edge.to;
    auto w = edge.weight;
    io.input_writeln(edge);  // 一行 u v w
}
```

想手动构造有向图时，用 `Graph(5, true)`。无向边在 `edges()` 里只保存一次。手动加边只校验端点编号，允许重复加边和自环。输出整张图时，可以先写题目要求的点边数，再写边表。

```cpp
io.input_writeln(graph.vertex_count(), graph.edge_count());
io.input_writeln(graph.to_string(false, rng));         // 保留边序和顶点编号
io.input_writeln(graph.to_string(true, rng));          // 重排边和顶点编号
io.input_writeln(graph.to_string(false, rng, false));  // 每行只输出两个端点
```

## 随机图和树

生成器常用的 `GraphOptions` 有四个字段。默认无向，`self_loops` 和 `repeated_edges` 默认关闭，`weight` 默认为闭区间 `{1, 1}`。

```cpp
using cyaron::Graph;
const int nodes = 10, edge_count = 16;

auto g = Graph::random(nodes, edge_count, rng);  // 不要求连通
auto weighted = Graph::random(nodes, edge_count, rng, {.directed = true, .weight = {5, 300}});
auto multi = Graph::random(nodes, edge_count, rng, {.self_loops = true, .repeated_edges = true});
auto connected = Graph::connected(nodes, edge_count, rng);  // 有向模式下只保证弱连通

auto chain = Graph::chain(nodes, rng);
auto star = Graph::flower(nodes, rng, {}, 3);  // 星形图，中心默认为 1，这里改用 3
auto tree = Graph::tree(nodes, rng);           // 每个新增顶点随机接到一个旧顶点
auto shaped = Graph::tree(nodes, rng, {}, 0.4, 0.3);  // 先接链，再接到根，最后随机接边
auto binary = Graph::binary_tree(nodes, rng, {}, 0.4, 0.3);
auto forest = Graph::forest(nodes, 3, rng);   // 生成三棵树
auto ladder = Graph::hack_spfa(nodes, rng, {}, 2);  // SPFA 压测用的双链结构，再加两条边
```

`tree` 的形状参数是链和星形所占的边数比例。`binary_tree` 的末尾两个参数是左右儿子的偏置，剩余概率均分给两侧。都要求比例非负、总和不超过 1。要自定义父节点，可传回调，返回的父节点必须小于当前顶点编号。

```cpp
auto custom = Graph::tree_with_parents(nodes, rng, [](int child) { return child / 2; });
custom.reweight([](const cyaron::Edge& edge) {
    return static_cast<long long>(edge.from) + edge.to;
});
```

## 有向无环图

```cpp
auto dag = Graph::dag(nodes, edge_count, rng);  // 可以不连通
auto rooted = Graph::connected_dag(nodes, edge_count, rng, {.weight = {1, 100}});
```

两种生成方式都让边从较小编号指向较大编号。非空的 `connected_dag` 额外保证 1 号点可达所有顶点，因此至少需要 `n - 1` 条边。DAG 禁止自环，可用 `repeated_edges` 允许平行边。

## 指定度数和交换边

度数数组的第一项对应 1 号点。默认生成简单图，无法满足指定度数时抛出 `std::invalid_argument`。边权可另传闭区间，默认都是 1。

```cpp
auto example = Graph::from_degree_sequence({2, 1, 2, 3, 0}, rng);
auto directed_example = Graph::from_directed_degree_sequence(
    {{.in = 1, .out = 2}, {.in = 1, .out = 0}, {.in = 1, .out = 1}}, rng);
auto parallel = Graph::from_degree_sequence(
    {4, 4}, rng, {1, 100}, /*允许自环=*/false, /*允许重边=*/true);
auto switched = parallel.switch_edges(100, rng, false, true);
```

两个度数接口都可在边权区间后传入是否允许自环和重边。有向度数用 `DirectedDegree{in, out}` 表示。无向自环给度数贡献 2，有向自环给入度和出度各贡献 1。`switch_edges(attempts, rng, self_loops = false, repeated_edges = false)` 保持各点度数，返回成功交换的次数。

## 邻接矩阵

```cpp
auto adj = graph.adjacency_matrix();  // 缺边填 -1，多条同向边保留最后一个权值
auto sum = parallel.adjacency_matrix(0LL, [](long long value, const cyaron::Edge& edge) {
    return value + edge.weight;      // 将重边权值相加
});
```

矩阵的行列都按顶点编号访问，下标 0 留空。默认填充值可通过 `adjacency_matrix(absent)` 修改。矩阵占用平方级内存，遍历稀疏图时可以直接用 `edges()`。

## 原版同名入口

```cpp
auto ref_graph = Graph::graph(10, 20, {.weight_limit = {5, 300}});
auto ref_dag = Graph::DAG(10, 20);
auto ref_udag = Graph::UDAG(10, 20);
auto ref_connected = Graph::connected(10, 20, {.directed = true});
auto ref_tree = Graph::tree(10, 0.4, 0.3);
auto by_degree = Graph::from_degree_sequence({2, 2, 2}, 10);
io.input_writeln(ref_graph.to_str(true, cyaron::Edge::unweighted_edge));
```

`graph` 和 `UDAG` 默认允许重边、自环。`DAG` 默认允许重边且关闭自环。通过 `GraphGenerationOptions` 可传 `self_loop`、`repeated_edges`、整数或闭区间形式的 `weight_limit`、以及 `weight_gen` 回调。`DAG` 的 `loop` 选项允许生成有向环。`tree` 的 `father_gen` 可决定父节点，`hack_spfa` 的 `extra_edge` 决定附加边数。不传随机源的 `chain`、`flower`、`binary_tree` 和 `forest` 也用原版参数顺序。

`iterate_edges()` 按起点编号返回边，归一化无向边端点。`Edge::start()`、`end()` 返回起点、终点。`to_str()` 和 `operator<<` 按相同顺序格式化。`to_matrix(default_value, merge)` 返回可迭代、可用 `matrix(u, v)` 查询的 `GraphMatrix`，按原版规则只填无向边的规范方向。需要对称矩阵时用 `adjacency_matrix`。

`DegreeSequenceOptions` 提供 `self_loop`、`repeated_edges`、`weight_limit`、`weight_gen` 和默认一百万次的 `iter_limit`。兼容重载统一使用 `from_degree_sequence` 处理整数序列及 `DirectedDegree` 序列，第二个参数是可选的交换次数。

`SwitchGraph(edges, directed = false)` 可以通过 `insert(u, v)`、`remove(u, v)` 管理边，使用 `get_edges()` 取端点对，使用 `edge_count()` 统计边数。`switch_once(self_loop, repeated_edges)` 尝试一次重连。还可以用 `from_undirected_degree_sequence` 或 `from_directed_degree_sequence` 构造。
