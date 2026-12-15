# 多边形 Polygon

[文档目录](USAGE.md) · 头文件 `<cyaron/polygon.hpp>`

`Point{x, y}` 的两个坐标都是 `long double`，可以用 `==` 比较坐标是否相同。已有按边界顺序排列的点时，直接交给构造函数。

```cpp
cyaron::Polygon square({{0, 0}, {4, 0}, {4, 4}, {0, 4}});
const auto& vertices = square.points();
io.input_writeln(square.area(), square.perimeter()); // 面积 16，周长 16
io.input_writeln(square);                            // 每行写一个 x y
```

`Polygon()` 创建空多边形。`area()` 和 `perimeter()` 把首尾顶点视作相连，返回 `long double`。`points()` 返回顶点向量的常量引用，可用 `<<` 直接输出坐标。

## 从点集构造

```cpp
std::vector<cyaron::Point> points{{0, 0}, {4, 0}, {4, 4}, {0, 4}, {2, 2}};
auto hull = cyaron::Polygon::convex_hull(points);
auto boundary = cyaron::Polygon::convex_hull(points, /*保留共线边界点=*/true);
auto simple = cyaron::Polygon::simple_polygon(points);
```

`convex_hull(points, keep_collinear = false)` 去掉重复点，并默认省略边上的共线点。`simple_polygon(points)` 用所有点构造不自交的边界，要求输入点互不相同，三个或更多点时不能全部共线。

## 随机凸多边形

```cpp
auto polygon = cyaron::Polygon::convex_hull(30, rng);  // 坐标在单位正方形中
auto to_grid = [](long double v) { return std::llround(v * 100000); };
auto integer_hull = cyaron::Polygon::convex_hull(30, rng, to_grid, to_grid);
```

带坐标映射的重载接收两个回调，分别映射横坐标和纵坐标，最后还可传 `keep_collinear`。如果重试后仍没有足够多的凸包顶点，会抛出 `std::invalid_argument`。
