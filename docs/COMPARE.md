# 对拍 Compare

[文档目录](USAGE.md) · 头文件 `<cyaron/compare.hpp>`

已经有标程输出和待测输出时，直接比较两个文件即可。第一个参数是标准答案，第二个参数是待测输出。

```cpp
using cyaron::Compare;
using cyaron::CompareMode;
bool accepted = Compare::equal("data1.out", "candidate.out");
auto results = Compare::output("data1.out", {"a.out", "b.out"});
```

`Compare::output` 按输入路径顺序返回一组布尔值。比较时默认按词元判定，也可以显式选择规则。

```cpp
Compare::equal("a.out", "b.out", CompareMode::exact);  // 比较每一个字节
Compare::equal("a.out", "b.out", CompareMode::tokens); // 将空白视为词元分隔符
Compare::equal("a.out", "b.out", CompareMode::trim_trailing_whitespace);
Compare::equal("a.out", "b.out", CompareMode::noip_style);
```

`trim_trailing_whitespace` 忽略每行末尾的空格、制表符和回车，末尾单个换行可省略。`noip_style` 还会忽略文件末尾的空行，每行内部的空白仍参与比较。

## 运行待测程序

```cpp
auto one = Compare::run("data1.in", "data1.out", "./candidate", "candidate.out",
                        CompareMode::noip_style, std::chrono::seconds(2));
if (one.accepted) std::cout << "通过\n";

auto all = Compare::program("data1.in", "data1.out",
    {{"./a", "a.out"}, {"./b", "b.out"}}, CompareMode::tokens,
    std::chrono::seconds(2), 2);  // 两个工作线程，返回顺序与任务相同
```

每个任务是 `CompareJob{command, output_file}`，不同任务必须使用独立的输出路径，且不能覆盖输入或标准答案。`CompareResult` 保存 `accepted`、`timed_out`、`exit_code` 和 `output_file`。程序退出码为 0 且答案相符才通过。省略超时参数时程序无时间限制，省略工作线程数时使用一个线程。

## 直接判断一段文字

```cpp
auto grade = Compare::grade("123\n", "124\n", CompareMode::noip_style);
if (!grade.accepted) std::cerr << grade.message << '\n';

auto custom = Compare::grade_files("data1.out", "candidate.out",
    [](std::string_view actual, std::string_view expected) -> cyaron::GradeResult {
        return Compare::grade(expected, actual, CompareMode::tokens);
    });
```

`grade` 接收文本，NOIP 模式会报告首个不同的行列位置，或提示行数不同。`grade_files` 读取文件后调用自定义 `Compare::Grader`。回调参数顺序为待测文本、标准答案，返回 `GradeResult{accepted, message}`。

## 原版参数风格

```cpp
cyaron::Compare::output({"a.out", "b.out"}, {.std = "data1.out"});
cyaron::Compare::program({"./a", "./b"},
    {.input = &io, .std_program = "./std", .max_workers = 2});
```

`std` 可以是路径或 `IO` 对象。`program` 接受 `std` 或 `std_program`，也可给单个候选项传 `CompareProgram{command, timeout}`。默认判题器为 `NOIPStyle`，也可指定 `FullText`。答案不同时抛出 `CompareMismatch`。
