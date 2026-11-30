// Tests for the whole app: runs small scripts and checks the exact output.
#include <fstream>
#include <sstream>
#include <string>

#include "doctest/doctest.h"
#include "team/commands.h"
#include "team/dlist.h"
#include "team/stl_map.h"
#include "team/stl_queue.h"

typedef team::dlist<team::order> list_queue;
typedef team::stl_queue<team::order> vector_queue;

// Runs a script on a book that uses Queue and Tree and returns everything it printed.
template <class Queue, template <class, class> class Tree = team::avl_tree>
std::string run_script(const std::string& script, bool stats_only = false)
{
    std::istringstream input(script);
    std::ostringstream output;
    team::order_book<Queue, Tree> book(output, stats_only);
    team::run_commands(input, output, stats_only, book);
    return output.str();
}

// Checks that both types print exactly the expected output.
void check_both(const std::string& script, const std::string& expected)
{
    CHECK(run_script<list_queue>(script) == expected);
    CHECK(run_script<vector_queue>(script) == expected);
}

// Reads a file from the repo folder, or from one folder up when run from build/.
std::string read_file(const std::string& path)
{
    std::ifstream file(path);
    if (!file)
        file.open("../" + path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

// Removes every line that starts with STATS.
std::string without_stats(const std::string& text)
{
    std::istringstream lines(text);
    std::string line, kept;
    while (std::getline(lines, line))
        if (line.rfind("STATS", 0) != 0)
            kept += line + "\n";
    return kept;
}

TEST_CASE("the sample script matches the expected output with both types") {
    std::string script = read_file("samples/p1_demo.txt");
    std::string expected = read_file("tests/scripts/p1_demo.expected.txt");
    REQUIRE(!script.empty());
    REQUIRE(!expected.empty());
    CHECK(without_stats(run_script<list_queue>(script)) == expected);
    CHECK(without_stats(run_script<vector_queue>(script)) == expected);
}

TEST_CASE("--stats prints only STATS lines") {
    std::string output = run_script<list_queue>(read_file("samples/p1_demo.txt"), true);
    CHECK(!output.empty());
    CHECK(without_stats(output).empty());
}

TEST_CASE("a partial fill trades at the resting price and leaves the rest") {
    check_both("SELL s 1 100 50.00\n"
               "BUY b 2 40 51.00\n"
               "BOOK\n",
               "REST 1 100 50.00\n"
               "TRADE 2 1 40 50.00\n"
               "ASK 50.00 60 1\n"
               "END\n");
}

TEST_CASE("a market order sweeps several prices and comment lines are not counted") {
    check_both("# comment\n"
               "SELL s 1 10 50.00\n"
               "\n"
               "SELL s 2 10 51.00\n"
               "MARKET BUY b 3 15\n"
               "HISTORY b\n",
               "REST 1 10 50.00\n"
               "REST 2 10 51.00\n"
               "TRADE 3 1 10 50.00\n"
               "TRADE 3 2 5 51.00\n"
               "#3 PLACE 3 BUY 15 MKT\n"
               "#3 FILL 3 10 50.00\n"
               "#3 FILL 3 5 51.00\n"
               "END\n");
}

TEST_CASE("filled orders cannot be cancelled and IDs are never reused") {
    check_both("SELL s 1 10 50.00\n"
               "BUY b 2 10 50.00\n"
               "CANCEL 1\n"
               "CANCEL 2\n"
               "SELL s 1 5 50.00\n"
               "MARKET BUY b 3 5\n"
               "BUY b 3 5 49.00\n",
               "REST 1 10 50.00\n"
               "TRADE 2 1 10 50.00\n"
               "ERROR unknown order 1\n"
               "ERROR unknown order 2\n"
               "ERROR duplicate id 1\n"
               "UNFILLED 3 5\n"
               "ERROR duplicate id 3\n");
}

TEST_CASE("bad lines print errors and do not use up their ID") {
    check_both("BUY a 1 10 50.123\n"
               "BUY a 2 0 50.00\n"
               "BUY a 3 10 -1\n"
               "SELL a 4 10\n"
               "CANCEL abc\n"
               "BOOK many\n"
               "buy a 5 10 50.00\n"
               "HELLO\n"
               "BUY a 1 10 50.00\n",
               "ERROR bad command\n"
               "ERROR bad command\n"
               "ERROR bad command\n"
               "ERROR bad command\n"
               "ERROR bad command\n"
               "ERROR bad command\n"
               "ERROR unknown command\n"
               "ERROR unknown command\n"
               "REST 1 10 50.00\n");
}

TEST_CASE("HISTORY prints the last n events, and nothing for a new user") {
    check_both("BUY a 1 10 50.00\n"
               "CANCEL 1\n"
               "HISTORY a 5\n"
               "HISTORY a 1\n"
               "HISTORY nobody\n",
               "REST 1 10 50.00\n"
               "CANCELLED 1 10\n"
               "#1 PLACE 1 BUY 10 50.00\n"
               "#2 CANCEL 1 10\n"
               "END\n"
               "#2 CANCEL 1 10\n"
               "END\n"
               "END\n");
}

TEST_CASE("BOOK shows the best levels first and stops at the depth") {
    check_both("BUY a 1 10 49.00\n"
               "BUY a 2 10 50.00\n"
               "BUY a 3 10 48.00\n"
               "SELL b 4 5 51.00\n"
               "SELL b 5 5 52.00\n"
               "BOOK 1\n",
               "REST 1 10 49.00\n"
               "REST 2 10 50.00\n"
               "REST 3 10 48.00\n"
               "REST 4 5 51.00\n"
               "REST 5 5 52.00\n"
               "ASK 51.00 5 1\n"
               "BID 50.00 10 1\n"
               "END\n");
}

TEST_CASE("the std::map tree prints the same output as the AVL tree") {
    std::string files[] = {"samples/p1_demo.txt", "demo/demo.txt"};
    for (const std::string& path : files) {
        std::string script = read_file(path);
        REQUIRE(!script.empty());
        std::string expected = without_stats(run_script<list_queue>(script));
        CHECK(without_stats(run_script<list_queue, team::stl_map>(script)) == expected);
        CHECK(without_stats(run_script<vector_queue, team::stl_map>(script)) == expected);
    }
}
