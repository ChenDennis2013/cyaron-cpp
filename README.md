# cyaron-cpp

cyaron-cpp 是受 [CYaRon](https://github.com/luogu-dev/cyaron) 启发的 C++20 竞赛数据生成库。可以生成图、字符串、点集和区间询问，运行标程生成答案，或批量对拍。

库的实现全在头文件中。在项目根目录运行下面的命令，就能用现成示例生成五组输入。

```bash
g++ -std=c++20 -O2 -static -Iinclude examples/generate_points.cpp -o generate_points
./generate_points
```

Windows 下用 MinGW-w64 的 `g++`，将输出文件名改为 `generate_points.exe`，再运行 `.\generate_points.exe`。生成的文件是 `generated/data1.in` 到 `generated/data5.in`。

## 开始使用

- [中文使用手册](docs/USAGE.md) 按模块查阅接口和示例。
- [点集生成示例](examples/generate_points.cpp) 从固定种子的随机数到写文件。
- [图生成示例](examples/generate_graph.cpp) 演示带权随机图。
- [DAG 生成示例](examples/generate_dag.cpp) 演示有向无环图。

## 构建和测试

```bash
cmake -S . -B build -DCMAKE_CXX_FLAGS=-O2 -DCMAKE_EXE_LINKER_FLAGS=-static -DCYARON_BUILD_EXAMPLES=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
