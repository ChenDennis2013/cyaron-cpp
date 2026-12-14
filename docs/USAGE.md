# cyaron-cpp 使用说明

这是一个面向竞赛数据生成的 C++20 头文件库。

## 基本流程

```cpp
#include <cyaron/cyaron.hpp>

int main() {
    cyaron::Random rng(12345);
    cyaron::IO io({.file_prefix = "data", .data_id = 1});

    auto graph = cyaron::Graph::connected(20, 35, rng,
        {.directed = false, .repeated_edges = false, .weight = {1, 100}});
    io.input_writeln(graph.vertex_count(), graph.edge_count());
    for (const auto& edge : graph.edges()) io.input_writeln(edge);
}
```

## 递推数列

`Sequence<T>` 会缓存已经计算过的项，适合生成依赖前项的数据：

```cpp
cyaron::Sequence<long long> fib(
    [](long long i, const auto& get) -> long long {
        if (i <= 0) return 0;
        if (i == 1) return 1;
        return get(i - 1) + get(i - 2);
    });

auto first_ten = fib.get(0, 9);
```

## 运行标程

生成输入后，可以调用 `io.output_gen("path/to/std.exe")`，把输入文件重定向到标程，并把标准输出写入对应的 `.out` 文件。返回值是平台的退出状态。

带超时版本返回 `ProcessResult`：

```cpp
using namespace std::chrono_literals;
auto result = io.output_gen(".\\std.exe", 2s);
if (result.timed_out) throw std::runtime_error("标程超时");
if (result.exit_code != 0) throw std::runtime_error("标程运行错误");
```

Windows 使用 Job Object，超时会终止命令启动的整个进程树；Linux/macOS 使用独立进程组。

## 对拍与输出比较

```cpp
using namespace std::chrono_literals;
auto result = cyaron::Compare::run(
    "data1.in", "data1.out", ".\\candidate.exe", "candidate.out",
    cyaron::CompareMode::tokens, 2s);

if (!result.accepted) {
    if (result.timed_out) std::cerr << "TLE\n";
    else if (result.exit_code != 0) std::cerr << "RE\n";
    else std::cerr << "WA\n";
}
```

比较模式：

- `exact`：逐字节一致；
- `trim_trailing_whitespace`：忽略每行末尾空格；
- `tokens`：按空白分词比较，默认模式。

## CMake

```powershell
cmake -S . -B build-ninja -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build-ninja
```

库本身是 header-only；使用时只需把 `include/` 加入 include path。

## Binary trees and range queries

```cpp
auto tree = cyaron::Graph::binary_tree(1000, rng, {.directed = true});
for (const auto& edge : tree.edges()) io.input_writeln(edge);

auto queries = cyaron::RangeQuery::random(100, rng, {{1, 1000}, {-20, 20}},
    {.mode = cyaron::RangeQueryMode::less, .big_query = 0.3});
for (const auto& query : queries) io.input_writeln(query);
```

Binary tree edges run from parent to child. Optional `left` and `right`
arguments bias the choice of child slot. Range queries use inclusive endpoints
and print all left coordinates followed by all right coordinates. The
`less` mode requires distinct endpoints in each dimension. `big_query`
sets the per-dimension probability of drawing an interval that covers at least
half the coordinate range, rounded down.

Dense simple graphs select edges in a single scan over possible pairs. Unique
vectors use sampling without replacement when the coordinate space fits in a
64-bit size. Graph and vector generators remain reproducible for a fixed seed
and build, but their output can differ from earlier versions.

## Rooted DAGs and weighted queries

```cpp
auto dag = cyaron::Graph::connected_dag(100, 300, rng, {.weight = {1, 100}});

auto updates = cyaron::RangeQuery::random_weighted(100, rng, {{1, 1000}},
    [&](std::size_t index, const auto& left, const auto& right) {
        return std::array{static_cast<long long>(index), right[0] - left[0] + 1,
                          rng.integer(1LL, 100LL)};
    });
for (const auto& update : updates) io.input_writeln(update);
```

In a nonempty connected DAG, vertex 1 reaches every vertex and every edge
points from a smaller label to a larger one. The minimum number of edges is
`vertex_count - 1`. Parallel arcs may be enabled with `repeated_edges`.

The weight callback runs once per query with a one-based index followed by the
left and right coordinate arrays. Return a container such as `std::array` or
`std::vector` of values. Output appends these values after the coordinates.
Include `<array>` when using the snippet above.

## Graphs with prescribed degrees

```cpp
auto undirected = cyaron::Graph::from_degree_sequence({2, 1, 2, 3, 0}, rng);
auto directed = cyaron::Graph::from_directed_degree_sequence(
    {{.in = 1, .out = 2}, {.in = 1, .out = 0}, {.in = 1, .out = 1}},
    rng, {1, 100});
```

