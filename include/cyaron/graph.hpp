#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <optional>
#include <ostream>
#include <queue>
#include <set>
#include <sstream>
#include <tuple>
#include <unordered_set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {

struct Edge {
    int from;
    int to;
    long long weight = 1;

    [[nodiscard]] int start() const noexcept { return from; }
    [[nodiscard]] int end() const noexcept { return to; }
    static std::string unweighted_edge(const Edge& edge) {
        return std::to_string(edge.from) + ' ' + std::to_string(edge.to);
    }
};

inline std::ostream& operator<<(std::ostream& stream, const Edge& edge) {
    return stream << edge.from << ' ' << edge.to << ' ' << edge.weight;
}

struct GraphOptions {
    bool directed = false;
    bool self_loops = false;
    bool repeated_edges = false;
    Range<long long> weight = {1, 1};
};

struct DirectedDegree {
    int in;
    int out;
};

struct GraphGenerationOptions {
    bool directed = false;
    std::optional<bool> self_loop;
    std::optional<bool> repeated_edges;
    bool loop = false;
    PositionRange<long long, 1> weight_limit{1};
    std::function<long long()> weight_gen;
    std::function<int(int)> father_gen;
    std::size_t extra_edge = 2;
};

struct DegreeSequenceOptions {
    bool self_loop = false;
    bool repeated_edges = false;
    PositionRange<long long, 1> weight_limit{1};
    std::function<long long()> weight_gen;
    std::size_t iter_limit = 1'000'000;
};

class Graph;

template <class T = long long>
struct GraphMatrix {
    std::vector<std::vector<T>> matrix;

    explicit GraphMatrix(std::vector<std::vector<T>> values) : matrix(std::move(values)) {}
    explicit GraphMatrix(const Graph& graph, T default_value = static_cast<T>(-1));
    template <class Merge>
    GraphMatrix(const Graph& graph, T default_value, Merge merge);

    decltype(auto) operator()(std::size_t u, std::size_t v) const { return matrix.at(u).at(v); }
    auto begin() const { return matrix.begin(); }
    auto end() const { return matrix.end(); }

    friend std::ostream& operator<<(std::ostream& out, const GraphMatrix& value) {
        for (std::size_t i = 1; i < value.matrix.size(); ++i) {
            if (i != 1) out << '\n';
            for (std::size_t j = 1; j < value.matrix[i].size(); ++j) {
                if (j != 1) out << ' ';
                out << value.matrix[i][j];
            }
        }
        return out;
    }
};

class Graph {
public:
    explicit Graph(int vertex_count, bool directed = false)
        : vertex_count_(vertex_count), directed_(directed) {
        if (vertex_count < 0) throw std::invalid_argument("vertex count cannot be negative");
    }

    [[nodiscard]] int vertex_count() const noexcept { return vertex_count_; }
    [[nodiscard]] bool directed() const noexcept { return directed_; }
    [[nodiscard]] std::size_t edge_count() const noexcept { return edges_.size(); }
    [[nodiscard]] const std::vector<Edge>& edges() const noexcept { return edges_; }

    std::vector<Edge> iterate_edges() const {
        auto result = edges_;
        if (!directed_) for (auto& edge : result) {
            if (edge.from > edge.to) std::swap(edge.from, edge.to);
        }
        std::stable_sort(result.begin(), result.end(), [](const Edge& a, const Edge& b) { return a.from < b.from; });
        return result;
    }

    template <class Output>
    std::string to_str(bool shuffle, Output output) const {
        auto result = iterate_edges();
        if (shuffle) {
            auto& rng = default_random();
            auto labels = vertex_count_ == 0 ? std::vector<int>{} : rng.permutation(1, vertex_count_);
            for (auto& edge : result) {
                edge.from = labels[edge.from - 1];
                edge.to = labels[edge.to - 1];
            }
            rng.shuffle(result);
            if (!directed_) for (auto& edge : result) {
                if (rng.integer(0, 1) == 0) std::swap(edge.from, edge.to);
            }
        }
        std::ostringstream out;
        for (std::size_t i = 0; i < result.size(); ++i) {
            if (i != 0) out << '\n';
            out << std::invoke(output, std::as_const(result[i]));
        }
        return out.str();
    }

    std::string to_str(bool shuffle = false) const {
        return to_str(shuffle, [](const Edge& edge) {
            return Edge::unweighted_edge(edge) + ' ' + std::to_string(edge.weight);
        });
    }

    friend std::ostream& operator<<(std::ostream& out, const Graph& graph) { return out << graph.to_str(); }

    template <class T, class Merge>
    GraphMatrix<T> to_matrix(T default_value, Merge merge) const {
        const auto size = static_cast<std::size_t>(vertex_count_) + 1;
        GraphMatrix<T> result{std::vector(size, std::vector<T>(size, default_value))};
        for (auto edge : edges_) {
            if (!directed_ && edge.from > edge.to) std::swap(edge.from, edge.to);
            auto&& value = result.matrix[edge.from][edge.to];
            value = std::invoke(merge, value, edge);
        }
        return result;
    }

    GraphMatrix<> to_matrix(long long default_value = -1) const {
        return to_matrix(default_value, [](long long, const Edge& edge) { return edge.weight; });
    }

