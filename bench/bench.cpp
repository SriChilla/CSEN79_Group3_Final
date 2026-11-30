// FILE: bench.cpp
// Times the order book on a workload file and adds one row to a CSV file.
// Timing rules from the handout: the file is read before the clock starts,
// nothing is printed while timing, and the time is the median of 5 runs.
//
//   bench app  <workload file> <workload name> main|alt [csv file]
//   bench tree <workload file> <workload name> main|alt [csv file]
//   bench hash <workload file> <workload name> main|alt [csv file]
//
// app:  replays every command on the whole order book. main|alt means the same as the app's --type.
// tree: replays every command with the linked list at each price, and avl_tree (main) or stl_map (alt)
//       for the price levels. main|alt means the same as the app's --tree=avl|map.
// hash: replays only the order ID index work (insert, find, erase) on hash_table (main)
//       or stl_hash_table (alt). The list of operations comes from one untimed run of the app.
//
// The CSV file is results/results.csv unless another one is given.

#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "avl_tree.h"
#include "kit/bench.h"
#include "team/commands.h"
#include "team/dlist.h"
#include "team/hash_table.h"
#include "team/stl_hash_table.h"
#include "team/stl_map.h"
#include "team/stl_queue.h"

const int RUNS = 5;

// One operation on the order ID index: 'i' insert, 'f' find, 'e' erase.
struct id_op
{
    char what;
    long long id;
};

// Same size as resting_info in orderbook.h (a bool and two pointers), so memory numbers match the app.
struct fake_info
{
    bool is_buy;
    void* level;
    void* where;
};

// Adds up finds that worked, so the compiler cannot skip the finds.
long long found_total = 0;

// Adds the numbers from one "STATS <name>: comparisons=1 visits=2 ..." line to total.
// Lines like "STATS BUY count=4 ..." have no ':' after the name and are skipped.
void add_stats_line(const std::string& line, kit::Counters& total)
{
    std::istringstream words(line);
    std::string stats_word, name, pair;
    words >> stats_word >> name;
    if (name.empty() || name[name.size() - 1] != ':')
        return;
    name = name.substr(0, name.size() - 1);

    while (words >> pair)
    {
        std::size_t equals = pair.find('=');
        if (equals == std::string::npos)
            continue;
        std::string field = pair.substr(0, equals);
        std::uint64_t value = std::stoull(pair.substr(equals + 1));
        if (field == "comparisons")
            total.comparisons += value;
        else if (field == "visits")
            total.visits += value;
        else if (field == "allocations")
            total.allocations += value;
        else if (field == "moves")
            total.moves += value;
        total.extra[name + "_" + field] += value;
    }
}

// Times the whole order book, with Queue as the list at each price and Tree for the price levels.
// operation is the name saved in the CSV row ("replay" for app, "tree_replay" for tree).
template <class Queue, template <class, class> class Tree>
void bench_app(const std::vector<std::string>& lines, const std::string& workload,
               const std::string& type, const std::string& operation, const std::string& csv_file)
{
    std::string text;
    for (std::size_t i = 0; i < lines.size(); ++i)
        text += lines[i] + "\n";

    std::ostringstream sink;
    std::istringstream* input = NULL;
    team::order_book<Queue, Tree>* book = NULL;
    kit::Counters counters;

    double ns = kit::median_ns(RUNS,
        [&] {
            // Not timed: a fresh book and a fresh copy of the commands.
            delete input;
            delete book;
            input = new std::istringstream(text);
            book = new team::order_book<Queue, Tree>(sink, true);
        },
        [&] {
            // Timed: replay every command. With stats_only on, nothing is printed.
            team::run_commands(*input, sink, true, *book);
        },
        [&] {
            // Not timed: read this run's counters from the book's STATS lines.
            sink.str("");
            book->stats();
            counters = kit::Counters();
            std::istringstream stats_lines(sink.str());
            std::string line;
            while (std::getline(stats_lines, line))
                add_stats_line(line, counters);
            sink.str("");
        });
    delete input;
    delete book;

    kit::CsvWriter csv(csv_file);
    csv.row({"group3", "orderbook", workload, type, lines.size(), operation, RUNS, ns, counters});
    std::cout << operation << " " << workload << " " << type << " n=" << lines.size()
              << " median_ns=" << ns << " ns_per_op=" << ns / lines.size() << "\n";
}

// Runs the app once (not timed) and turns its output into the list of order ID index operations:
// REST adds the order, a TRADE that uses up a resting order erases it,
// CANCELLED finds and erases it, and "ERROR unknown order" is a find that misses.
std::vector<id_op> find_id_ops(const std::vector<std::string>& lines)
{
    std::string text;
    for (std::size_t i = 0; i < lines.size(); ++i)
        text += lines[i] + "\n";
    std::istringstream input(text);
    std::ostringstream output;
    team::order_book<team::dlist<team::order> > book(output, false);
    team::run_commands(input, output, false, book);

    std::vector<id_op> ops;
    std::unordered_map<long long, long long> resting_qty;
    std::istringstream out_lines(output.str());
    std::string line;
    while (std::getline(out_lines, line))
    {
        std::istringstream words(line);
        std::string first;
        long long id = 0, other_id = 0, qty = 0;
        words >> first;
        if (first == "REST")
        {
            words >> id >> qty;
            resting_qty[id] = qty;
            ops.push_back(id_op{'i', id});
        }
        else if (first == "TRADE")
        {
            // One of the two IDs is the resting order; the other one just arrived.
            words >> id >> other_id >> qty;
            if (resting_qty.count(id) == 0)
                id = other_id;
            resting_qty[id] -= qty;
            if (resting_qty[id] == 0)
            {
                resting_qty.erase(id);
                ops.push_back(id_op{'e', id});
            }
        }
        else if (first == "CANCELLED")
        {
            words >> id;
            resting_qty.erase(id);
            ops.push_back(id_op{'f', id});
            ops.push_back(id_op{'e', id});
        }
        else if (line.rfind("ERROR unknown order ", 0) == 0)
        {
            id = std::stoll(line.substr(20));
            ops.push_back(id_op{'f', id});
        }
    }
    return ops;
}

