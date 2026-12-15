# cyaron-cpp 使用手册

[返回项目首页](../README.md)

先写一个生成器，向 `data1.in` 写入一个整数 `n`，再写入 `n` 个随机整数。

```cpp
#include <cyaron/cyaron.hpp>

int main() {
    cyaron::Random rng(42);  // 固定种子，便于复现
    cyaron::IO io({.file_prefix = "data", .data_id = 1, .disable_output = true});

    const int n = rng.integer(3, 8);
    io.input_writeln(n);
    io.input_writeln(rng.repeatable_vectors(n, {{1, 100}}));
}
```

把上面的程序保存为项目根目录下的 `generate.cpp`，用 `g++ -std=c++20 -O2 -static -Iinclude generate.cpp -o generate` 编译，再运行 `./generate`。Windows 下输出到 `generate.exe` 并运行 `.\generate.exe`。各模块页中的短例子可放进 `main`，所用的 `rng` 和 `io` 可按上面的方式创建。模块页写有独立头文件，也可以统一包含 `<cyaron/cyaron.hpp>`。

## 生成并检查数据

- [输入输出 IO](IO.md) 写入输入、运行标程和管理文件。
- [对拍 Compare](COMPARE.md) 比较输出、执行候选程序及批量对拍。
- [进程返回值 ProcessResult](PROCESS.md) 读取退出码和超时状态。

## 生成器

- [随机数、字符串和向量 Random](RANDOM.md) 固定种子、采样、字符串、段落和多维向量。
- [字符串 String](STRING.md) 用原版的入口生成单词、句子和段落。
- [向量 Vector](VECTOR.md) 用原版的模式生成整点或浮点向量。
- [正则表达式 Regex](REGEX.md) 按模式生成字符串。
- [图 Graph](GRAPH.md) 手动加边、随机图、树、DAG 和按度数构图。
- [图合并 Merger](MERGER.md) 合并子图、添加跨图边和生成连通分量。
- [多边形 Polygon](POLYGON.md) 凸包、简单多边形、面积和周长。
- [区间询问 RangeQuery](QUERY.md) 多维区间和附带更新值的询问。
- [序列 Sequence](SEQUENCE.md) 按公式计算并缓存序列项。

## 其他工具

- [数学 Math](MATH.md) 大整数计数、素数、因式分解、数位和数论。
- [日志 Log](LOG.md) 调节输出级别和注册输出函数。
- [工具函数 Utils](UTILS.md) 解析种子参数、转换整数、按行处理及引用路径。

## 从原版 CYaRon 迁移

```cpp
cyaron::process_args(argc, argv);
auto g = cyaron::Graph::graph(10, 16, {.directed = true, .weight_limit = {5, 20}});
auto label = cyaron::String::random({3, 8}, cyaron::ALPHABET_CAPITAL);
auto points = cyaron::Vector::random_unique_vector(5, {10, {-5, 5}});
```

原版的关键字参数在 C++20 中用指定成员初始化表达，例如 `{.directed = true}`。兼容入口使用当前线程的默认随机源，可以用 `cyaron::default_random().seed(value)` 设置种子。原有的显式 `Random&` 重载独立保留。相同数值的种子在 C++ 内可复现，随机结果和 Python 实现可能不同。