    std::string to_string(bool shuffle_output, Random& rng, bool include_weight = true) const {
        std::vector<int> labels(vertex_count_ + 1);
        for (int i = 1; i <= vertex_count_; ++i) labels[i] = i;
        std::vector<Edge> output = edges_;
        if (shuffle_output) {
            rng.shuffle(output);
            std::vector<int> shuffled(labels.begin() + 1, labels.end());
            rng.shuffle(shuffled);
            for (int i = 1; i <= vertex_count_; ++i) labels[i] = shuffled[i - 1];
        }
        std::ostringstream stream;
        for (std::size_t i = 0; i < output.size(); ++i) {
            if (i != 0) stream << '\n';
            stream << labels[output[i].from] << ' ' << labels[output[i].to];
            if (include_weight) stream << ' ' << output[i].weight;
        }
        return stream.str();
    }

    std::vector<std::vector<long long>> adjacency_matrix(long long absent = -1) const {
        return adjacency_matrix(absent, [](long long, const Edge& edge) { return edge.weight; });
    }

    template <class T, class Merge>
    std::vector<std::vector<T>> adjacency_matrix(T absent, Merge merge) const {
        const auto size = static_cast<std::size_t>(vertex_count_) + 1;
        std::vector<std::vector<T>> matrix(size, std::vector<T>(size, absent));
        for (const auto& edge : edges_) {
            auto&& forward = matrix[edge.from][edge.to];
            forward = merge(forward, edge);
            if (!directed_ && edge.from != edge.to) {
                const Edge reverse{edge.to, edge.from, edge.weight};
                auto&& backward = matrix[edge.to][edge.from];
                backward = merge(backward, reverse);
            }
        }
        return matrix;
    }

    // Each successful switch preserves the degree of every vertex.
    std::size_t switch_edges(std::size_t attempts, Random& rng,
                             bool self_loops = false, bool repeated_edges = false) {
        if (attempts == 0 || edges_.size() < 2) return 0;
        const auto key = [&](const Edge& edge) {
            const auto [from, to] = canonical_edge(edge.from, edge.to, directed_);
            return std::uint64_t(from) * vertex_count_ + to;
        };
        std::unordered_set<std::uint64_t> used;
        if (!repeated_edges) used.reserve(edges_.size());
        for (const auto& edge : edges_) {
            if (!self_loops && edge.from == edge.to) throw std::invalid_argument("graph contains a self loop");
            if (!repeated_edges && !used.insert(key(edge)).second) throw std::invalid_argument("graph contains repeated edges");
        }
        std::size_t changed = 0;
        for (std::size_t i = 0; i < attempts; ++i) {
            const auto a = rng.integer<std::size_t>(0, edges_.size() - 1);
            auto b = rng.integer<std::size_t>(0, edges_.size() - 2);
            if (b >= a) ++b;
            auto first = edges_[a];
            auto second = edges_[b];
            if (!directed_ && rng.integer(0, 1)) std::swap(first.from, first.to);
            if (!directed_ && rng.integer(0, 1)) std::swap(second.from, second.to);
            const auto old_first = key(first);
            const auto old_second = key(second);
            std::swap(first.to, second.to);
            if (!self_loops && (first.from == first.to || second.from == second.to)) continue;
            const auto new_first = key(first);
            const auto new_second = key(second);
            if ((new_first == old_first && new_second == old_second) ||
                (new_first == old_second && new_second == old_first)) continue;
            if (!repeated_edges) {
                const auto blocked = [&](std::uint64_t edge) {
                    return edge != old_first && edge != old_second && used.contains(edge);
                };
                if (new_first == new_second || blocked(new_first) || blocked(new_second)) continue;
                auto first_node = used.extract(old_first);
                auto second_node = used.extract(old_second);
                first_node.value() = new_first;
                second_node.value() = new_second;
                used.insert(std::move(first_node));
                used.insert(std::move(second_node));
            }
            edges_[a] = first;
            edges_[b] = second;
            ++changed;
        }
        return changed;
    }

    void add_edge(int from, int to, long long weight = 1) {
        validate_vertex(from);
        validate_vertex(to);
        edges_.push_back({from, to, weight});
    }

    template <class WeightGenerator>
    void reweight(WeightGenerator&& weight) {
        for (auto& edge : edges_) edge.weight = std::invoke(weight, std::as_const(edge));
    }

    static Graph graph(int point_count, std::size_t edge_count, const GraphGenerationOptions& options = {}) {
        return apply_weights(random(point_count, edge_count, default_random(), generation_options(options, true, true)), options);
    }

    static Graph DAG(int point_count, std::size_t edge_count, const GraphGenerationOptions& options = {}) {
        auto config = generation_options(options, false, true);
        config.directed = true;
        auto& rng = default_random();
        if (options.loop) return apply_weights(connected(point_count, edge_count, rng, config), options);
        return apply_weights(make_dag(point_count, edge_count, rng, config, true, config.self_loops), options);
    }

    static Graph UDAG(int point_count, std::size_t edge_count, const GraphGenerationOptions& options = {}) {
        auto config = generation_options(options, true, true);
        config.directed = false;
        return apply_weights(connected(point_count, edge_count, default_random(), config), options);
    }

    static Graph connected(int point_count, std::size_t edge_count, const GraphGenerationOptions& options = {}) {
        return options.directed ? DAG(point_count, edge_count, options) : UDAG(point_count, edge_count, options);
    }

