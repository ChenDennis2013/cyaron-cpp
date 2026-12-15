#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "cyaron/cyaron.hpp"

int main() {
    const auto root = std::filesystem::temp_directory_path() / "cyaron_cpp_test";
    std::filesystem::remove_all(root);
    {
        cyaron::IO io({.file_prefix = (root / "cases" / "data").string(), .data_id = 2, .make_dirs = true});
        io.input_writeln(5, std::vector{1, 2, 3});
        io.output_writeln("answer", 42);
        io.flush();
    }
    std::ifstream input(root / "cases" / "data2.in");
    assert(std::string(std::istreambuf_iterator<char>(input), {}) == "5 1 2 3\n");
    std::ifstream output(root / "cases" / "data2.out");
    assert(std::string(std::istreambuf_iterator<char>(output), {}) == "answer 42\n");
    input.close();
    output.close();

    {
        cyaron::IO io(root / "reference.in", root / "reference.out");
        io.input_writeln(123);
        assert(io.output_gen("echo 233") == 0);
    }
    std::ifstream generated_output(root / "reference.out");
    const std::string reference_text(std::istreambuf_iterator<char>(generated_output), {});
    assert(reference_text.starts_with("233"));
    generated_output.close();

    {
        std::ofstream expected(root / "expected.out");
        expected << "233\n";
    }
    const auto accepted = cyaron::Compare::run(root / "reference.in", root / "expected.out",
                                               "echo 233", root / "actual.out");
    assert(accepted.accepted);
    const auto wrong = cyaron::Compare::run(root / "reference.in", root / "expected.out",
                                            "echo 234", root / "wrong.out");
    assert(!wrong.accepted && !wrong.timed_out && wrong.exit_code == 0);
#ifdef _WIN32
    const auto timeout = cyaron::Compare::run(root / "reference.in", root / "expected.out",
                                              "ping -n 5 127.0.0.1 > nul", root / "timeout.out",
                                              cyaron::CompareMode::tokens, std::chrono::milliseconds(20));
#else
    const auto timeout = cyaron::Compare::run(root / "reference.in", root / "expected.out",
                                              "sleep 1", root / "timeout.out",
                                              cyaron::CompareMode::tokens, std::chrono::milliseconds(20));
#endif
    assert(timeout.timed_out && !timeout.accepted);

    cyaron::Random rng(7);
    {
        const auto batch = cyaron::Compare::program(root / "reference.in", root / "expected.out",
            {{"echo 233", root / "batch1.out"}, {"echo 234", root / "batch2.out"}},
            cyaron::CompareMode::tokens, std::chrono::seconds(2), 2);
        assert(batch.size() == 2 && batch[0].accepted && !batch[1].accepted);
        const auto grades = cyaron::Compare::output(root / "expected.out",
            {root / "batch1.out", root / "batch2.out"});
        assert(grades.size() == 2 && grades[0] && !grades[1]);
        const auto custom = root / "noip.out";
        { std::ofstream file(custom, std::ios::binary); file << "233  \r\n\r\n"; }
        assert(cyaron::Compare::equal(root / "expected.out", custom, cyaron::CompareMode::noip_style));
        const auto mismatch = cyaron::Compare::grade("123\n", "124\n", cyaron::CompareMode::noip_style);
        assert(!mismatch.accepted && mismatch.message == "output differs at line 1, column 3");
        assert(cyaron::Compare::grade("one\ttwo\n", " one\r\n two\v", cyaron::CompareMode::tokens).accepted);
        assert(!cyaron::Compare::grade("one two", "onetwo", cyaron::CompareMode::tokens).accepted);
        assert(cyaron::Compare::grade("one \r\n", "one", cyaron::CompareMode::trim_trailing_whitespace).accepted);
        assert(!cyaron::Compare::grade("one\n\n", "one", cyaron::CompareMode::trim_trailing_whitespace).accepted);
        std::string large(32 * 1024, 'x');
        const auto large_expected = root / "large_expected.out";
        const auto large_actual = root / "large_actual.out";
        { std::ofstream file(large_expected, std::ios::binary); file << large << " one"; }
        { std::ofstream file(large_actual, std::ios::binary); file << large << "\r\n one\t"; }
        assert(cyaron::Compare::equal(large_expected, large_actual, cyaron::CompareMode::tokens));
        assert(!cyaron::Compare::equal(large_expected, large_actual, cyaron::CompareMode::exact));
    }
    std::filesystem::path temporary_path;
    {
        cyaron::IO io;
        temporary_path = io.input_filename();
        io.input_write("abcdef");
        io.input_clear_content(3);
        io.input_writeln("hello");
        io.output_writeln("answer");
        io.close();
        std::ifstream data(temporary_path);
        assert(std::string(std::istreambuf_iterator<char>(data), {}) == "abc hello\n");
    }
    assert(!std::filesystem::exists(temporary_path));

    constexpr auto expression = R"(^(?:cat|dog)-[A-Z]{2}\d{1,4}[^0-9]$)";
    const std::regex matcher(expression);
    for (int i = 0; i < 1000; ++i) {
        assert(std::regex_match(cyaron::random_regular(expression, rng), matcher));
    }
    const std::regex repeated_word(R"(([a-z]{3}):\1)");
    assert(std::regex_match(cyaron::random_regular(R"(([a-z]{3}):\1)", rng), repeated_word));
    assert(cyaron::is_perm(123, 321) && cyaron::is_palindromic(1221));
    assert(cyaron::is_pandigital(123456789) && !cyaron::is_pandigital(123456788));
    assert(cyaron::sof_digits(145) == 145 && cyaron::sos_digits(123) == 14);
    assert(cyaron::fibonacci(100).to_string() == "354224848179261915075");
    assert(cyaron::binomial(100, 50).to_string() == "100891344545564193334812497256");
    assert(cyaron::catalan_number(10) == cyaron::BigUnsigned(16796));
    assert(cyaron::is_prime(18446744073709551557ULL) && !cyaron::is_prime(-59));
    const auto factors = cyaron::factor(1000000007ULL * 1000000009ULL);
    assert(factors.size() == 2 && factors[0].first == 1000000007ULL && factors[1].first == 1000000009ULL);
    assert(cyaron::d(28) == 28 && cyaron::phi(100) == 40 && cyaron::miu(30) == -1);
    assert(cyaron::prime_sieve(11).back() == 7);
    assert(cyaron::perm(30, "abcde") == "bcade" && cyaron::dec2base(255, 16) == "FF");
    assert(cyaron::n2words(1000042) == "One Million Forty Two" && cyaron::mod_inverse(-3, 11) == 7);
    const auto [gcd, x, y] = cyaron::exgcd(-78, 30);
    assert(gcd == 6 && -78 * x + 30 * y == gcd);
    assert(cyaron::anti_primes_up_to(50) == (std::vector<std::uint64_t>{1, 2, 4, 6, 12, 24, 36, 48}));

    assert(rng.string(50, "ab").find_first_not_of("ab") == std::string::npos);
    const auto population = rng.permutation(1, 1000);
    const auto sample = rng.sample(population, 50);
    assert(sample.size() == 50 && std::set<int>(sample.begin(), sample.end()).size() == 50);
    assert(std::all_of(sample.begin(), sample.end(), [](int value) { return 1 <= value && value <= 1000; }));
    assert(rng.sample(population, 0).empty());
    const auto values = rng.unique_vectors(10, {{0, 4}, {0, 4}});
    assert(values.size() == 10);
    std::set<std::vector<long long>> distinct(values.begin(), values.end());
    assert(distinct.size() == values.size());
    const auto permutation = rng.permutation(1, 8);
    assert(permutation.size() == 8);
    const auto full_grid = rng.unique_vectors(10'000, {{-49, 50}, {0, 99}});
    distinct = {full_grid.begin(), full_grid.end()};
    assert(distinct.size() == 10'000);
    const auto full_range = rng.unique_vectors(32, {{std::numeric_limits<long long>::min(),
                                                     std::numeric_limits<long long>::max()}});
    distinct = {full_range.begin(), full_range.end()};
    assert(distinct.size() == 32);

    const auto dag = cyaron::Graph::dag(100, 4950, rng);
    std::set<std::pair<int, int>> arcs;
    for (const auto& edge : dag.edges()) {
        assert(edge.from < edge.to);
        arcs.emplace(edge.from, edge.to);
    }
    assert(arcs.size() == 4950);
    for (const std::size_t count : {99, 300, 4950}) {
        const auto connected_dag = cyaron::Graph::connected_dag(100, count, rng, {.weight = {-3, -3}});
        std::vector<int> indegree(101);
        arcs.clear();
        for (const auto& edge : connected_dag.edges()) {
            assert(edge.from < edge.to && edge.weight == -3);
            ++indegree[edge.to];
            arcs.emplace(edge.from, edge.to);
        }
        assert(arcs.size() == count && indegree[1] == 0);
        for (int vertex = 2; vertex <= 100; ++vertex) assert(indegree[vertex] > 0);
    }
    assert(cyaron::Graph::connected_dag(0, 0, rng).edge_count() == 0);
    assert(cyaron::Graph::connected_dag(1, 0, rng).edge_count() == 0);
    assert(cyaron::Graph::connected_dag(2, 5, rng, {.repeated_edges = true}).edge_count() == 5);
    bool too_few_dag_edges = false;
    try {
        (void)cyaron::Graph::connected_dag(4, 2, rng);
    } catch (const std::invalid_argument&) {
        too_few_dag_edges = true;
    }
    assert(too_few_dag_edges);
    const auto complete = cyaron::Graph::connected(100, 5050, rng, {.self_loops = true});
    arcs.clear();
    for (const auto& edge : complete.edges()) arcs.emplace(std::minmax(edge.from, edge.to));
    assert(arcs.size() == 5050);
    const std::vector<int> requested{2, 1, 2, 3, 0};
    const auto degree_graph = cyaron::Graph::from_degree_sequence(requested, rng, {-2, -2});
    std::vector<int> actual_degrees(requested.size());
    arcs.clear();
    for (const auto& edge : degree_graph.edges()) {
        assert(edge.from != edge.to && edge.weight == -2);
        arcs.emplace(std::minmax(edge.from, edge.to));
        ++actual_degrees[edge.from - 1];
        ++actual_degrees[edge.to - 1];
    }
    assert(actual_degrees == requested && arcs.size() == degree_graph.edge_count());
    for (unsigned mask = 0; mask < (1u << 10); ++mask) {
        std::vector<int> degrees(4);
        unsigned bit = 0;
        for (int u = 0; u < 4; ++u) {
            for (int v = u; v < 4; ++v) {
                if ((mask >> bit++) & 1) {
                    ++degrees[u];
                    ++degrees[v];
                }
            }
        }
        auto graph = cyaron::Graph::from_degree_sequence(degrees, rng, {1, 1}, true, false);
        graph.switch_edges(20, rng, true);
        arcs.clear();
        for (const auto& edge : graph.edges()) {
            arcs.emplace(std::minmax(edge.from, edge.to));
            --degrees[edge.from - 1];
            --degrees[edge.to - 1];
        }
        assert(arcs.size() == graph.edge_count());
        for (const int degree : degrees) assert(degree == 0);
    }
    for (unsigned code = 0; code < 729; ++code) {
        std::vector<cyaron::DirectedDegree> degrees(3);
        unsigned digits = code;
        for (int u = 0; u < 3; ++u) {
            for (int v = 0; v < 3; ++v) {
                if (u == v) continue;
                degrees[u].out += digits % 3;
                degrees[v].in += digits % 3;
                digits /= 3;
            }
        }
        auto graph = cyaron::Graph::from_directed_degree_sequence(degrees, rng, {1, 1}, false, true);
        graph.switch_edges(20, rng, false, true);
        for (const auto& edge : graph.edges()) {
            assert(edge.from != edge.to);
            --degrees[edge.from - 1].out;
            --degrees[edge.to - 1].in;
        }
        for (const auto& [in, out] : degrees) assert(in == 0 && out == 0);
    }
    const auto directed_loop = cyaron::Graph::from_directed_degree_sequence({{1, 1}}, rng, {2, 2}, true);
    assert(directed_loop.edge_count() == 1 && directed_loop.edges()[0].from == directed_loop.edges()[0].to);
    const auto spfa = cyaron::Graph::hack_spfa(9, rng, {}, 0);
    assert(spfa.edge_count() == 10);
    const auto shaped = cyaron::Graph::tree(5, rng, {.directed = true}, 0.5, 0.5);
    assert(shaped.edges()[1].from == 2 && shaped.edges()[2].from == 1);
    cyaron::Graph parallel(2);
    parallel.add_edge(1, 2, 5);
    parallel.add_edge(1, 2, 7);
    const auto matrix = parallel.adjacency_matrix(0LL, [](auto current, const auto& edge) {
        return current + edge.weight;
    });
    assert(matrix[1][2] == 12 && matrix[2][1] == 12);
    bool rejected = false;
    try {
        (void)cyaron::Graph::from_degree_sequence({3, 3, 1, 1}, rng);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    // Every degree sequence induced by a loopless directed graph on four vertices.
    for (unsigned mask = 0; mask < (1u << 12); ++mask) {
        std::vector<cyaron::DirectedDegree> degrees(4);
        unsigned bit = 0;
        for (int from = 0; from < 4; ++from) {
            for (int to = 0; to < 4; ++to) {
                if (from == to) continue;
                if ((mask >> bit++) & 1u) {
                    ++degrees[from].out;
                    ++degrees[to].in;
                }
            }
        }
        const auto realization = cyaron::Graph::from_directed_degree_sequence(degrees, rng);
        assert(realization.directed());
        arcs.clear();
        for (const auto& edge : realization.edges()) {
            assert(edge.from != edge.to);
            arcs.emplace(edge.from, edge.to);
            --degrees[edge.from - 1].out;
            --degrees[edge.to - 1].in;
        }
        assert(arcs.size() == realization.edge_count());
        for (const auto& [in, out] : degrees) assert(in == 0 && out == 0);
    }
    rejected = false;
    try {
        (void)cyaron::Graph::from_directed_degree_sequence({{1, 1}, {0, 0}}, rng);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    const auto tree = cyaron::Graph::binary_tree(1000, rng, {.directed = true});
    assert(tree.edge_count() == 999);
    std::vector<int> children(1001);
    for (const auto& edge : tree.edges()) {
        assert(edge.from < edge.to);
        assert(++children[edge.from] <= 2);
    }

    const auto queries = cyaron::RangeQuery::random(1000, rng, {{-3, 9}, {7, 8}},
        {.mode = cyaron::RangeQueryMode::less, .big_query = 1});
    assert(queries.size() == 1000);
    for (const auto& query : queries) {
        assert(-3 <= query.left[0] && query.right[0] <= 9);
        assert(query.right[0] - query.left[0] >= 5);
        assert(query.left[1] == 7 && query.right[1] == 8);
    }
    const auto point_query = cyaron::RangeQuery::random(1, rng, {{5, 5}}, {.big_query = 1});
    assert(point_query[0].left[0] == 5 && point_query[0].right[0] == 5);
    const auto weighted = cyaron::RangeQuery::random_weighted(2, rng, {{5, 5}, {-1, -1}},
        [](std::size_t index, const auto& left, const auto& right) {
            return std::vector{static_cast<long long>(index), left.front() + right.back()};
        });
    assert(weighted.size() == 2 && weighted.front().weights == (std::vector<long long>{1, 4}));
    std::ostringstream query_output;
    query_output << weighted.back();
    assert(query_output.str() == "5 -1 5 -1 2 4");

    cyaron::Graph first(3);
    first.add_edge(1, 3, 11);
    const cyaron::Graph empty(0);
    const auto second = cyaron::Graph::chain(2, rng);
    cyaron::Merger merger({first, empty, second});
    merger.add_edge({0, 2}, {2, 1}, -7);
    const auto& merged = merger.graph();
    assert(merged.vertex_count() == 5 && merged.edge_count() == 3);
    assert(merged.edges()[0].weight == 11);
    assert(merged.edges()[1].from == 4 && merged.edges()[1].to == 5);
    assert(merged.edges()[2].from == 2 && merged.edges()[2].to == 4 && merged.edges()[2].weight == -7);
    const auto components = cyaron::Merger::component(5, 10, rng, {3, 3});
    assert(components.vertex_count() == 15 && components.edge_count() == 30);
    for (const auto& edge : components.edges()) assert((edge.from - 1) / 5 == (edge.to - 1) / 5);

    cyaron::ParagraphOptions paragraph{.word_count = {1, 1}, .word_length = {2, 2},
        .termination_probability = 0, .charset = "a", .sentence_separators = ",",
        .sentence_terminators = "."};
    assert(rng.paragraph(3, paragraph) == "Aa, aa, aa.");
    paragraph.termination_probability = 1;
    assert(rng.paragraph(cyaron::Range<std::size_t>{2, 2}, paragraph) == "Aa. Aa.");

    const std::vector<cyaron::Point> points{{0, 0}, {4, 0}, {4, 4}, {0, 4}, {2, 2}};
    auto duplicated = points;
    duplicated.push_back(points.front());
    const auto hull = cyaron::Polygon::convex_hull(duplicated);
    assert(hull.points().size() == 4 && hull.area() == 16 && hull.perimeter() == 16);
    assert(cyaron::Polygon::convex_hull({{0, 0}, {2, 2}, {1, 1}}).points().size() == 2);
    const auto polygon = cyaron::Polygon::simple_polygon(points);
    assert(polygon.points().size() == points.size() && polygon.area() == 12);
    const auto generated_hull = cyaron::Polygon::convex_hull(1000, rng);
    assert(cyaron::Polygon::convex_hull(generated_hull.points()).points().size() == 1000);
    const auto map_coordinate = [](long double value) { return std::llround(value * 100000); };
    assert(cyaron::Polygon::convex_hull(30, rng, map_coordinate, map_coordinate).points().size() == 30);

    cyaron::default_random().seed(42);
    assert(cyaron::randint(5, 5) == 5 && cyaron::randrange(10, 9, -2) == 10);
    assert(cyaron::String::random(3, "x") == "xxx");
    assert(cyaron::String::random({0, 0}, std::vector<std::string>{"word"}) == "word");
    assert(cyaron::String::random_sentence(2, {.charset = "A", .sentence_terminators = "."})
        .back() == '.');
    assert(cyaron::String::random_paragraph(2, {.word_count_range = 1, .word_length_range = 1,
        .charset = "a", .termination_percentage = 0, .sentence_separators = ",",
        .sentence_terminators = "."}) == "A, a.");
    assert(cyaron::String::random_regular("x{2}") == "xx");
    assert(cyaron::Vector::random_unique_vector().size() == 5);
    const auto ints = cyaron::Vector::random(2, {2, {-5, -5}}, cyaron::VectorRandomMode::repeatable);
    assert(std::get<cyaron::Vector::IntVector>(ints)[0][1] == -5);
    const auto large_int = cyaron::Vector::random(1, {{9007199254740993LL, 9007199254740993LL}});
    assert(std::get<cyaron::Vector::IntVector>(large_int)[0][0] == 9007199254740993LL);
    const auto floats = cyaron::Vector::random(2, {{2.5, 2.5}}, cyaron::VectorRandomMode::floating);
    assert(std::get<cyaron::Vector::FloatVector>(floats)[0][0] == 2.5);
    assert(cyaron::Vector::get_vector(2, {2, 3}, 7) == (std::vector<std::uint64_t>{1, 2}));

    const auto loop_graph = cyaron::Graph::graph(1, 3, {.weight_gen = [] { return 7; }});
    assert(loop_graph.edge_count() == 3 && loop_graph.edges().front().weight == 7);
    assert(cyaron::Graph::UDAG(1, 2).edge_count() == 2);
    const auto compat_dag = cyaron::Graph::DAG(5, 4);
    assert(compat_dag.directed() && compat_dag.edge_count() == 4);
    for (const auto& edge : compat_dag.iterate_edges()) assert(edge.start() < edge.end());
    const auto parents = cyaron::Graph::tree(5, 0, 0, {.directed = true, .father_gen = [](int) { return 1; }});
    for (const auto& edge : parents.edges()) assert(edge.from == 1);
    assert(parallel.to_str(false, cyaron::Edge::unweighted_edge) == "1 2\n1 2");
    assert(parallel.to_matrix()(1, 2) == 7 && parallel.to_matrix()(2, 1) == -1);
    const cyaron::GraphMatrix matrix_compat(parallel);
    assert(matrix_compat(1, 2) == 7);
    cyaron::SwitchGraph switching({{1, 2}, {3, 4}});
    switching.remove(2, 1);
    switching.insert(1, 4);
    assert(switching.edge_count() == 2);
    assert(cyaron::Graph::from_degree_sequence({2, 2, 2}).edge_count() == 3);
    assert(cyaron::Merger::component(3, 0, 4).vertex_count() == 12);
    cyaron::Merger combined(first, second);
    assert(combined.to_str() == "1 3 11\n4 5 1");

    const auto intervals = cyaron::RangeQuery::random(2, {{4, 4}, 5});
    assert(intervals.size() == 2 && intervals[0].left[0] == 4 && intervals[0].left[1] >= 1);
    const auto single = cyaron::RangeQuery::get_one_query({{5, 5}},
        [](std::size_t i, const auto&, const auto&) { return std::tuple{i, "tag"}; });
    std::ostringstream single_output;
    single_output << single;
    assert(single_output.str() == "5 5 1 tag");
    cyaron::Sequence<int> sequence([](long long i, const auto& get) { return get(i - 1) + 1; },
                                  std::map<long long, int>{{5, 20}});
    assert(sequence.get(6) == 21);
    {
        cyaron::IO io(root / "compat.in", root / "compat.out");
        io.input_writeln(4);
        io.output_writeln(123);
        const auto appended = io.output_gen("echo 456", cyaron::OutputGenOptions{.time_limit = 2});
        assert(appended.exit_code == 0);
        cyaron::Compare::output({io}, {.std = io, .max_workers = 2});
        bool mismatched = false;
        try {
            cyaron::Compare::output({io}, {.std = root / "expected.out"});
        } catch (const cyaron::CompareMismatch&) {
            mismatched = true;
        }
        assert(mismatched);
        io.flush_buffer();
        std::ifstream actual(*io.output_filename());
        std::string line;
        assert(std::getline(actual, line) && line == "123");
        assert(std::getline(actual, line) && line.starts_with("456"));
        cyaron::Compare::program({"echo 233", "echo 233"}, {.input = &io, .std_program = "echo 233", .max_workers = 2});
    }
    std::filesystem::remove_all(root);
}
