# 工具函数 Utils

[文档目录](USAGE.md) · 头文件 `<cyaron/utils.hpp>`

可以用命令行参数为数据生成器指定种子。这段代码放在接收 `argc`、`argv` 的 `main` 中。

```cpp
cyaron::Random rng(42);
bool had_seed = cyaron::process_args(argc, argv, rng);
// 运行 ./generate --randseed=123 时用 123 作为种子
```

`process_args` 返回是否找到了对应的参数。非数字的值会转换为稳定的散列种子。

```cpp
auto values = cyaron::ati(std::vector<std::string>{"10", "-2", "7"}); // vector<int>
auto text = cyaron::make_unicode(123);  // 使用流输出得到 "123"
auto quoted = cyaron::escape_path("case files/data.in"); // 按当前平台的 Shell 引用路径

std::string output = "12  \n34\r\n\n";
auto lines = cyaron::strtolines(output); // 留下 "12" 和 "34"
```

`ati` 也接收数值区间，并将各项转换为 `int`。字符串无法完整解析成 `int` 时抛出 `std::invalid_argument`。`strtolines` 去掉各行末尾的空白，以及末尾的空行。结果是原文本上的视图，使用期间需要保留原文本。`make_unicode` 通过流输出转换成 `std::string`。`escape_path` 用于 Shell 命令中单独的路径参数。Windows 下不能按当前规则引用的路径会抛出 `std::invalid_argument`。