    static Graph tree(int point_count, double chain = 0, double flower = 0,
                      const GraphGenerationOptions& options = {}) {
        auto& rng = default_random();
        auto config = generation_options(options, false, false);
        if (!options.father_gen) return apply_weights(tree(point_count, rng, config, chain, flower), options);
        if (!(chain >= 0 && flower >= 0 && chain + flower <= 1)) {
            throw std::invalid_argument("invalid tree shape fractions");
        }
        const int edges = point_count > 0 ? point_count - 1 : 0;
        const auto chain_edges = static_cast<int>(edges * chain);
        const auto flower_edges = static_cast<int>(edges * flower);
        return apply_weights(tree_with_parents(point_count, rng, [&](int child) {
            if (child - 2 < chain_edges) return child - 1;
            if (child - 2 < chain_edges + flower_edges) return 1;
            return options.father_gen(child);
        }, config), options);
    }

    static Graph chain(int point_count, const GraphGenerationOptions& options = {}) {
        return tree(point_count, 1, 0, options);
    }

    static Graph flower(int point_count, const GraphGenerationOptions& options = {}) {
        return tree(point_count, 0, 1, options);
    }

    static Graph binary_tree(int point_count, double left = 0, double right = 0,
                             const GraphGenerationOptions& options = {}) {
        return apply_weights(binary_tree(point_count, default_random(), generation_options(options, false, false),
                                          left, right), options);
    }

    static Graph forest(int point_count, int tree_count, const GraphGenerationOptions& options = {}) {
        if (tree_count < 1 || tree_count > point_count) throw std::invalid_argument("invalid tree count");
        auto tree_graph = tree(point_count, 0, 0, options);
        tree_graph.edges_ = default_random().sample(std::move(tree_graph.edges_), point_count - tree_count);
        return tree_graph;
    }

    static Graph hack_spfa(int point_count, const GraphGenerationOptions& options = {}) {
        return apply_weights(hack_spfa(point_count, default_random(), generation_options(options, true, true),
                                        options.extra_edge), options);
    }

    static Graph from_degree_sequence(const std::vector<int>& degree_sequence,
        std::optional<std::size_t> n_iter = std::nullopt, const DegreeSequenceOptions& options = {}) {
        return finish_degree_sequence(from_degree_sequence(degree_sequence, default_random(), degree_weight(options),
                                                           options.self_loop, options.repeated_edges), n_iter, options);
    }

    static Graph from_degree_sequence(const std::vector<DirectedDegree>& degree_sequence,
        std::optional<std::size_t> n_iter = std::nullopt, const DegreeSequenceOptions& options = {}) {
        return finish_degree_sequence(from_directed_degree_sequence(degree_sequence, default_random(), degree_weight(options),
                                                                    options.self_loop, options.repeated_edges), n_iter, options);
    }

    static Graph random(int vertex_count, std::size_t edge_count, Random& rng,
                        GraphOptions options = {}) {
        validate_options(vertex_count, edge_count, options);
        Graph result(vertex_count, options.directed);
        result.fill_edges(edge_count, rng, options);
        return result;
    }

    // Generates a connected undirected graph, or a weakly connected directed graph.
    static Graph connected(int vertex_count, std::size_t edge_count, Random& rng,
                           GraphOptions options = {}) {
        validate_options(vertex_count, edge_count, options);
        if (vertex_count == 0) return Graph(0, options.directed);
        if (edge_count < static_cast<std::size_t>(vertex_count - 1)) {
            throw std::invalid_argument("connected graph needs at least vertex_count - 1 edges");
        }
        Graph result = tree(vertex_count, rng, options);
        result.fill_edges(edge_count, rng, options);
        return result;
    }

    // Every vertex i (2 <= i <= n) attaches to a uniformly selected earlier vertex.
    static Graph tree(int vertex_count, Random& rng, GraphOptions options = {}) {
        if (vertex_count < 0) throw std::invalid_argument("vertex count cannot be negative");
        options.self_loops = false;
        options.repeated_edges = false;
        Graph result(vertex_count, options.directed);
        for (int vertex = 2; vertex <= vertex_count; ++vertex) {
            int parent = rng.integer(1, vertex - 1);
            int child = vertex;
            if (options.directed && rng.integer(0, 1) != 0) std::swap(parent, child);
            result.add_edge(parent, child, rng.integer(options.weight.low, options.weight.high));
        }
        return result;
    }

    static Graph tree(int vertex_count, Random& rng, GraphOptions options,
                      double chain_fraction, double flower_fraction) {
        if (!(chain_fraction >= 0 && flower_fraction >= 0 && chain_fraction + flower_fraction <= 1)) {
            throw std::invalid_argument("invalid tree shape fractions");
        }
        validate_options(vertex_count, 0, options);
        Graph result(vertex_count, options.directed);
        if (vertex_count < 2) return result;
        const auto edges = vertex_count - 1;
        const auto chain_edges = static_cast<int>(edges * chain_fraction);
        const auto flower_edges = static_cast<int>(edges * flower_fraction);
        result.edges_.reserve(edges);
        for (int i = 0; i < edges; ++i) {
            const int child = i + 2;
            int parent = 1;
            if (i < chain_edges) parent = child - 1;
            else if (i >= chain_edges + flower_edges) parent = rng.integer(1, child - 1);
            result.edges_.push_back({parent, child, rng.integer(options.weight.low, options.weight.high)});
        }
        return result;
    }

