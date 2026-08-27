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

## CMake

```powershell
cmake -S . -B build-ninja -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build-ninja
```

库本身是 header-only；使用时只需把 `include/` 加入 include path。
