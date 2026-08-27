#include "cyaron/cyaron.hpp"

int main() {
    cyaron::Random rng(20260824);
    cyaron::IO io({.file_prefix = "generated/dag", .data_id = 1, .disable_output = true, .make_dirs = true});
    const auto graph = cyaron::Graph::dag(50, 120, rng, {.repeated_edges = false, .weight = {1, 20}});
    io.input_writeln(graph.vertex_count(), graph.edge_count());
    for (const auto& edge : graph.edges()) io.input_writeln(edge);
}