    template <class ParentGenerator>
    static Graph tree_with_parents(int vertex_count, Random& rng, ParentGenerator&& parent_for,
                                   GraphOptions options = {}) {
        validate_options(vertex_count, 0, options);
        Graph result(vertex_count, options.directed);
        if (vertex_count < 2) return result;
        result.edges_.reserve(vertex_count - 1);
        for (int i = 0; i < vertex_count - 1; ++i) {
            const int child = i + 2;
            const auto parent = std::invoke(parent_for, child);
            if (parent < 1 || parent >= child) throw std::invalid_argument("invalid tree parent");
            result.edges_.push_back({static_cast<int>(parent), child,
                                     rng.integer(options.weight.low, options.weight.high)});
        }
        return result;
    }

    static Graph hack_spfa(int vertex_count, Random& rng, GraphOptions options = {},
                           std::size_t extra_edges = 2) {
        validate_options(vertex_count, 0, options);
        Graph result(vertex_count, options.directed);
        const int half = vertex_count / 2;
        const int offset = half + vertex_count % 2;
        const auto append = [&](int from, int to) {
            result.edges_.push_back({from, to, rng.integer(options.weight.low, options.weight.high)});
        };
        for (int i = 1; i < half; ++i) {
            append(i, i + 1);
            append(i + offset, i + offset + 1);
        }
        for (int i = 1; i <= half; ++i) append(i, i + offset);
        if (extra_edges > result.edges_.max_size() - result.edge_count()) {
            throw std::length_error("too many SPFA edges");
        }
        validate_options(vertex_count, result.edge_count() + extra_edges, options);
        result.fill_edges(result.edge_count() + extra_edges, rng, options);
        return result;
    }

    static Graph chain(int vertex_count, Random& rng, GraphOptions options = {}) {
        if (vertex_count < 0) throw std::invalid_argument("vertex count cannot be negative");
        Graph result(vertex_count, options.directed);
        for (int vertex = 2; vertex <= vertex_count; ++vertex) {
            int from = vertex - 1;
            int to = vertex;
            if (options.directed && rng.integer(0, 1) != 0) std::swap(from, to);
            result.add_edge(from, to, rng.integer(options.weight.low, options.weight.high));
        }
        return result;
    }

    static Graph binary_tree(int vertex_count, Random& rng, GraphOptions options = {},
                             double left = 0, double right = 0) {
        if (!(left >= 0 && right >= 0 && left + right <= 1)) {
            throw std::invalid_argument("invalid binary tree side probabilities");
        }
        validate_options(vertex_count, 0, options);
        Graph result(vertex_count, options.directed);
        if (vertex_count < 2) return result;
        result.edges_.reserve(vertex_count - 1);
        std::vector<int> left_slots{1};
        std::vector<int> right_slots{1};
        const double left_probability = left + (1 - left - right) / 2;
        for (std::int64_t child = 2; child <= vertex_count; ++child) {
            auto& slots = rng.real(0.0, 1.0) < left_probability ? left_slots : right_slots;
            const auto index = rng.integer<std::size_t>(0, slots.size() - 1);
            const int parent = slots[index];
            slots[index] = slots.back();
            slots.pop_back();
            const int vertex = static_cast<int>(child);
            result.edges_.push_back({parent, vertex, rng.integer(options.weight.low, options.weight.high)});
            left_slots.push_back(vertex);
            right_slots.push_back(vertex);
        }
        return result;
    }

    static Graph dag(int vertex_count, std::size_t edge_count, Random& rng,
                     GraphOptions options = {}) {
        return make_dag(vertex_count, edge_count, rng, options, false);
    }

    // Vertex 1 reaches all vertices, with labels in topological order.
    static Graph connected_dag(int vertex_count, std::size_t edge_count, Random& rng,
                               GraphOptions options = {}) {
        return make_dag(vertex_count, edge_count, rng, options, true);
    }

    static Graph forest(int vertex_count, int tree_count, Random& rng,
                        GraphOptions options = {}) {
        if (tree_count < 1 || tree_count > vertex_count) throw std::invalid_argument("invalid tree count");
        if (options.weight.low > options.weight.high) throw std::invalid_argument("weight range is inverted");
        Graph result(vertex_count, options.directed);
        for (int vertex = tree_count + 1; vertex <= vertex_count; ++vertex) {
            const int parent = rng.integer(1, vertex - 1);
            result.add_edge(parent, vertex, rng.integer(options.weight.low, options.weight.high));
        }
        return result;
    }

    static Graph flower(int vertex_count, Random& rng, GraphOptions options = {}, int center = 1) {
        if (vertex_count < 0 || center < 1 || center > vertex_count) {
            throw std::invalid_argument("invalid flower graph center");
        }
        Graph result(vertex_count, options.directed);
        for (int vertex = 1; vertex <= vertex_count; ++vertex) {
            if (vertex == center) continue;
            int from = center;
            int to = vertex;
            if (options.directed && rng.integer(0, 1) != 0) std::swap(from, to);
            result.add_edge(from, to, rng.integer(options.weight.low, options.weight.high));
        }
        return result;
    }

