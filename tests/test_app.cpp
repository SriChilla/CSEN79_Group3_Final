// Tests for the whole app: runs small scripts and checks the exact output.
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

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

// Runs a script on the default book and returns its trade log.
std::vector<team::trade> trades_after(const std::string& script)
{
    std::istringstream input(script);
    std::ostringstream output;
    team::order_book<list_queue> book(output, false);
    team::run_commands(input, output, false, book);
    return book.trades();
}

// Checks that every list and tree type prints exactly the expected output.
void check_all(const std::string& script, const std::string& expected)
{
    CHECK(run_script<list_queue>(script) == expected);
    CHECK(run_script<vector_queue>(script) == expected);
    CHECK(run_script<list_queue, team::stl_map>(script) == expected);
    CHECK(run_script<vector_queue, team::stl_map>(script) == expected);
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
    check_all("SELL s 1 100 50.00\n"
               "BUY b 2 40 51.00\n"
               "BOOK\n",
               "REST 1 100 50.00\n"
               "TRADE 2 1 40 50.00\n"
               "ASK 50.00 60 1\n"
               "END\n");
}

TEST_CASE("a market order sweeps several prices, logs each fill in order, and skips comment lines") {
    std::string script = "# comment\n"
                         "SELL s 1 10 50.00\n"
                         "\n"
                         "SELL s 2 10 51.00\n"
                         "MARKET BUY b 3 15\n"
                         "HISTORY b\n";
    std::vector<team::trade> log = trades_after(script);
    REQUIRE(log.size() == 2);
    CHECK(log[0].cmd == 3);
    CHECK(log[0].buy_id == 3);
    CHECK(log[0].sell_id == 1);
    CHECK(log[0].qty == 10);
    CHECK(log[0].price == 5000);
    CHECK(log[1].sell_id == 2);
    CHECK(log[1].qty == 5);
    CHECK(log[1].price == 5100);

    check_all(script,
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
    check_all("SELL s 1 10 50.00\n"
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
    check_all("BUY a 1 10 50.123\n"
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
    check_all("BUY a 1 10 50.00\n"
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
    check_all("BUY a 1 10 49.00\n"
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

TEST_CASE("a sell trades at the resting bid's price and the buy id comes first") {
    check_all("BUY a 1 10 50.00\n"
              "SELL b 2 10 49.00\n",
              "REST 1 10 50.00\n"
              "TRADE 1 2 10 50.00\n");
}

TEST_CASE("orders at the same price fill oldest first") {
    check_all("SELL a 1 5 50.00\n"
              "SELL b 2 5 50.00\n"
              "SELL c 3 5 50.00\n"
              "BUY d 4 7 50.00\n"
              "BOOK\n",
              "REST 1 5 50.00\n"
              "REST 2 5 50.00\n"
              "REST 3 5 50.00\n"
              "TRADE 4 1 5 50.00\n"
              "TRADE 4 2 2 50.00\n"
              "ASK 50.00 8 2\n"
              "END\n");
}

TEST_CASE("a limit buy stops at its price and rests the rest") {
    check_all("SELL a 1 5 50.00\n"
              "SELL a 2 5 51.00\n"
              "SELL a 3 5 52.00\n"
              "BUY b 4 20 51.00\n"
              "BOOK\n",
              "REST 1 5 50.00\n"
              "REST 2 5 51.00\n"
              "REST 3 5 52.00\n"
              "TRADE 4 1 5 50.00\n"
              "TRADE 4 2 5 51.00\n"
              "REST 4 10 51.00\n"
              "ASK 52.00 5 1\n"
              "BID 51.00 10 1\n"
              "END\n");
}

TEST_CASE("a limit sell stops at its price and rests the rest") {
    check_all("BUY a 1 5 50.00\n"
              "BUY a 2 5 49.00\n"
              "SELL b 3 8 49.50\n",
              "REST 1 5 50.00\n"
              "REST 2 5 49.00\n"
              "TRADE 1 3 5 50.00\n"
              "REST 3 3 49.50\n");
}

TEST_CASE("orders that do not cross both rest") {
    check_all("SELL a 1 5 51.00\n"
              "BUY b 2 5 50.99\n"
              "BOOK\n",
              "REST 1 5 51.00\n"
              "REST 2 5 50.99\n"
              "ASK 51.00 5 1\n"
              "BID 50.99 5 1\n"
              "END\n");
}

TEST_CASE("a market sell takes the highest bids first and drops what is left") {
    check_all("BUY a 1 5 49.00\n"
              "BUY a 2 5 50.00\n"
              "MARKET SELL b 3 20\n"
              "BOOK\n"
              "HISTORY b\n",
              "REST 1 5 49.00\n"
              "REST 2 5 50.00\n"
              "TRADE 2 3 5 50.00\n"
              "TRADE 1 3 5 49.00\n"
              "UNFILLED 3 10\n"
              "END\n"
              "#3 PLACE 3 SELL 20 MKT\n"
              "#3 FILL 3 5 50.00\n"
              "#3 FILL 3 5 49.00\n"
              "#3 UNFILLED 3 10\n"
              "END\n");
}

TEST_CASE("a market order on an empty book fills nothing") {
    check_all("MARKET BUY a 1 10\n"
              "BOOK\n",
              "UNFILLED 1 10\n"
              "END\n");
}

TEST_CASE("a market order that fills exactly prints no UNFILLED") {
    check_all("SELL a 1 5 50.00\n"
              "MARKET BUY b 2 5\n"
              "BOOK\n",
              "REST 1 5 50.00\n"
              "TRADE 2 1 5 50.00\n"
              "END\n");
}

TEST_CASE("cancelling a partly filled order returns what is left") {
    check_all("SELL a 1 10 50.00\n"
              "BUY b 2 4 50.00\n"
              "CANCEL 1\n"
              "BOOK\n",
              "REST 1 10 50.00\n"
              "TRADE 2 1 4 50.00\n"
              "CANCELLED 1 6\n"
              "END\n");
}

TEST_CASE("cancelling the last order at a price removes only that level") {
    check_all("BUY a 1 5 50.00\n"
              "BUY a 2 5 49.00\n"
              "CANCEL 1\n"
              "BOOK\n",
              "REST 1 5 50.00\n"
              "REST 2 5 49.00\n"
              "CANCELLED 1 5\n"
              "BID 49.00 5 1\n"
              "END\n");
}

TEST_CASE("cancelling the middle order keeps the others in time order") {
    check_all("SELL a 1 5 50.00\n"
              "SELL b 2 5 50.00\n"
              "SELL c 3 5 50.00\n"
              "CANCEL 2\n"
              "BUY d 4 10 50.00\n",
              "REST 1 5 50.00\n"
              "REST 2 5 50.00\n"
              "REST 3 5 50.00\n"
              "CANCELLED 2 5\n"
              "TRADE 4 1 5 50.00\n"
              "TRADE 4 3 5 50.00\n");
}

TEST_CASE("BOOK adds up the quantity and counts the orders at each price") {
    check_all("BUY a 1 5 50.00\n"
              "BUY b 2 7 50.00\n"
              "BUY c 3 1 49.00\n"
              "BOOK\n",
              "REST 1 5 50.00\n"
              "REST 2 7 50.00\n"
              "REST 3 1 49.00\n"
              "BID 50.00 12 2\n"
              "BID 49.00 1 1\n"
              "END\n");
}

TEST_CASE("BOOK with no depth shows at most 5 levels on each side") {
    std::string script, expected;
    for (int i = 1; i <= 6; ++i)
    {
        script += "SELL a " + std::to_string(i) + " 1 " + std::to_string(50 + i) + "\n";
        expected += "REST " + std::to_string(i) + " 1 " + std::to_string(50 + i) + ".00\n";
    }
    for (int i = 1; i <= 6; ++i)
    {
        script += "BUY b " + std::to_string(10 + i) + " 1 " + std::to_string(50 - i) + "\n";
        expected += "REST " + std::to_string(10 + i) + " 1 " + std::to_string(50 - i) + ".00\n";
    }
    script += "BOOK\n";
    for (int i = 1; i <= 5; ++i)
        expected += "ASK " + std::to_string(50 + i) + ".00 1 1\n";
    for (int i = 1; i <= 5; ++i)
        expected += "BID " + std::to_string(50 - i) + ".00 1 1\n";
    expected += "END\n";
    check_all(script, expected);
}

TEST_CASE("BOOK on an empty book and BOOK 0 print only END") {
    check_all("BOOK\n"
              "BUY a 1 5 50.00\n"
              "BOOK 0\n",
              "END\n"
              "REST 1 5 50.00\n"
              "END\n");
}

TEST_CASE("prices always print with two decimals") {
    check_all("BUY a 1 1 50\n"
              "BUY a 2 1 50.5\n"
              "BUY a 3 1 0.05\n"
              "BOOK\n",
              "REST 1 1 50.00\n"
              "REST 2 1 50.50\n"
              "REST 3 1 0.05\n"
              "BID 50.50 1 1\n"
              "BID 50.00 1 1\n"
              "BID 0.05 1 1\n"
              "END\n");
}

TEST_CASE("HISTORY shows both sides of a trade with the command number") {
    check_all("SELL s 1 5 50.00\n"
              "# not a command\n"
              "BUY b 2 5 50.00\n"
              "HISTORY s\n"
              "HISTORY b\n",
              "REST 1 5 50.00\n"
              "TRADE 2 1 5 50.00\n"
              "#1 PLACE 1 SELL 5 50.00\n"
              "#2 FILL 1 5 50.00\n"
              "END\n"
              "#2 PLACE 2 BUY 5 50.00\n"
              "#2 FILL 2 5 50.00\n"
              "END\n");
}

TEST_CASE("HISTORY 0 prints only END") {
    check_all("BUY a 1 5 50.00\n"
              "HISTORY a 0\n",
              "REST 1 5 50.00\n"
              "END\n");
}

TEST_CASE("lines with errors still count as commands") {
    check_all("FOO\n"
              "BUY a 1 x 50.00\n"
              "BUY a 1 5 50.00\n"
              "HISTORY a\n",
              "ERROR unknown command\n"
              "ERROR bad command\n"
              "REST 1 5 50.00\n"
              "#3 PLACE 1 BUY 5 50.00\n"
              "END\n");
}

TEST_CASE("IDs stay used after a cancel and after a market order") {
    check_all("BUY a 1 5 50.00\n"
              "CANCEL 1\n"
              "BUY a 1 5 50.00\n"
              "MARKET SELL b 2 5\n"
              "SELL b 2 5 50.00\n"
              "CANCEL 1\n",
              "REST 1 5 50.00\n"
              "CANCELLED 1 5\n"
              "ERROR duplicate id 1\n"
              "UNFILLED 2 5\n"
              "ERROR duplicate id 2\n"
              "ERROR unknown order 1\n");
}

TEST_CASE("the wrong number of words is a bad command") {
    check_all("BUY a 1 5\n"
              "BUY a 1 5 50.00 extra\n"
              "MARKET BUY a 2\n"
              "MARKET HOLD a 2 5\n"
              "MARKET buy a 2 5\n"
              "CANCEL\n"
              "CANCEL 1 2\n"
              "BOOK 1 2\n"
              "HISTORY\n"
              "HISTORY a 1 2\n"
              "STATS now\n",
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n");
}

TEST_CASE("numbers that are not valid make a bad command") {
    check_all("BUY a 0 5 50.00\n"
              "BUY a 1 5 0\n"
              "BUY a 1 5 0.00\n"
              "BUY a 1 5 .50\n"
              "BUY a 1 5 50.\n"
              "BUY a 1 5 5e1\n"
              "BUY a 1 -5 50.00\n"
              "BUY a 1234567890123456 5 50.00\n"
              "MARKET SELL a 1 0\n"
              "CANCEL -1\n"
              "BOOK -2\n"
              "HISTORY a x\n",
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n"
              "ERROR bad command\n");
}

TEST_CASE("the largest 15-digit ID works") {
    check_all("BUY a 999999999999999 1 50.00\n"
              "CANCEL 999999999999999\n",
              "REST 999999999999999 1 50.00\n"
              "CANCELLED 999999999999999 1\n");
}

TEST_CASE("extra spaces between words are fine") {
    check_all("BUY   a  1   5   50.00\n"
              "   CANCEL 1   \n",
              "REST 1 5 50.00\n"
              "CANCELLED 1 5\n");
}

TEST_CASE("read_price turns prices into whole cents") {
    long long cents = 0;
    CHECK(team::read_price("50", cents));
    CHECK(cents == 5000);
    CHECK(team::read_price("50.1", cents));
    CHECK(cents == 5010);
    CHECK(team::read_price("50.10", cents));
    CHECK(cents == 5010);
    CHECK(team::read_price("0.01", cents));
    CHECK(cents == 1);
    CHECK(team::read_price("123456.78", cents));
    CHECK(cents == 12345678);

    const char* bad[] = {"0", "0.00", "", ".5", "5.", "50.123", "-1", "5e2", "1.2.3", "abc", "50,00"};
    for (const char* text : bad)
        CHECK_FALSE(team::read_price(text, cents));
}

TEST_CASE("read_number accepts only digits, up to 15 of them") {
    long long value = 0;
    CHECK(team::read_number("0", value));
    CHECK(value == 0);
    CHECK(team::read_number("42", value));
    CHECK(value == 42);
    CHECK(team::read_number("999999999999999", value));
    CHECK(value == 999999999999999LL);

    const char* bad[] = {"", "-1", "+1", "1.5", "12a", "1234567890123456", " 1"};
    for (const char* text : bad)
        CHECK_FALSE(team::read_number(text, value));
}

TEST_CASE("STATS prints only lines that start with STATS") {
    std::string output = run_script<list_queue>("SELL a 1 5 50.00\n"
                                                "BUY b 2 5 50.00\n"
                                                "STATS\n");
    CHECK(output.find("STATS trades 1 resting_orders 0 price_levels 0\n") != std::string::npos);
    std::istringstream lines(output);
    std::string line;
    int stats_lines = 0;
    while (std::getline(lines, line))
        if (line.rfind("STATS ", 0) == 0)
            ++stats_lines;
    CHECK(stats_lines >= 4);
    CHECK(without_stats(output) == "REST 1 5 50.00\nTRADE 2 1 5 50.00\n");
}

TEST_CASE("--stats hides errors and results but still prints STATS") {
    std::string output = run_script<vector_queue>("FOO\n"
                                                  "BUY a 1 x 50.00\n"
                                                  "BUY a 1 5 50.00\n"
                                                  "BOOK\n"
                                                  "STATS\n", true);
    CHECK(!output.empty());
    CHECK(without_stats(output).empty());
}

// Makes a random but valid script of n commands.
std::string random_script(int n, unsigned seed)
{
    std::mt19937 random(seed);
    std::string script;
    const char* users[] = {"ann", "ben", "cat", "dan"};
    long long next_id = 1;
    for (int i = 0; i < n; ++i)
    {
        int choice = static_cast<int>(random() % 100);
        std::string user = users[random() % 4];
        std::string qty = std::to_string(1 + random() % 20);
        std::string price = std::to_string(95 + random() % 11) + "." + std::to_string(random() % 2 * 5) + "0";
        if (choice < 40)
            script += "BUY " + user + " " + std::to_string(next_id++) + " " + qty + " " + price + "\n";
        else if (choice < 80)
            script += "SELL " + user + " " + std::to_string(next_id++) + " " + qty + " " + price + "\n";
        else if (choice < 84)
            script += "MARKET " + std::string(random() % 2 ? "BUY " : "SELL ") + user + " " + std::to_string(next_id++) + " " + qty + "\n";
        else if (choice < 96)
            script += "CANCEL " + std::to_string(1 + random() % next_id) + "\n";
        else if (choice < 98)
            script += "BOOK 3\n";
        else
            script += "HISTORY " + user + " 4\n";
    }
    return script;
}

TEST_CASE("every list and tree type prints the same output on long random scripts") {
    for (unsigned seed = 1; seed <= 5; ++seed)
    {
        std::string script = random_script(3000, seed);
        std::string expected = without_stats(run_script<list_queue>(script));
        CHECK(expected.find("ERROR bad command") == std::string::npos);
        CHECK(without_stats(run_script<vector_queue>(script)) == expected);
        CHECK(without_stats(run_script<list_queue, team::stl_map>(script)) == expected);
        CHECK(without_stats(run_script<vector_queue, team::stl_map>(script)) == expected);
    }
}

TEST_CASE("a random script leaves the book with no crossed prices") {
    std::string output = run_script<list_queue>(random_script(5000, 99) + "BOOK 1\n");
    std::size_t ask = output.rfind("ASK ");
    std::size_t bid = output.rfind("BID ");
    if (ask != std::string::npos && bid != std::string::npos && bid > ask)
    {
        double best_ask = std::stod(output.substr(ask + 4));
        double best_bid = std::stod(output.substr(bid + 4));
        CHECK(best_bid < best_ask);
    }
}
