#pragma once
// FILE: commands.h
// Reads commands one line at a time, checks them, and calls the order book.

#include <istream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

#include "team/orderbook.h"

namespace team
{
    // Reads a whole number made only of digits (at most 15). Returns false if text is not one.
    inline bool read_number(const std::string& text, long long& value)
    {
        if (text.empty() || text.size() > 15)
            return false;
        value = 0;
        for (char c : text)
        {
            if (c < '0' || c > '9')
                return false;
            value = value * 10 + (c - '0');
        }
        return true;
    }

    // Reads a price like 50, 50.1 or 50.10 into whole cents. Returns false if it is not valid.
    inline bool read_price(const std::string& text, long long& cents)
    {
        std::size_t dot = text.find('.');
        long long dollars = 0;
        long long part = 0;
        if (!read_number(text.substr(0, dot), dollars))
            return false;
        if (dot != std::string::npos)
        {
            std::string fraction = text.substr(dot + 1);
            if (fraction.empty() || fraction.size() > 2 || !read_number(fraction, part))
                return false;
            if (fraction.size() == 1)
                part *= 10;
        }
        cents = dollars * 100 + part;
        return cents > 0;
    }

    // Runs every command from input on the book. A bad line prints an ERROR and is skipped.
    template <class Queue, template <class, class> class Tree>
    void run_commands(std::istream& input, std::ostream& out, bool stats_only, order_book<Queue, Tree>& book)
    {
        std::string line;
        long long cmd = 0;
        while (std::getline(input, line))
        {
            std::istringstream split(line);
            std::vector<std::string> words;
            std::string word;
            while (split >> word)
                words.push_back(word);
            if (words.empty() || words[0][0] == '#')
                continue;
            ++cmd;

            const std::string& command = words[0];
            long long id = 0, qty = 0, price = 0, n = 0;
            bool ok = true;

            if (command == "BUY" || command == "SELL")
            {
                ok = words.size() == 5 && read_number(words[2], id) && id > 0 &&
                     read_number(words[3], qty) && qty > 0 && read_price(words[4], price);
                if (ok)
                    book.place(cmd, command == "BUY", false, words[1], id, qty, price);
            }
            else if (command == "MARKET")
            {
                ok = words.size() == 5 && (words[1] == "BUY" || words[1] == "SELL") &&
                     read_number(words[3], id) && id > 0 && read_number(words[4], qty) && qty > 0;
                if (ok)
                    book.place(cmd, words[1] == "BUY", true, words[2], id, qty, 0);
            }
            else if (command == "CANCEL")
            {
                ok = words.size() == 2 && read_number(words[1], id) && id > 0;
                if (ok)
                    book.cancel(cmd, id);
            }
            else if (command == "BOOK")
            {
                n = 5;
                ok = words.size() == 1 || (words.size() == 2 && read_number(words[1], n));
                if (ok)
                    book.book(n);
            }
            else if (command == "HISTORY")
            {
                n = -1;
                ok = words.size() == 2 || (words.size() == 3 && read_number(words[2], n));
                if (ok)
                    book.history(words[1], n);
            }
            else if (command == "STATS")
            {
                ok = words.size() == 1;
                if (ok)
                    book.stats();
            }
            else
            {
                if (!stats_only)
                    out << "ERROR unknown command\n";
                continue;
            }

            if (!ok && !stats_only)
                out << "ERROR bad command\n";
        }
    }
}