    // Havel–Hakimi construction for a simple undirected graph.
    static Graph from_degree_sequence(const std::vector<int>& degrees, Random& rng,
                                      Range<long long> weight = {1, 1}) {
        const int n = degree_vertex_count(degrees.size(), weight);
        using Entry = std::pair<int, int>;
        std::vector<Entry> entries;
        std::uint64_t sum = 0;
        for (std::size_t i = 0; i < degrees.size(); ++i) {
            validate_degree(degrees[i], n);
            sum += degrees[i];
            if (degrees[i] != 0) entries.emplace_back(degrees[i], static_cast<int>(i + 1));
        }
        if (sum % 2 != 0) throw std::invalid_argument("undirected degree sum must be even");

        Graph result(n);
        reserve_degree_edges(result, sum / 2);
        std::priority_queue<Entry> active(std::less<Entry>{}, std::move(entries));
        std::vector<Entry> updated;
        while (!active.empty()) {
            const auto [degree, from] = active.top();
            active.pop();
            if (static_cast<std::size_t>(degree) > active.size()) {
                throw std::invalid_argument("undirected degree sequence is not graphical");
            }
            // Delay reinsertion so a vertex cannot be selected twice for this source.
            updated.clear();
            for (int i = 0; i < degree; ++i) {
                const auto [residual, to] = active.top();
                active.pop();
                result.edges_.push_back({from, to, rng.integer(weight.low, weight.high)});
                if (residual > 1) updated.emplace_back(residual - 1, to);
            }
            for (const auto& entry : updated) active.push(entry);
        }
        return result;
    }

    // Kleitman–Wang construction for a simple directed graph.
    static Graph from_directed_degree_sequence(const std::vector<DirectedDegree>& degrees,
                                               Random& rng, Range<long long> weight = {1, 1},
                                               bool self_loops = false) {
        const int n = degree_vertex_count(degrees.size(), weight);
        using Entry = std::tuple<int, int, int>;
        std::set<Entry, std::greater<>> sources;
        std::set<Entry, std::greater<>> targets;
        const auto insert = [&](int in, int out, int vertex) {
            if (out != 0) sources.emplace(out, in, vertex);
            if (in != 0) targets.emplace(in, out, vertex);
        };
        std::uint64_t in_sum = 0;
        std::uint64_t out_sum = 0;
        for (std::size_t i = 0; i < degrees.size(); ++i) {
            const auto [in, out] = degrees[i];
            if (in < 0 || out < 0 || in > n - !self_loops || out > n - !self_loops) {
                throw std::invalid_argument("directed degree is outside the allowed range");
            }
            in_sum += in;
            out_sum += out;
        }
        if (in_sum != out_sum) throw std::invalid_argument("directed degree sums must match");
        for (std::size_t i = 0; i < degrees.size(); ++i) {
            insert(degrees[i].in, degrees[i].out, static_cast<int>(i + 1));
        }

        Graph result(n, true);
        reserve_degree_edges(result, out_sum);
        std::vector<Entry> updated;
        while (!sources.empty()) {
            const auto [out, in, from] = *sources.begin();
            sources.erase(sources.begin());
            if (in != 0) {
                targets.erase({in, out, from});
                if (self_loops) targets.emplace(in, 0, from);
            }
            if (static_cast<std::size_t>(out) > targets.size()) {
                throw std::invalid_argument("directed degree sequence is not graphical");
            }
            updated.clear();
            for (int i = 0; i < out; ++i) {
                const auto [target_in, target_out, to] = *targets.begin();
                targets.erase(targets.begin());
                if (target_out != 0) sources.erase({target_out, target_in, to});
                result.edges_.push_back({from, to, rng.integer(weight.low, weight.high)});
                updated.emplace_back(target_in - 1, target_out, to);
            }
            if (!self_loops) insert(in, 0, from);
            for (const auto& [target_in, target_out, to] : updated) insert(target_in, target_out, to);
        }
        return result;
    }