// Does every operation on table.
template <class Table>
void replay(Table& table, const std::vector<id_op>& ops)
{
    fake_info info = {false, NULL, NULL};
    for (std::size_t i = 0; i < ops.size(); ++i)
    {
        if (ops[i].what == 'i')
            table.insert(ops[i].id, info);
        else if (ops[i].what == 'f')
            found_total += (table.find(ops[i].id) != NULL);
        else
            table.erase(ops[i].id);
    }
}

// Replays once more (not timed) to find the most items the table held, and the buckets at that time.
// node_bytes is the size of one node, before new rounds it up.
template <class Table>
void add_memory(const std::vector<id_op>& ops, std::size_t node_bytes, kit::Counters& counters)
{
    Table table;
    std::size_t peak = 0, buckets = 0;
    fake_info info = {false, NULL, NULL};
    for (std::size_t i = 0; i < ops.size(); ++i)
    {
        if (ops[i].what == 'i')
            table.insert(ops[i].id, info);
        else if (ops[i].what == 'e')
            table.erase(ops[i].id);
        if (table.size() > peak)
        {
            peak = table.size();
            buckets = table.bucket_count();
        }
    }
    counters.extra["peak_items"] = peak;
    counters.extra["buckets_at_peak"] = buckets;
    counters.extra["node_bytes"] = node_bytes;
    if (peak > 0)
        counters.extra["bytes_per_item"] = (peak * node_bytes + buckets * sizeof(void*)) / peak;
}

// Times only the order ID index on the operations from this workload.
// commands is the number of commands in the workload, saved so plots can use the same N as app rows.
template <class Table>
void bench_hash(const std::vector<id_op>& ops, std::size_t node_bytes, std::size_t commands,
                const std::string& workload, const std::string& type, const std::string& csv_file)
{
    Table* table = NULL;
    kit::Counters counters;

    double ns = kit::median_ns(RUNS,
        [&] {
            delete table;
            table = new Table;
        },
        [&] {
            replay(*table, ops);
        },
        [&] {
            counters = table->stats();
        });
    delete table;
    add_memory<Table>(ops, node_bytes, counters);
    counters.extra["commands"] = commands;

    kit::CsvWriter csv(csv_file);
    csv.row({"group3", "orderbook", workload, type, ops.size(), "id_index", RUNS, ns, counters});
    std::cout << "hash " << workload << " " << type << " n=" << ops.size()
              << " median_ns=" << ns << " ns_per_op=" << ns / ops.size()
              << " found=" << found_total << "\n";
}

int main(int argc, char* argv[])
{
    if (argc < 5 || argc > 6)
    {
        std::cerr << "usage: bench app|tree|hash <workload file> <workload name> main|alt [csv file]\n";
        return 1;
    }
    std::string mode = argv[1];
    std::string file_name = argv[2];
    std::string workload = argv[3];
    std::string type = argv[4];
    std::string csv_file = argc == 6 ? argv[5] : "results/results.csv";

    if ((mode != "app" && mode != "tree" && mode != "hash") || (type != "main" && type != "alt"))
    {
        std::cerr << "usage: bench app|tree|hash <workload file> <workload name> main|alt [csv file]\n";
        return 1;
    }

    // Read the whole file before anything is timed.
    std::vector<std::string> lines = kit::read_lines(file_name);

    if (mode == "app" && type == "main")
        bench_app<team::dlist<team::order>, team::avl_tree>(lines, workload, type, "replay", csv_file);
    else if (mode == "app")
        bench_app<team::stl_queue<team::order>, team::avl_tree>(lines, workload, type, "replay", csv_file);
    else if (mode == "tree" && type == "main")
        bench_app<team::dlist<team::order>, team::avl_tree>(lines, workload, type, "tree_replay", csv_file);
    else if (mode == "tree")
        bench_app<team::dlist<team::order>, team::stl_map>(lines, workload, type, "tree_replay", csv_file);
    else
    {
        std::vector<id_op> ops = find_id_ops(lines);
        // The STL node is estimated from libc++: a next pointer, the saved hash, then the key and value.
        typedef team::hash_table<long long, fake_info> my_table;
        typedef team::stl_hash_table<long long, fake_info> stl_table;
        if (type == "main")
            bench_hash<my_table>(ops, sizeof(my_table::node), lines.size(), workload, type, csv_file);
        else
            bench_hash<stl_table>(ops, 2 * sizeof(void*) + sizeof(std::pair<const long long, fake_info>),
                                  lines.size(), workload, type, csv_file);
    }
    return 0;
}
