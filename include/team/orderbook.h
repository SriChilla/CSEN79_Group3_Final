#pragma once
// The order book. Queue is the list used at each price (dlist or stl_queue).
// Tree holds each side's price levels (avl_tree or stl_map). Bids are stored
// under -price, so on both sides the best price is the tree's smallest key.
// Every fill is saved in the trade log in the order it happened.

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <ostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "avl_tree.h"
#include "hash_table.h"
#include "kit/counters.h"

namespace team
{
    struct order
    {
        long long id;
        std::string user;
        long long qty;
    };

    // One fill. price is in whole cents and cmd is the command that made it.
    struct trade
    {
        long long cmd;
        long long buy_id;
        long long sell_id;
        long long qty;
        long long price;
    };

    // Turns whole cents into text, for example 5030 becomes "50.30".
    inline std::string format_price(long long cents)
    {
        return std::to_string(cents / 100) + (cents % 100 < 10 ? ".0" : ".") + std::to_string(cents % 100);
    }

    template <class Queue, template <class, class> class Tree = avl_tree>
    class order_book
    {
    public:
        // Starts an empty book that prints to output (only STATS if stats_mode is on).
        order_book(std::ostream& output, bool stats_mode) : out(output)
        {
            stats_only = stats_mode;
            work_visits = 0;
            work_moves = 0;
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
            work_visits = 0;
            work_moves = 0;
            std::string price_text = is_market ? "MKT" : format_price(price);
            record(user, cmd, "PLACE " + std::to_string(id) + (is_buy ? " BUY " : " SELL ") +
                              std::to_string(qty) + " " + price_text);

            order incoming{id, user, qty};
            match(is_buy ? asks : bids, is_buy, is_market, price, incoming, cmd);

            std::string left = std::to_string(id) + " " + std::to_string(incoming.qty);
            if (incoming.qty > 0 && is_market)
            {
                print("UNFILLED " + left);
                record(user, cmd, "UNFILLED " + left);
            }
            else if (incoming.qty > 0)
            {
                level_node* lv = (is_buy ? bids : asks).insert(is_buy ? -price : price);
                std::uint64_t visits = lv->data.orders.stats().visits, moves = lv->data.orders.stats().moves;
                resting.insert(id, resting_info{is_buy, lv, lv->data.orders.push_back(incoming)});
                add_work(lv->data.orders, visits, moves);
                lv->data.total_qty += incoming.qty;
                print("REST " + left + " " + price_text);
            }
            record_work(is_market ? "MARKET" : (is_buy ? "BUY" : "SELL"));
        }

        // Cancels a resting order and prints how much of it was left.
        void cancel(long long cmd, long long id)
        {
            resting_info* found = resting.find(id);
            if (found == NULL)
            {
                print("ERROR unknown order " + std::to_string(id));
                return;
            }
            work_visits = 0;
            work_moves = 0;
            level_node* lv = found->lv;
            std::uint64_t visits = lv->data.orders.stats().visits, moves = lv->data.orders.stats().moves;
            order removed = lv->data.orders.erase(found->where);
            add_work(lv->data.orders, visits, moves);
            lv->data.total_qty -= removed.qty;
            if (lv->data.orders.empty())
                remove_level(found->is_buy ? bids : asks, lv);
            resting.erase(id);

            std::string text = std::to_string(id) + " " + std::to_string(removed.qty);
            print("CANCELLED " + text);
            record(removed.user, cmd, "CANCEL " + text);
            record_work("CANCEL");
        }

        // Prints up to depth price levels on each side, best first.
        void book(long long depth)
        {
            if (stats_only)
                return;
            print_side(asks, "ASK", depth);
            print_side(bids, "BID", depth);
            out << "END\n";
        }

        // Prints a user's events, or only the last n (n < 0 means all).
        void history(const std::string& user, long long n)
        {
            if (stats_only)
                return;
            const std::vector<std::string>& events = history_log[user];
            std::size_t start = 0;
            if (n >= 0 && static_cast<std::size_t>(n) < events.size())
                start = events.size() - n;
            for (std::size_t i = start; i < events.size(); ++i)
                out << events[i] << "\n";
            out << "END\n";
        }

        // Prints the counters. This prints even when stats_only is on.
        void stats()
        {
            kit::Counters total = retired_stats;
            for (level_node* lv = asks.minimum(); lv != NULL; lv = lv->next)
                total += lv->data.orders.stats();
            for (level_node* lv = bids.minimum(); lv != NULL; lv = lv->next)
                total += lv->data.orders.stats();
            kit::Counters tree_total = asks.stats();
            tree_total += bids.stats();
            out << "STATS trades " << trade_log.size() << " resting_orders " << resting.size()
                << " price_levels " << asks.size() + bids.size() << "\n";
            total.print(out, "STATS queue");
            tree_total.print(out, "STATS tree");
            resting.stats().print(out, "STATS index");

            for (auto& entry : per_type)
            {
                const work_totals& t = entry.second;
                out << "STATS " << entry.first << " count=" << t.count
                    << " avg_visits=" << static_cast<double>(t.visits) / t.count
                    << " max_visits=" << t.max_visits
                    << " avg_moves=" << static_cast<double>(t.moves) / t.count
                    << " max_moves=" << t.max_moves << "\n";
            }
        }