    static Graph from_degree_sequence(const std::vector<int>& degrees, Random& rng,
                                      Range<long long> weight, bool self_loops, bool repeated_edges) {
        if (!self_loops && !repeated_edges) return from_degree_sequence(degrees, rng, weight);
        const int n = degree_vertex_count(degrees.size(), weight);
        std::uint64_t sum = 0;
        std::vector<std::pair<int, int>> entries;
        for (std::size_t i = 0; i < degrees.size(); ++i) {
            const int degree = degrees[i];
            if (degree < 0 || (!repeated_edges && std::int64_t(degree) > std::int64_t(n) + 1)) {
                throw std::invalid_argument("undirected degree is outside the allowed range");
            }
            sum += degree;
            if (degree != 0) entries.emplace_back(degree, static_cast<int>(i + 1));
        }
        if (sum % 2 != 0) throw std::invalid_argument("undirected degree sum must be even");
        if (!repeated_edges) {
            std::sort(entries.begin(), entries.end(), std::greater<>{});
            auto residuals = degrees;
            std::size_t loop_count = 0;
            // For a fixed loop count, reducing the largest eligible degrees minimizes
            // the residual sequence in the majorization order.
            while (loop_count < entries.size() && entries[loop_count].first >= n) {
                residuals[entries[loop_count++].second - 1] -= 2;
            }
            for (;;) {
                if (graphical(residuals)) {
                    auto result = from_degree_sequence(residuals, rng, weight);
                    reserve_degree_edges(result, sum / 2);
                    for (std::size_t i = 0; i < loop_count; ++i) {
                        const int vertex = entries[i].second;
                        result.edges_.push_back({vertex, vertex, rng.integer(weight.low, weight.high)});
                    }
                    return result;
                }
                if (loop_count >= entries.size() || entries[loop_count].first < 2) break;
                residuals[entries[loop_count++].second - 1] -= 2;
            }
            throw std::invalid_argument("undirected degree sequence is not graphical");
        }
        if (!self_loops && std::any_of(entries.begin(), entries.end(), [&](const auto& entry) {
                return static_cast<std::uint64_t>(entry.first) > sum / 2;
            })) {
            throw std::invalid_argument("undirected degree sequence requires a self loop");
        }
        Graph result(n);
        reserve_degree_edges(result, sum / 2);
        if (self_loops) {
            int pending = 0;
            for (auto [degree, vertex] : entries) {
                if (pending != 0) {
                    result.edges_.push_back({pending, vertex, rng.integer(weight.low, weight.high)});
                    --degree;
                    pending = 0;
                }
                for (int i = 0; i < degree / 2; ++i) {
                    result.edges_.push_back({vertex, vertex, rng.integer(weight.low, weight.high)});
                }
                if (degree % 2 != 0) pending = vertex;
            }
            return result;
        }
        std::priority_queue active(std::less<std::pair<int, int>>{}, std::move(entries));
        while (!active.empty()) {
            auto first = active.top();
            active.pop();
            auto second = active.top();
            active.pop();
            result.edges_.push_back({first.second, second.second, rng.integer(weight.low, weight.high)});
            if (--first.first) active.push(first);
            if (--second.first) active.push(second);
        }
        return result;
    }

    static Graph from_directed_degree_sequence(const std::vector<DirectedDegree>& degrees,
        Random& rng, Range<long long> weight, bool self_loops, bool repeated_edges) {
        if (!repeated_edges) return from_directed_degree_sequence(degrees, rng, weight, self_loops);
        const int n = degree_vertex_count(degrees.size(), weight);
        std::uint64_t incoming = 0, outgoing = 0;
        for (const auto& [in, out] : degrees) {
            if (in < 0 || out < 0) throw std::invalid_argument("directed degrees must be nonnegative");
            incoming += in;
            outgoing += out;
        }
        if (incoming != outgoing) throw std::invalid_argument("directed degree sums must match");
        using Entry = std::pair<std::uint64_t, int>;
        std::set<Entry, std::greater<>> sources, targets, totals;
        auto remaining = degrees;
        const auto update = [&](int i, bool insert) {
            const auto [in, out] = remaining[i];
            const auto change = [&](auto& set, std::uint64_t value) {
                if (value == 0) return;
                if (insert) set.emplace(value, i);
                else set.erase({value, i});
            };
            change(sources, out);
            change(targets, in);
            if (!self_loops) change(totals, std::uint64_t(in) + out);
        };
        for (int i = 0; i < n; ++i) {
            if (!self_loops && std::uint64_t(degrees[i].in) + degrees[i].out > outgoing) {
                throw std::invalid_argument("directed degree sequence requires a self loop");
            }
            update(i, true);
        }
        Graph result(n, true);
        reserve_degree_edges(result, outgoing);
        const auto choose = [](const auto& set, int excluded) {
            auto first = set.begin();
            if (first->second == excluded) ++first;
            return first->second;
        };
        for (; outgoing > 0; --outgoing) {
            int from = sources.begin()->second;
            int to = targets.begin()->second;
            if (!self_loops) {
                const auto [total, forced] = *totals.begin();
                const auto second = std::next(totals.begin());
                if (total == outgoing && second != totals.end() && second->first == outgoing) {
                    from = remaining[forced].out > 0 ? forced : second->second;
                    to = from == forced ? second->second : forced;
                } else if (total == outgoing && remaining[forced].out != 0) {
                    from = forced;
                    to = choose(targets, from);
                } else if (total == outgoing) {
                    to = forced;
                    from = choose(sources, to);
                } else {
                    to = choose(targets, from);
                }
            }
            result.edges_.push_back({from + 1, to + 1, rng.integer(weight.low, weight.high)});
            update(from, false);
            if (to != from) update(to, false);
            --remaining[from].out;
            --remaining[to].in;
            update(from, true);
            if (to != from) update(to, true);
        }
        return result;
    }

private:
    friend class Merger;
    friend class SwitchGraph;

    static GraphOptions generation_options(const GraphGenerationOptions& options, bool loops, bool repeats) {
        return {options.directed, options.self_loop.value_or(loops), options.repeated_edges.value_or(repeats),
                options.weight_gen ? Range<long long>{1, 1} : static_cast<Range<long long>>(options.weight_limit)};
    }

    static Graph apply_weights(Graph graph, const GraphGenerationOptions& options) {
        if (options.weight_gen) for (auto& edge : graph.edges_) edge.weight = options.weight_gen();
        return graph;
    }

    static Range<long long> degree_weight(const DegreeSequenceOptions& options) {
        return options.weight_gen ? Range<long long>{1, 1} : static_cast<Range<long long>>(options.weight_limit);
    }

