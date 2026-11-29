#pragma once
// The order book. Queue is the list used at each price (dlist or stl_queue).
// Bids are stored under -price so both sides keep their best price first.

#include <algorithm>
#include <cstdlib>
#include <map>
#include <ostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "kit/counters.h"

namespace team
{
    struct order
    {
        long long id;
        std::string user;
        long long qty;
    };

    // Turns whole cents into text, for example 5030 becomes "50.30".
    inline std::string format_price(long long cents)
    {
        return std::to_string(cents / 100) + (cents % 100 < 10 ? ".0" : ".") + std::to_string(cents % 100);
    }

    template <class Queue>
    class order_book
    {
    public:
        // Starts an empty book that prints to output (nothing if quiet_mode is on).
        order_book(std::ostream& output, bool quiet_mode) : out(output)
        {
            quiet = quiet_mode;
            trade_count = 0;
        }

        // Places a BUY or SELL. A market order ignores price and never rests.
        void place(long long cmd, bool is_buy, bool is_market, const std::string& user,
                   long long id, long long qty, long long price)
        {
            if (used_ids.count(id) > 0)
            {
                print("ERROR duplicate id " + std::to_string(id));
                return;
            }
            used_ids.insert(id);
            std::string price_text = is_market ? "MKT" : format_price(price);
            record(user, cmd, "PLACE " + std::to_string(id) + (is_buy ? " BUY " : " SELL ") +
                              std::to_string(qty) + " " + price_text);

            order incoming{id, user, qty};
            match(is_buy ? asks : bids, is_buy, is_market, price, incoming, cmd);
            if (incoming.qty == 0)
                return;

            std::string left = std::to_string(id) + " " + std::to_string(incoming.qty);
            if (is_market)
            {
                print("UNFILLED " + left);
                record(user, cmd, "UNFILLED " + left);
            }
            else
            {
                long long key = is_buy ? -price : price;
                level& lv = (is_buy ? bids : asks)[key];
                resting[id] = resting_info{is_buy, key, lv.orders.push_back(incoming)};
                lv.total_qty += incoming.qty;
                print("REST " + left + " " + price_text);
            }
        }

        // Cancels a resting order and prints how much of it was left.
        void cancel(long long cmd, long long id)
        {
            auto found = resting.find(id);
            if (found == resting.end())
            {
                print("ERROR unknown order " + std::to_string(id));
                return;
            }
            side_map& side = found->second.is_buy ? bids : asks;
            auto lv = side.find(found->second.key);
            order removed = lv->second.orders.erase(found->second.where);
            lv->second.total_qty -= removed.qty;
            if (lv->second.orders.empty())
            {
                retired_stats += lv->second.orders.stats();
                side.erase(lv);
            }
            resting.erase(found);

            std::string text = std::to_string(id) + " " + std::to_string(removed.qty);
            print("CANCELLED " + text);
            record(removed.user, cmd, "CANCEL " + text);
        }

        // Prints up to depth price levels on each side, best first.
        void book(long long depth)
        {
            if (quiet)
                return;
            print_side(asks, "ASK", depth);
            print_side(bids, "BID", depth);
            out << "END\n";
        }

        // Prints a user's events, or only the last n (n < 0 means all).
        void history(const std::string& user, long long n)
        {
            if (quiet)
                return;
            const std::vector<std::string>& events = history_log[user];
            std::size_t start = 0;
            if (n >= 0 && static_cast<std::size_t>(n) < events.size())
                start = events.size() - n;
            for (std::size_t i = start; i < events.size(); ++i)
                out << events[i] << "\n";
            out << "END\n";
        }

        // Prints the counters. This prints even in quiet mode.
        void stats()
        {
            kit::Counters total = retired_stats;
            for (auto& entry : asks)
                total += entry.second.orders.stats();
            for (auto& entry : bids)
                total += entry.second.orders.stats();
            out << "STATS trades " << trade_count << " resting_orders " << resting.size()
                << " price_levels " << asks.size() + bids.size() << "\n";
            total.print(out, "STATS queue");
        }

    private:
        struct level
        {
            Queue orders;
            long long total_qty = 0;
        };

        struct resting_info
        {
            bool is_buy;
            long long key;
            typename Queue::handle where;
        };

        typedef std::map<long long, level> side_map;

        // Fills the incoming order against the other side, best price first.
        void match(side_map& opposite, bool is_buy, bool is_market, long long limit,
                   order& incoming, long long cmd)
        {
            while (incoming.qty > 0 && !opposite.empty())
            {
                auto best = opposite.begin();
                long long price = std::abs(best->first);
                if (!is_market && (is_buy ? price > limit : price < limit))
                    break;

                order& oldest = best->second.orders.front();
                long long fill = std::min(incoming.qty, oldest.qty);
                std::string fill_text = std::to_string(fill) + " " + format_price(price);
                long long buy_id = is_buy ? incoming.id : oldest.id;
                long long sell_id = is_buy ? oldest.id : incoming.id;
                print("TRADE " + std::to_string(buy_id) + " " + std::to_string(sell_id) + " " + fill_text);
                record(incoming.user, cmd, "FILL " + std::to_string(incoming.id) + " " + fill_text);
                record(oldest.user, cmd, "FILL " + std::to_string(oldest.id) + " " + fill_text);
                ++trade_count;

                incoming.qty -= fill;
                oldest.qty -= fill;
                best->second.total_qty -= fill;
                if (oldest.qty == 0)
                {
                    resting.erase(oldest.id);
                    best->second.orders.pop_front();
                }
                if (best->second.orders.empty())
                {
                    retired_stats += best->second.orders.stats();
                    opposite.erase(best);
                }
            }
        }

        // Prints one side of the book, best price first.
        void print_side(side_map& side, const std::string& label, long long depth)
        {
            for (auto lv = side.begin(); lv != side.end() && depth > 0; ++lv, --depth)
                out << label << " " << format_price(std::abs(lv->first)) << " "
                    << lv->second.total_qty << " " << lv->second.orders.size() << "\n";
        }

        // Prints one line unless quiet is on.
        void print(const std::string& text)
        {
            if (!quiet)
                out << text << "\n";
        }

        // Adds an event to a user's history.
        void record(const std::string& user, long long cmd, const std::string& text)
        {
            history_log[user].push_back("#" + std::to_string(cmd) + " " + text);
        }

        std::ostream& out;
        bool quiet;
        long long trade_count;
        side_map asks;
        side_map bids;
        std::unordered_map<long long, resting_info> resting;
        std::unordered_set<long long> used_ids;
        std::unordered_map<std::string, std::vector<std::string>> history_log;
        kit::Counters retired_stats;
    };
}