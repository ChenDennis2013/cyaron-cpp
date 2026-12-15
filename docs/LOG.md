# 日志 Log

[文档目录](USAGE.md) · 头文件 `<cyaron/log.hpp>`

生成大量数据时，可以在每次写文件后打印一条进度。传多个参数时以空格分隔。

```cpp
cyaron::log::set_normal();
cyaron::log::print("开始生成");
cyaron::log::info("已写入", 5, "组");
cyaron::log::warn("剩余空间较小");
cyaron::log::error("标程退出异常");
cyaron::log::debug("抽样用种子", 42);
```

`set_normal()` 是默认设置，关闭 `debug`。`set_verbose()` 开启全部五个级别。`set_quiet()` 只保留 `print`、`error`。默认 `warn` 和 `error` 写到标准错误，其他级别写到标准输出。

也能用 `register_logfunc(name, sink)` 新增或替换通道，之后用 `log(name, args...)` 输出。回调类型 `cyaron::log::Sink` 接受一段已格式化的 `std::string_view`。传空回调可删除该通道。

```cpp
cyaron::log::register_logfunc("cases", [](std::string_view text) {
    std::clog << "[数据] " << text << '\n';
});
cyaron::log::log("cases", "第", 3, "组");
cyaron::log::register_logfunc("cases", {});
```
