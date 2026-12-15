#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <numbers>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {

struct Point {
    long double x;
    long double y;

    bool operator==(const Point&) const = default;
};

class Polygon {
public:
    explicit Polygon(std::vector<Point> points = {}) : points_(std::move(points)) {
        validate(points_);
    }

    [[nodiscard]] const std::vector<Point>& points() const noexcept { return points_; }

    [[nodiscard]] std::string to_str() const {
        std::ostringstream out;
        out << *this;
        return out.str();
    }

    [[nodiscard]] long double area() const {
        long double twice_area = 0;
        for (std::size_t i = 2; i < points_.size(); ++i) {
            twice_area += cross(points_.front(), points_[i - 1], points_[i]);
        }
        return std::abs(twice_area) / 2;
    }

    [[nodiscard]] long double perimeter() const {
        if (points_.size() < 2) return 0;
        long double result = 0;
        Point previous = points_.back();
        for (const auto& point : points_) {
            result += std::hypot(point.x - previous.x, point.y - previous.y);
            previous = point;
        }
        return result;
    }

    friend std::ostream& operator<<(std::ostream& out, const Polygon& polygon) {
        for (std::size_t i = 0; i < polygon.points_.size(); ++i) {
            if (i != 0) out << '\n';
            out << polygon.points_[i].x << ' ' << polygon.points_[i].y;
        }
        return out;
    }

    // Andrew's monotone chain. Collinear boundary points are omitted.
    static Polygon convex_hull(std::vector<Point> points, bool keep_collinear = false) {
        sort_points(points);
        points.erase(std::unique(points.begin(), points.end()), points.end());
        if (points.size() < 3) return Polygon(std::move(points));
        if (keep_collinear && std::all_of(points.begin() + 1, points.end() - 1, [&](Point point) {
                return cross(points.front(), points.back(), point) == 0;
            })) return Polygon(std::move(points));
        std::vector<Point> hull;
        hull.reserve(points.size());
        const auto append = [&](Point point, std::size_t start) {
            while (hull.size() >= start + 2) {
                const auto turn = cross(hull[hull.size() - 2], hull.back(), point);
                if (turn > 0 || (keep_collinear && turn == 0)) break;
                hull.pop_back();
            }
            hull.push_back(point);
        };
        for (const auto& point : points) append(point, 0);
        const auto start = hull.size() - 1;
        for (std::size_t i = points.size() - 1; i > 0; --i) append(points[i - 1], start);
        hull.pop_back();
        return Polygon(std::move(hull));
    }

    // Put one point in each angular sector of the circle in [0, 1]^2.
    static Polygon convex_hull(std::size_t count, Random& rng = default_random()) {
        std::vector<Point> points;
        points.reserve(count);
        const auto step = count == 0 ? 0 : 2 * std::numbers::pi_v<long double> / count;
        const auto offset = rng.real(0.0L, 2 * std::numbers::pi_v<long double>);
        for (std::size_t i = 0; i < count; ++i) {
            const auto angle = offset + step * (i + rng.real(0.125L, 0.875L));
            points.push_back({0.5L + 0.48L * std::cos(angle), 0.5L + 0.48L * std::sin(angle)});
        }
        return Polygon(std::move(points));
    }

    template <class MapX, class MapY>
    static Polygon convex_hull(std::size_t count, Random& rng, MapX&& map_x, MapY&& map_y,
                               bool keep_collinear = false) {
        if (count == 0) return Polygon{};
        auto samples = count;
        for (int attempt = 0; attempt < 5; ++attempt) {
            auto candidates = convex_hull(samples, rng);
            for (auto& point : candidates.points_) {
                point = {static_cast<long double>(std::invoke(map_x, point.x)),
                         static_cast<long double>(std::invoke(map_y, point.y))};
            }
            auto hull = convex_hull(std::move(candidates.points_), keep_collinear);
            if (hull.points_.size() >= count) {
                std::size_t remaining = hull.points_.size();
                std::vector<Point> selected;
                selected.reserve(count);
                for (const auto& point : hull.points_) {
                    const auto needed = count - selected.size();
                    if (needed == 0) break;
                    if (needed == remaining || rng.integer<std::size_t>(0, remaining - 1) < needed) {
                        selected.push_back(point);
                    }
                    --remaining;
                }
                return Polygon(std::move(selected));
            }
            if (samples > std::numeric_limits<std::size_t>::max() / 2) break;
            samples *= 2;
        }
        throw std::invalid_argument("coordinate mappings produced too few hull vertices");
    }

    // The two chains lie on opposite sides of the line joining the extreme points.
    static Polygon simple_polygon(std::vector<Point> points) {
        sort_points(points);
        if (std::adjacent_find(points.begin(), points.end()) != points.end()) {
            throw std::invalid_argument("simple polygon requires distinct points");
        }
        if (points.size() < 3) return Polygon(std::move(points));
        const auto first = points.front();
        const auto last = points.back();
        const auto side = [&](Point point) { return cross(first, last, point); };
        std::vector<Point> result;
        result.reserve(points.size());
        result.push_back(first);
        bool noncollinear = false;
        for (std::size_t i = 1; i + 1 < points.size(); ++i) {
            const auto turn = side(points[i]);
            if (turn != 0) noncollinear = true;
            if (turn <= 0) result.push_back(points[i]);
        }
        if (!noncollinear) throw std::invalid_argument("simple polygon requires noncollinear points");
        result.push_back(last);
        for (std::size_t i = points.size() - 2; i > 0; --i) {
            if (side(points[i]) > 0) result.push_back(points[i]);
        }
        return Polygon(std::move(result));
    }

private:
    static void validate(const std::vector<Point>& points) {
        for (const auto& [x, y] : points) {
            if (!std::isfinite(x) || !std::isfinite(y)) throw std::invalid_argument("point must be finite");
        }
    }

    static void sort_points(std::vector<Point>& points) {
        validate(points);
        std::sort(points.begin(), points.end(), [](Point a, Point b) {
            return a.x < b.x || (a.x == b.x && a.y < b.y);
        });
    }

    static long double cross(Point origin, Point a, Point b) {
        return (a.x - origin.x) * (b.y - origin.y) - (a.y - origin.y) * (b.x - origin.x);
    }

    std::vector<Point> points_;
};

}  // namespace cyaron