    static Graph finish_degree_sequence(Graph graph, std::optional<std::size_t> attempts,
                                         const DegreeSequenceOptions& options) {
        if (!attempts && graph.edge_count() > 1) {
            const auto n = static_cast<std::uint64_t>(graph.vertex_count());
            const auto m = static_cast<std::uint64_t>(graph.edge_count());
            const auto pairs = n * (n - 1) / (graph.directed() ? 1 : 2) + n * options.self_loop;
            const auto slots = options.repeated_edges ? pairs + m - 1 : pairs;
            long double log_choices = 0;
            for (std::uint64_t i = 0, end = std::min(m, slots - m); i < end; ++i) {
                log_choices += std::log(static_cast<long double>(slots - i)) - std::log(static_cast<long double>(i + 1));
            }
            attempts = static_cast<std::size_t>(std::clamp(log_choices / std::log(static_cast<long double>(m)),
                                                           0.0L, static_cast<long double>(options.iter_limit)));
        }
        graph.switch_edges(std::min(attempts.value_or(0), options.iter_limit), default_random(),
                           options.self_loop, options.repeated_edges);
        if (options.weight_gen) for (auto& edge : graph.edges_) edge.weight = options.weight_gen();
        return graph;
    }

    // Erdős–Gallai inequalities with a single sweep over the sorted degree sequence.
    static bool graphical(std::vector<int> degrees) {
        std::sort(degrees.begin(), degrees.end(), std::greater<>{});
        const auto n = degrees.size();
        std::vector<std::uint64_t> prefix(n + 1);
        for (std::size_t i = 0; i < n; ++i) {
            if (degrees[i] < 0 || static_cast<std::size_t>(degrees[i]) >= n) return false;
            prefix[i + 1] = prefix[i] + degrees[i];
        }
        auto cutoff = n;
        for (std::size_t k = 1; k <= n; ++k) {
            while (cutoff > k && static_cast<std::size_t>(degrees[cutoff - 1]) < k) --cutoff;
            if (cutoff < k) cutoff = k;
            if (prefix[k] > std::uint64_t(k) * (cutoff - 1) + prefix[n] - prefix[cutoff]) return false;
        }
        return true;
    }

    static Graph make_dag(int vertex_count, std::size_t edge_count, Random& rng,
                          GraphOptions options, bool connected, bool self_loops = false) {
        if (vertex_count < 0) throw std::invalid_argument("vertex count cannot be negative");
        if (options.weight.low > options.weight.high) throw std::invalid_argument("weight range is inverted");
        const auto n = static_cast<std::uint64_t>(vertex_count);
        const auto capacity = n < 2 ? n * self_loops : n * (n - 1) / 2 + n * self_loops;
        if ((capacity == 0 && edge_count != 0) || (!options.repeated_edges && edge_count > capacity)) {
            throw std::invalid_argument("too many edges for a DAG");
        }
        if (connected && n > 0 && edge_count < n - 1) {
            throw std::invalid_argument("connected DAG needs at least vertex_count - 1 edges");
        }
        options.directed = true;
        options.self_loops = self_loops;
        Graph result(vertex_count, true);
        if (connected) {
            result.edges_.reserve(edge_count);
            for (std::uint64_t to = 2; to <= n; ++to) {
                const auto child = static_cast<int>(to);
                result.edges_.push_back({rng.integer(1, child - 1), child,
                                         rng.integer(options.weight.low, options.weight.high)});
            }
        }
        result.fill_edges(edge_count, rng, options, true);
        return result;
    }

    static int degree_vertex_count(std::size_t size, Range<long long> weight) {
        if (size > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            throw std::length_error("too many vertices in degree sequence");
        }
        if (weight.low > weight.high) throw std::invalid_argument("weight range is inverted");
        return static_cast<int>(size);
    }

    static void validate_degree(int degree, int vertices) {
        if (degree < 0 || degree >= vertices) {
            throw std::invalid_argument("degree is outside the range for a simple graph");
        }
    }

    static void reserve_degree_edges(Graph& graph, std::uint64_t count) {
        if (count > graph.edges_.max_size()) throw std::length_error("too many edges in degree sequence");
        graph.edges_.reserve(static_cast<std::size_t>(count));
    }

