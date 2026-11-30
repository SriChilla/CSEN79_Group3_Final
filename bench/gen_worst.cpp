// FILE: gen_worst.cpp
// Writes an M4 worst-case order book script to standard output, one for each core structure.
//
//   gen_worst --structure list|tree|hash --n 10000 [--seed 42]
//
// list: every order rests at one price, then they are cancelled in random order.
//       The vector queue has to search for each order and shift everything behind it.
// tree: every order rests at a new, higher price than the one before.
//       Keys that only go up are the worst case for a tree that does not balance itself.
// hash: every order ID is a multiple of 1,048,576, then they are cancelled in random order.
//       With a power-of-two bucket count, all of them land in the same bucket of hash_table.
//
// Half of the n commands are SELLs and half are CANCELs (list and hash), or all are SELLs (tree).
// There are no BUYs, so nothing trades and every order rests.

#include <iostream>
#include <string>
#include <vector>

#include "../tools/rng.h"

int main(int argc, char* argv[])
{
    std::string structure;
    long long n = 10000;
    unsigned long long seed = 42;
    for (int i = 1; i + 1 < argc; i += 2)
    {
        std::string option = argv[i];
        if (option == "--structure")
            structure = argv[i + 1];
        else if (option == "--n")
            n = std::stoll(argv[i + 1]);
        else if (option == "--seed")
            seed = std::stoull(argv[i + 1]);
        else
        {
            std::cerr << "unknown option " << option << "\n";
            return 2;
        }
    }
    if (structure != "list" && structure != "tree" && structure != "hash")
    {
        std::cerr << "usage: gen_worst --structure list|tree|hash --n 10000 [--seed 42]\n";
        return 2;
    }

    kit::Rng rng(seed);
    long long orders = (structure == "tree") ? n : n / 2;
    std::vector<long long> ids;

    for (long long i = 1; i <= orders; ++i)
    {
        long long id = i;
        long long price = 10000;  // 100.00 for list
        if (structure == "tree")
            price = 100 + i;  // 1.01, 1.02, 1.03, ...
        else if (structure == "hash")
        {
            id = i * 1048576;
            price = 10000 + i % 100;
        }
        std::cout << "SELL u" << rng.between(0, 999) << " " << id << " 10 " << kit::cents(price) << "\n";
        ids.push_back(id);
    }

    if (structure == "tree")
        return 0;

    // Cancel every order in a random order (Fisher-Yates shuffle).
    for (long long i = static_cast<long long>(ids.size()) - 1; i > 0; --i)
    {
        long long j = rng.between(0, i);
        long long temp = ids[i];
        ids[i] = ids[j];
        ids[j] = temp;
    }
    for (std::size_t i = 0; i < ids.size(); ++i)
        std::cout << "CANCEL " << ids[i] << "\n";
    return 0;
}
