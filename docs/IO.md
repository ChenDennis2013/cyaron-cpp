# 输入输出 IO

[文档目录](USAGE.md) · 头文件 `<cyaron/io.hpp>`

先准备一组文件。下面的生成器把输入写到 `generated/data1.in`，然后运行标程生成 `generated/data1.out`。

```cpp
cyaron::IO io({.file_prefix = "generated/data", .data_id = 1, .make_dirs = true});
io.input_writeln(3);
io.input_write(10, 20);   // 停留在当前行
io.input_writeln(30);     // 第二行最终是 10 20 30
int status = io.output_gen("./std");
```

Windows 下可将标程命令改为 `".\\std.exe"`。如果已知答案，可以用 `output_write(args...)` 和 `output_writeln(args...)` 直接写到输出文件。写入接口支持任意数量的值，字符串整体写入，容器逐项展开。只调用 `input_writeln()` 或 `output_writeln()` 会写一行空行。

## 选择文件名

```cpp
cyaron::IO temporary;  // 创建一对临时文件，对象析构时删除
cyaron::IO named("test.in", "test.out");
cyaron::IO input_only("test.in");  // 显式路径构造时只传输入路径，就不启用输出
cyaron::IO custom({
    .input_file = "case{}.txt", .output_file = "answer{}.txt", .data_id = 7,
    .separator = ","
});  // case7.txt、answer7.txt，同一行的值用逗号分隔
```

使用前缀时，也能加 `input_suffix` 和 `output_suffix` 改默认的 `.in` 和 `.out`。设置 `file_prefix` 会按前缀方案生成路径。设置 `disable_output = true` 可关闭输出，`make_dirs = true` 会自动建立父目录。显式路径构造的第三个参数 `make_dirs` 默认也是 `false`。文件对象支持移动构造和移动赋值。

## 查询、截断和超时

```cpp
const auto& input = io.input_filename();
const auto& output = io.output_filename();  // std::optional，可以没有输出路径
if (io.output_enabled()) {
    io.output_clear_content();               // 清空输出文件
    auto result = io.output_gen("./std", std::chrono::milliseconds(2000));
    if (result.timed_out) std::cerr << "标程超时\n";
}
io.input_clear_content(1);  // 保留输入文件的第一个字节，之后仍可继续追加
io.flush();                 // 让别的程序看到当前写入的内容
io.close();                 // 关闭打开的文件流
```

`input_clear_content(position = 0)` 和 `output_clear_content(position = 0)` 使用实际文件的字节偏移，超过文件大小抛出 `std::out_of_range`。运行标程时会刷新输入，并用程序的标准输出覆盖答案文件。单参数 `output_gen(command)` 返回退出码，带超时参数的版本返回 [ProcessResult](PROCESS.md)，也接受可选的毫秒时长。

原版同名的 `flush_buffer()` 等价于 `flush()`。需要按原版规则追加标程输出时，传 `cyaron::OutputGenOptions{.time_limit = 2.0, .replace_EOL = true}`。时间单位为秒，省略时不限时。默认将 CRLF 和单独的 CR 转为 LF，超时会抛出异常。