        // Returns the trade log: every fill so far, oldest first.
        const std::vector<trade>& trades() const
        {
            return trade_log;
        }

    private:
        struct level
        {
            Queue orders;
            long long total_qty = 0;
        };

        typedef Tree<long long, level> side_tree;
        typedef typename side_tree::node level_node;

        struct resting_info
        {
            bool is_buy;
            level_node* lv;
            typename Queue::handle where;
        };

        struct work_totals
        {
            std::uint64_t count = 0;
            std::uint64_t visits = 0;
            std::uint64_t moves = 0;
            std::uint64_t max_visits = 0;
            std::uint64_t max_moves = 0;
        };

        // Fills the incoming order against the other side, best price first.
        void match(side_tree& opposite, bool is_buy, bool is_market, long long limit,
                   order& incoming, long long cmd)
        {
            while (incoming.qty > 0 && !opposite.empty())
            {
                level_node* best = opposite.minimum();
                long long price = std::abs(best->key);
                if (!is_market && (is_buy ? price > limit : price < limit))
                    break;

                order& oldest = best->data.orders.front();
                long long fill = std::min(incoming.qty, oldest.qty);
                std::string fill_text = std::to_string(fill) + " " + format_price(price);
                long long buy_id = is_buy ? incoming.id : oldest.id;
                long long sell_id = is_buy ? oldest.id : incoming.id;
                print("TRADE " + std::to_string(buy_id) + " " + std::to_string(sell_id) + " " + fill_text);
                record(incoming.user, cmd, "FILL " + std::to_string(incoming.id) + " " + fill_text);
                record(oldest.user, cmd, "FILL " + std::to_string(oldest.id) + " " + fill_text);
                trade_log.push_back(trade{cmd, buy_id, sell_id, fill, price});

                incoming.qty -= fill;
                oldest.qty -= fill;
                best->data.total_qty -= fill;
                if (oldest.qty == 0)
                {
                    resting.erase(oldest.id);
                    std::uint64_t visits = best->data.orders.stats().visits, moves = best->data.orders.stats().moves;
                    best->data.orders.pop_front();
                    add_work(best->data.orders, visits, moves);
                }
                if (best->data.orders.empty())
                    remove_level(opposite, best);
            }
        }

        // Saves an empty level's list counters, then removes the level from its tree.
        void remove_level(side_tree& side, level_node* lv)
        {
            retired_stats += lv->data.orders.stats();
            long long key = lv->key;
            side.erase(key);
        }

        // Prints one side of the book, best price first.
        void print_side(side_tree& side, const std::string& label, long long depth)
        {
            for (level_node* lv = side.minimum(); lv != NULL && depth > 0; lv = lv->next, --depth)
                out << label << " " << format_price(std::abs(lv->key)) << " "
                    << lv->data.total_qty << " " << lv->data.orders.size() << "\n";
        }

        // Prints one line unless stats_only is on.
        void print(const std::string& text)
        {
            if (!stats_only)
                out << text << "\n";
        }

        // Adds an event to a user's history.
        void record(const std::string& user, long long cmd, const std::string& text)
        {
            history_log[user].push_back("#" + std::to_string(cmd) + " " + text);
        }

        // Adds the work a list counted since it had these visits and moves.
        void add_work(const Queue& orders, std::uint64_t visits, std::uint64_t moves)
        {
            work_visits += orders.stats().visits - visits;
            work_moves += orders.stats().moves - moves;
        }

        // Adds this command's list work to the totals for its command type.
        void record_work(const std::string& type)
        {
            work_totals& t = per_type[type];
            ++t.count;
            t.visits += work_visits;
            t.moves += work_moves;
            t.max_visits = std::max(t.max_visits, work_visits);
            t.max_moves = std::max(t.max_moves, work_moves);
        }

        std::ostream& out;
        bool stats_only;
        std::vector<trade> trade_log;
        side_tree asks;
        side_tree bids;
        hash_table<long long, resting_info> resting;
        std::unordered_set<long long> used_ids;
        std::unordered_map<std::string, std::vector<std::string>> history_log;
        kit::Counters retired_stats;
        std::uint64_t work_visits;
        std::uint64_t work_moves;
        std::map<std::string, work_totals> per_type;
    };
}