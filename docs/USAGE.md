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
