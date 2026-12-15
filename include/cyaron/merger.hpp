#pragma once

#include <functional>
#include <initializer_list>
#include <limits>
#include <span>

#include "cyaron/graph.hpp"

namespace cyaron {

class Merger {
public:
    struct Vertex {
        std::size_t graph;
        int label;
    };

    Merger(std::initializer_list<std::reference_wrapper<const Graph>> graphs)
        : Merger(std::span<const std::reference_wrapper<const Graph>>(graphs.begin(), graphs.size())) {}

    template <class... Graphs> requires (std::same_as<Graphs, Graph> && ...)
    explicit Merger(const Graph& first, const Graphs&... rest) : Merger({first, rest...}) {}

    explicit Merger(std::span<const std::reference_wrapper<const Graph>> graphs)
        : graph_(0, !graphs.empty() && graphs.front().get().directed()) {
        offsets_.reserve(graphs.size() + 1);
        std::size_t edge_count = 0;
        for (const Graph& graph : graphs) {
            if (graph.directed() != graph_.directed()) {
                throw std::invalid_argument("merged graphs must agree on directedness");
            }
            offsets_.push_back(graph_.vertex_count());
            if (graph.vertex_count() > std::numeric_limits<int>::max() - graph_.vertex_count()) {
                throw std::length_error("too many vertices in merged graph");
            }
            if (graph.edge_count() > graph_.edges_.max_size() - edge_count) {
                throw std::length_error("too many edges in merged graph");
            }
            graph_.vertex_count_ += graph.vertex_count();
            edge_count += graph.edge_count();
        }
        offsets_.push_back(graph_.vertex_count());
        graph_.edges_.reserve(edge_count);
        for (std::size_t i = 0; i < graphs.size(); ++i) append(graph_, graphs[i].get(), offsets_[i]);
    }

    [[nodiscard]] const Graph& graph() const noexcept { return graph_; }

    std::string to_str(bool shuffle = false) const { return graph_.to_str(shuffle); }

    template <class Output>
    std::string to_str(bool shuffle, Output output) const { return graph_.to_str(shuffle, std::move(output)); }

    friend std::ostream& operator<<(std::ostream& out, const Merger& merger) { return out << merger.graph_; }

    [[nodiscard]] int label(Vertex vertex) const {
        if (vertex.graph >= offsets_.size() - 1 || vertex.label < 1 ||
            vertex.label > offsets_[vertex.graph + 1] - offsets_[vertex.graph]) {
            throw std::out_of_range("invalid vertex in merged graph");
        }
        return offsets_[vertex.graph] + vertex.label;
    }

    void add_edge(Vertex from, Vertex to, long long weight = 1) {
        graph_.add_edge(label(from), label(to), weight);
    }

    static Graph component(int point_count, std::size_t edge_count, int component_count = 2,
                           const GraphGenerationOptions& options = {}) {
        return component(point_count, edge_count, Range<int>{component_count, component_count}, options);
    }

    static Graph component(int point_count, std::size_t edge_count, Range<int> component_count,
                           const GraphGenerationOptions& options = {}) {
        if (component_count.low < 0) throw std::invalid_argument("invalid component count");
        const auto count = default_random().integer(component_count.low, component_count.high);
        if (point_count < 0 || (point_count != 0 && count > std::numeric_limits<int>::max() / point_count)) {
            throw std::invalid_argument("invalid component size");
        }
        Graph result(count * point_count, options.directed);
        if (count != 0 && edge_count > result.edges_.max_size() / count) throw std::length_error("too many edges");
        result.edges_.reserve(count * edge_count);
        for (int i = 0; i < count; ++i) append(result, Graph::graph(point_count, edge_count, options), i * point_count);
        return result;
    }

    static Graph component(int vertices, std::size_t edges, Random& rng,
                           Range<int> count = {2, 2}, GraphOptions options = {}) {
        if (vertices < 1 || count.low < 0) throw std::invalid_argument("invalid component size");
        const auto components = rng.integer(count.low, count.high);
        if (components > std::numeric_limits<int>::max() / vertices) {
            throw std::length_error("too many vertices in merged graph");
        }
        Graph result(components * vertices, options.directed);
        if (components != 0 && edges > result.edges_.max_size() / components) {
            throw std::length_error("too many edges in merged graph");
        }
        if (components != 0) Graph::validate_options(vertices, edges, options);
        if (components != 0 && edges < static_cast<std::size_t>(vertices - 1)) {
            throw std::invalid_argument("component needs at least vertices - 1 edges");
        }
        result.edges_.reserve(components * edges);
        if (vertices == 1 && edges == 0) return result;
        for (int i = 0; i < components; ++i) {
            append(result, Graph::connected(vertices, edges, rng, options), i * vertices);
        }
        return result;
    }

private:
    static void append(Graph& target, const Graph& source, int offset) {
        for (const auto& edge : source.edges()) {
            target.edges_.push_back({edge.from + offset, edge.to + offset, edge.weight});
        }
    }

    Graph graph_;
    std::vector<int> offsets_;
};

}  // namespace cyaron
