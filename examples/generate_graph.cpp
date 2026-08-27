#include "cyaron/cyaron.hpp"

int main() {
    cyaron::Random rng(20260824);
    cyaron::IO io({.file_prefix = "generated/graph", .data_id = 1, .disable_output = true, .make_dirs = true});

    const auto graph = cyaron::Graph::connected(
        100, 250, rng, {.directed = false, .self_loops = false, .repeated_edges = false, .weight = {1, 1000}});
    io.input_writeln(graph.vertex_count(), graph.edge_count());
    for (const auto& edge : graph.edges()) io.input_writeln(edge);
}
