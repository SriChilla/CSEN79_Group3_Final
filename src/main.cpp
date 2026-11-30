// FILE: main.cpp
// Runs the order book on commands from a file or standard input.

#include <fstream>
#include <iostream>
#include <string>

#include "team/commands.h"
#include "team/dlist.h"
#include "team/stl_queue.h"

// Runs the commands on a book that uses Queue as the list at each price.
template <class Queue>
void run(std::istream& input, bool stats_only)
{
    team::order_book<Queue> book(std::cout, stats_only);
    team::run_commands(input, std::cout, stats_only, book);
}

// Reads --stats, --type=main|alt and an optional file name, then runs the commands.
// The handout's names --quiet and --impl= also work.
int main(int argc, char* argv[])
{
    std::ios::sync_with_stdio(false);
    bool stats_only = false;
    std::string type = "main";
    std::string file_name;
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--stats" || arg == "--quiet")
            stats_only = true;
        else if (arg.rfind("--type=", 0) == 0 || arg.rfind("--impl=", 0) == 0)
            type = arg.substr(7);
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
        run<team::dlist<team::order>>(input, stats_only);
    else if (type == "alt")
        run<team::stl_queue<team::order>>(input, stats_only);
    else
    {
        std::cerr << "unknown --type value " << type << " (use main or alt)\n";
        return 1;
    }
    return 0;
}