The first entry describes vertex 1. Both methods construct simple graphs and
throw `std::invalid_argument` for a sequence that cannot be realized. The degree
sequence and vertex order determine the topology. The RNG supplies edge weights
from the optional inclusive range. The constructors use ordered collections of
remaining degrees and take at most O((n + m) log(n + 1)) time for valid graphs,
where n is the number of vertices and m is the number of edges.

## Graph merging

```cpp
auto a = cyaron::Graph::tree(10, rng);
auto b = cyaron::Graph::chain(5, rng);
cyaron::Merger merged({a, b});
merged.add_edge({0, 3}, {1, 1}, 7);
for (const auto& edge : merged.graph().edges()) io.input_writeln(edge);

auto components = cyaron::Merger::component(10, 12, rng, {2, 4});
```

Graph indices start at zero and local vertex labels start at one. Merged
graphs must all agree on directedness. `component` takes the vertex and edge
counts per component and samples the number of components from the supplied
range. Directed components are weakly connected.

## Paragraphs and polygons

```cpp
io.input_writeln(rng.paragraph(3, {.word_count = {4, 8}}));

auto convex = cyaron::Polygon::convex_hull(50, rng);
auto simple = cyaron::Polygon::simple_polygon({{0, 0}, {4, 0}, {4, 4}, {0, 4}, {2, 2}});
io.input_writeln(convex);
io.output_writeln(simple.area(), simple.perimeter());
```

`paragraph` accepts a fixed or inclusive range of sentence counts. Configure
word counts, word lengths, and punctuation with `ParagraphOptions`.
`Polygon::convex_hull(points)` computes the hull of supplied points and
omits collinear boundary points. The random overload generates the requested
number of vertices in the unit square. `simple_polygon(points)` arranges
the input into a non-self-intersecting cycle by sorting two monotone chains.
Duplicate points and fully collinear inputs of three or more points are invalid.

## Additional graph generators

```cpp
auto tree = cyaron::Graph::tree(100, rng, {}, 0.5, 0.25);
auto multigraph = cyaron::Graph::from_degree_sequence({4, 4}, rng, {1, 100},
    /*self_loops=*/false, /*repeated_edges=*/true);
multigraph.switch_edges(100, rng, false, true);
auto matrix = multigraph.adjacency_matrix(0LL,
    [](long long current, const cyaron::Edge& edge) { return current + edge.weight; });
```

The tree fractions assign edges to a chain and a star before attaching the
remaining vertices at random. `tree_with_parents` accepts a custom parent
selector. `hack_spfa` builds the two-chain ladder from CYaRon and accepts an
extra edge count. `switch_edges` makes the requested number of attempts and
returns the number of successful switches while preserving every degree.
Undirected loops contribute two to the degree. Directed loops contribute one
to both the in-degree and out-degree. A custom adjacency matrix reducer can
aggregate parallel edges.

## Math and regex generators

```cpp
io.input_writeln(cyaron::factor(1000000007ULL).front().first);
io.input_writeln(cyaron::fibonacci(100));
io.input_writeln(cyaron::binomial(100, 50));
io.input_writeln(cyaron::random_regular(R"([A-Z]{2}-\d{4})", rng));
```

Primality testing is deterministic for 64-bit inputs. Factorization uses
Pollard's rho. Fibonacci numbers, binomial coefficients and Catalan numbers
are arbitrary precision. The math header also provides digit and palindrome
helpers, the prime sieve, Bézout coefficients, modular inverses, totients,
Möbius values, base conversion, English number names and anti-primes.

Regex generation supports ASCII literals and classes, character ranges,
alternation, grouping, participating numeric backreferences, outer anchors
and bounded or unbounded repetition. The repeat limit caps unbounded
quantifiers. Lookarounds, inline flags and Unicode classes are outside the
supported syntax. Unsupported patterns raise `std::invalid_argument`.

## Batch comparison and temporary files

```cpp
cyaron::IO temporary;
temporary.input_writeln(123);
temporary.output_gen(reference_command);

auto results = cyaron::Compare::program(temporary.input_filename(), *temporary.output_filename(),
    {{first_command, "first.out"}, {second_command, "second.out"}},
    cyaron::CompareMode::noip_style, std::chrono::seconds(1), 2);
```

`Compare::output` compares a batch of existing files against one answer.
`Compare::program` supports parallel execution and returns results in job order.
`noip_style` trims trailing whitespace on each line and ignores trailing blank
lines. `Compare::grade` includes the first mismatch position in this mode.
`Compare::grade_files` accepts a custom grading callable.

Default-constructed `IO` owns temporary input and output files and removes
them on destruction. Named files can use `{}` as a data ID placeholder.
`input_clear_content(position)` and `output_clear_content(position)` truncate
at a byte offset, then continue writing at the end. `IOOptions::separator`
controls the separator between emitted values.

`process_args(argc, argv, rng)` recognizes `--randseed=VALUE`. The
`cyaron::log` namespace provides configurable verbosity and custom sinks.
