// FILE: main.cpp
// Runs the order book on commands from a file or standard input.

#include <fstream>
#include <iostream>
#include <string>

#include "team/commands.h"
#include "team/dlist.h"
#include "team/stl_map.h"
#include "team/stl_queue.h"

// Runs the commands on a book that uses Queue as the list at each price and Tree for the price levels.
template <class Queue, template <class, class> class Tree>
void run(std::istream& input, bool stats_only)
{
    team::order_book<Queue, Tree> book(std::cout, stats_only);
    team::run_commands(input, std::cout, stats_only, book);
}

// Picks the price level tree (--tree=avl|map), then runs the commands.
template <class Queue>
int run_with_tree(const std::string& tree, std::istream& input, bool stats_only)
{
    if (tree == "avl")
        run<Queue, team::avl_tree>(input, stats_only);
    else if (tree == "map")
        run<Queue, team::stl_map>(input, stats_only);
    else
    {
        std::cerr << "unknown --tree value " << tree << " (use avl or map)\n";
        return 1;
    }
    return 0;
}

// Reads --stats, --type=main|alt, --tree=avl|map and an optional file name, then runs the commands.
// The handout's names --quiet and --impl= also work.
int main(int argc, char* argv[])
{
    std::ios::sync_with_stdio(false);
    bool stats_only = false;
    std::string type = "main";
    std::string tree = "avl";
    std::string file_name;
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--stats" || arg == "--quiet")
            stats_only = true;
        else if (arg.rfind("--type=", 0) == 0 || arg.rfind("--impl=", 0) == 0)
            type = arg.substr(7);
        else if (arg.rfind("--tree=", 0) == 0)
            tree = arg.substr(7);
        else
            file_name = arg;
    }

    std::ifstream file;
    if (!file_name.empty())
    {
        file.open(file_name);
        if (!file)
        {
            std::cerr << "cannot open " << file_name << "\n";
            return 1;
        }
    }
    std::istream& input = file_name.empty() ? std::cin : file;

    if (type == "main")
        return run_with_tree<team::dlist<team::order>>(tree, input, stats_only);
    if (type == "alt")
        return run_with_tree<team::stl_queue<team::order>>(tree, input, stats_only);
    std::cerr << "unknown --type value " << type << " (use main or alt)\n";
    return 1;
}