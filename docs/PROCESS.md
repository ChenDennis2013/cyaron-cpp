# 进程返回值 ProcessResult

[文档目录](USAGE.md) · 头文件 `<cyaron/process.hpp>`

通过 [IO](IO.md) 运行带超时的标程时，可以读取 `ProcessResult`。

```cpp
const auto result = io.output_gen("./std", std::chrono::milliseconds(500));
if (result.timed_out) {
    std::cerr << "标程超时\n";
} else if (result.exit_code != 0) {
    std::cerr << "标程异常退出\n";
}
```

`timed_out` 表示是否超时，初始值为 `false`。`exit_code` 存放退出码，初始值为 `-1`，超时或异常结束的取值可能随平台变化。

Linux 通过 `/bin/sh` 运行命令，Windows 通过 `cmd.exe`，需要使用相应的命令语法和路径写法。[Compare](COMPARE.md) 的运行结果也包含同名字段。
