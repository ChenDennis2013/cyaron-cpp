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
