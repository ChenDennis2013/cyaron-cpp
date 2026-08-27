#pragma once

#include <algorithm>
#include <cstddef>
#include <ostream>
#include <sstream>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {

struct Edge {
    int from;
    int to;
    long long weight = 1;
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
        std::vector<std::vector<long long>> matrix(vertex_count_ + 1,
                                                    std::vector<long long>(vertex_count_ + 1, absent));
        for (const auto& edge : edges_) {
            matrix[edge.from][edge.to] = edge.weight;
            if (!directed_) matrix[edge.to][edge.from] = edge.weight;
        }
        return matrix;
    }

    void add_edge(int from, int to, long long weight = 1) {
        validate_vertex(from);
        validate_vertex(to);
        edges_.push_back({from, to, weight});
    }

    static Graph random(int vertex_count, std::size_t edge_count, Random& rng,
                        GraphOptions options = {}) {
        validate_options(vertex_count, edge_count, options);
        Graph result(vertex_count, options.directed);
        std::set<std::pair<int, int>> used;
        while (result.edge_count() < edge_count) {
            int from = rng.integer(1, vertex_count);
            int to = rng.integer(1, vertex_count);
            if (!options.self_loops && from == to) continue;
            const auto key = canonical_edge(from, to, options.directed);
            if (!options.repeated_edges && !used.insert(key).second) continue;
            result.add_edge(from, to, rng.integer(options.weight.low, options.weight.high));
        }
        return result;
    }

    // Generates a connected undirected graph, or a weakly connected directed graph.
    static Graph connected(int vertex_count, std::size_t edge_count, Random& rng,
                           GraphOptions options = {}) {
        if (vertex_count == 0) {
            if (edge_count != 0) throw std::invalid_argument("empty graph cannot have edges");
            return Graph(0, options.directed);
        }
        if (edge_count < static_cast<std::size_t>(vertex_count - 1)) {
            throw std::invalid_argument("connected graph needs at least vertex_count - 1 edges");
        }
        validate_options(vertex_count, edge_count, options);
        Graph result = tree(vertex_count, rng, options);
        std::set<std::pair<int, int>> used;
        if (!options.repeated_edges) {
            for (const auto& edge : result.edges_) used.insert(canonical_edge(edge.from, edge.to, options.directed));
        }
        while (result.edge_count() < edge_count) {
            int from = rng.integer(1, vertex_count);
            int to = rng.integer(1, vertex_count);
            if (!options.self_loops && from == to) continue;
            const auto key = canonical_edge(from, to, options.directed);
            if (!options.repeated_edges && !used.insert(key).second) continue;
            result.add_edge(from, to, rng.integer(options.weight.low, options.weight.high));
        }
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

    static Graph dag(int vertex_count, std::size_t edge_count, Random& rng,
                     GraphOptions options = {}) {
        if (vertex_count < 0) throw std::invalid_argument("vertex count cannot be negative");
        if (options.weight.low > options.weight.high) throw std::invalid_argument("weight range is inverted");
        options.directed = true;
        options.self_loops = false;
        if (edge_count > static_cast<std::size_t>(vertex_count) * static_cast<std::size_t>(vertex_count - 1) / 2) {
            throw std::invalid_argument("too many edges for a DAG");
        }
        Graph result(vertex_count, true);
        std::set<std::pair<int, int>> used;
        while (result.edge_count() < edge_count) {
            int from = rng.integer(1, vertex_count);
            int to = rng.integer(1, vertex_count);
            if (from == to) continue;
            if (from > to) std::swap(from, to);
            if (!options.repeated_edges && !used.insert({from, to}).second) continue;
            result.add_edge(from, to, rng.integer(options.weight.low, options.weight.high));
        }
        return result;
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

private:
    static std::pair<int, int> canonical_edge(int from, int to, bool directed) {
        if (!directed && from > to) std::swap(from, to);
        return {from, to};
    }

    static void validate_options(int vertex_count, std::size_t edge_count, const GraphOptions& options) {
        if (vertex_count <= 0 && edge_count != 0) throw std::invalid_argument("graph must have vertices");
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

}  // namespace cyaron