    void fill_edges(std::size_t count, Random& rng, const GraphOptions& options, bool dag = false) {
        if (count == edges_.size()) return;
        const auto n = static_cast<std::uint64_t>(vertex_count_);
        const auto capacity = n * (n - 1) / (directed_ && !dag ? 1 : 2) +
                              (options.self_loops ? n : 0);
        if (capacity == 0) throw std::invalid_argument("no valid edge");
        edges_.reserve(count);
        const auto key = [&](int from, int to) {
            const auto [u, v] = canonical_edge(from, to, directed_ && !dag);
            return u * n + v;
        };
        const auto append = [&](int from, int to) {
            edges_.push_back({from, to, rng.integer(options.weight.low, options.weight.high)});
        };
        std::unordered_set<std::uint64_t> used;
        if (!options.repeated_edges) {
            for (const auto& edge : edges_) used.insert(key(edge.from, edge.to));
            auto available = capacity - edges_.size();
            if (count - edges_.size() > available / 2) {
                const auto first_new = edges_.size();
                for (std::int64_t u = 1; u <= vertex_count_; ++u) {
                    const auto first = directed_ && !dag ? 1 : u + !options.self_loops;
                    for (auto v = first; v <= vertex_count_; ++v) {
                        if ((u == v && !options.self_loops) || used.contains(key(u, v))) continue;
                        const auto needed = count - edges_.size();
                        if (needed == available || rng.integer<std::uint64_t>(0, available - 1) < needed) {
                            if (!directed_ && u != v && rng.integer(0, 1)) append(v, u);
                            else append(u, v);
                        }
                        --available;
                    }
                }
                rng.shuffle(edges_.begin() + first_new, edges_.end());
                return;
            }
            used.reserve(count);
        }
        while (edges_.size() < count) {
            int from = rng.integer(1, vertex_count_);
            int to = rng.integer(1, vertex_count_);
            if (from == to && !options.self_loops) continue;
            if (!directed_ && options.self_loops && !options.repeated_edges) {
                if (from > to) continue;
                if (from != to && rng.integer(0, 1)) std::swap(from, to);
            }
            if (dag && from > to) std::swap(from, to);
            if (!options.repeated_edges && !used.insert(key(from, to)).second) continue;
            append(from, to);
        }
    }

    static std::pair<int, int> canonical_edge(int from, int to, bool directed) {
        if (!directed && from > to) std::swap(from, to);
        return {from, to};
    }

    static void validate_options(int vertex_count, std::size_t edge_count, const GraphOptions& options) {
        if (vertex_count < 0 || (vertex_count == 0 && edge_count != 0)) throw std::invalid_argument("graph must have vertices");
        if (options.weight.low > options.weight.high) throw std::invalid_argument("weight range is inverted");
        if (!options.repeated_edges) {
            std::size_t max_edges = options.directed
                ? static_cast<std::size_t>(vertex_count) * static_cast<std::size_t>(vertex_count - 1)
                : static_cast<std::size_t>(vertex_count) * static_cast<std::size_t>(vertex_count - 1) / 2;
            if (options.self_loops) max_edges += static_cast<std::size_t>(vertex_count);
            if (edge_count > max_edges) throw std::invalid_argument("too many edges without repetition");
        }
    }

    void validate_vertex(int vertex) const {
        if (vertex < 1 || vertex > vertex_count_) throw std::out_of_range("vertex is outside the graph");
    }

    int vertex_count_;
    bool directed_;
    std::vector<Edge> edges_;
};

template <class T>
GraphMatrix<T>::GraphMatrix(const Graph& graph, T default_value)
    : GraphMatrix(graph, default_value, [](const T&, const Edge& edge) { return static_cast<T>(edge.weight); }) {}

template <class T>
template <class Merge>
GraphMatrix<T>::GraphMatrix(const Graph& graph, T default_value, Merge merge)
    : matrix(std::move(graph.to_matrix(std::move(default_value), std::move(merge)).matrix)) {}

class SwitchGraph {
public:
    using Endpoint = std::pair<int, int>;

    explicit SwitchGraph(const std::vector<Endpoint>& edges = {}, bool directed = false) : graph_(0, directed) {
        graph_.edges_.reserve(edges.size());
        for (const auto& [from, to] : edges) insert(from, to);
    }

    [[nodiscard]] std::size_t edge_count() const noexcept { return graph_.edge_count(); }

    [[nodiscard]] std::vector<Endpoint> get_edges() const {
        std::vector<Endpoint> result;
        result.reserve(edge_count());
        for (const auto& edge : graph_.edges()) {
            result.push_back(Graph::canonical_edge(edge.from, edge.to, graph_.directed()));
        }
        return result;
    }

    void insert(int u, int v) {
        if (u <= 0 || v <= 0) throw std::out_of_range("vertex must have a positive label");
        graph_.edges_.push_back({u, v});
        graph_.vertex_count_ = std::max({graph_.vertex_count_, u, v});
    }

    void remove(int u, int v) {
        const auto key = Graph::canonical_edge(u, v, graph_.directed());
        auto& edges = graph_.edges_;
        const auto it = std::find_if(edges.begin(), edges.end(), [&](const Edge& edge) {
            return Graph::canonical_edge(edge.from, edge.to, graph_.directed()) == key;
        });
        if (it == edges.end()) throw std::out_of_range("edge does not exist");
        *it = edges.back();
        edges.pop_back();
    }

    std::size_t switch_once(bool self_loop = false, bool repeated_edges = false,
                            Random& rng = default_random()) {
        return graph_.switch_edges(1, rng, self_loop, repeated_edges);
    }

    static SwitchGraph from_undirected_degree_sequence(const std::vector<int>& degrees,
        bool self_loop = false, bool repeated_edges = false) {
        return SwitchGraph(Graph::from_degree_sequence(degrees, default_random(), {1, 1}, self_loop, repeated_edges));
    }

    static SwitchGraph from_directed_degree_sequence(const std::vector<DirectedDegree>& degrees,
        bool self_loop = false, bool repeated_edges = false) {
        return SwitchGraph(Graph::from_directed_degree_sequence(
            degrees, default_random(), {1, 1}, self_loop, repeated_edges));
    }

private:
    explicit SwitchGraph(Graph graph) : graph_(std::move(graph)) {}

    Graph graph_;
};

}  // namespace cyaron
