#include <cctype>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

#include "mdt/order_book.hpp"

namespace {

// Prices are entered as decimals and stored as integer ticks with scale 100,
// i.e. 1 tick = 0.01 (2 decimals, enough for USDT pairs in this demo).
constexpr double kTickScale = 100.0;

std::optional<std::int64_t> to_ticks(double price) {
    const double ticks = price * kTickScale;
    // INT64_MAX rounds up to 2^63 as a double. Keep the upper bound exclusive.
    if (!(ticks >= -0x1p63 && ticks < 0x1p63)) {
        return std::nullopt;
    }
    return static_cast<std::int64_t>(std::llround(ticks));
}

double to_price(std::int64_t ticks) {
    return static_cast<double>(ticks) / kTickScale;
}

void print_help() {
    std::cout << "Commands:\n"
              << "  A <id> <B|S> <price> <qty>   add a limit order\n"
              << "  C <id>                       cancel an order\n"
              << "  M <id> <qty>                 modify order quantity\n"
              << "  P                            print top 5 levels and summary\n"
              << "  D <n>                        print top n levels and summary\n"
              << "  H                            show this help\n"
              << "  Q                            quit\n"
              << "Prices use 2 decimals, e.g. A 1 B 421.50 0.5\n";
}

void print_book(const mdt::OrderBook& book, std::size_t n_levels) {
    const auto bids = book.depth(mdt::Side::Buy, n_levels);
    const auto asks = book.depth(mdt::Side::Sell, n_levels);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "      BIDS qty @ price   |   price @ qty ASKS\n";
    const std::size_t rows = std::max(bids.size(), asks.size());
    if (rows == 0) {
        std::cout << "      (empty book)\n";
    }
    for (std::size_t i = 0; i < rows; ++i) {
        if (i < bids.size()) {
            std::cout << std::setw(10) << std::setprecision(3) << bids[i].total_qty
                      << " @ " << std::setw(9) << std::setprecision(2)
                      << to_price(bids[i].price_ticks);
        } else {
            std::cout << std::setw(22) << " ";
        }
        std::cout << "   |   ";
        if (i < asks.size()) {
            std::cout << std::setw(9) << std::setprecision(2)
                      << to_price(asks[i].price_ticks) << " @ " << std::setw(10)
                      << std::setprecision(3) << asks[i].total_qty;
        }
        std::cout << "\n";
    }

    std::cout << std::setprecision(2) << "best bid: ";
    if (auto bid = book.best_bid()) {
        std::cout << to_price(*bid);
    } else {
        std::cout << "n/a";
    }
    std::cout << "  best ask: ";
    if (auto ask = book.best_ask()) {
        std::cout << to_price(*ask);
    } else {
        std::cout << "n/a";
    }
    std::cout << "  spread: ";
    if (auto spread = book.spread()) {
        std::cout << to_price(*spread);
    } else {
        std::cout << "n/a";
    }
    std::cout << "  mid: ";
    if (auto mid = book.mid()) {
        std::cout << *mid / kTickScale;
    } else {
        std::cout << "n/a";
    }
    std::cout << "  orders: " << book.order_count() << "\n";
}

enum class CommandResult { Accepted, Rejected, Quit };

CommandResult handle_command(mdt::OrderBook& book, const std::string& line, bool strict) {
    std::istringstream input(line);
    std::string command;
    if (!(input >> command) || command.size() != 1) {
        std::cout << "unknown command, type H for help\n";
        return CommandResult::Rejected;
    }

    const auto op = std::toupper(static_cast<unsigned char>(command[0]));
    // In strict mode "M 7.25" must not modify order 7 to quantity .25.
    auto read_args = [&](auto&... args) {
        auto read = [&](auto& value) {
            return (input >> value) && (!strict || input.eof() || std::isspace(input.peek()));
        };
        return (read(args) && ...) && (!strict || (input >> std::ws).eof());
    };
    if (strict && (op == 'P' || op == 'H' || op == 'Q') && !(input >> std::ws).eof()) {
        std::cout << "usage: " << static_cast<char>(op) << "\n";
        return CommandResult::Rejected;
    }

    switch (op) {
    case 'A': {
        mdt::OrderId id;
        std::string side_token;
        double price;
        double qty;
        if (!read_args(id, side_token, price, qty) ||
            (side_token != "B" && side_token != "S")) {
            std::cout << "usage: A <id> <B|S> <price> <qty>\n";
            return CommandResult::Rejected;
        }
        const mdt::Side side = side_token == "B" ? mdt::Side::Buy : mdt::Side::Sell;
        const auto ticks = to_ticks(price);
        if (!ticks) {
            std::cout << "add rejected: invalid or out-of-range price\n";
            return CommandResult::Rejected;
        }
        if (book.add(id, side, *ticks, qty)) {
            std::cout << "added order " << id << "\n";
        } else {
            std::cout << "add rejected: duplicate id or non-positive qty\n";
            return CommandResult::Rejected;
        }
        return CommandResult::Accepted;
    }
    case 'C': {
        mdt::OrderId id;
        if (!read_args(id)) {
            std::cout << "usage: C <id>\n";
            return CommandResult::Rejected;
        }
        if (book.cancel(id)) {
            std::cout << "cancelled order " << id << "\n";
        } else {
            std::cout << "cancel rejected: unknown id\n";
            return CommandResult::Rejected;
        }
        return CommandResult::Accepted;
    }
    case 'M': {
        mdt::OrderId id;
        double qty;
        if (!read_args(id, qty)) {
            std::cout << "usage: M <id> <qty>\n";
            return CommandResult::Rejected;
        }
        if (book.modify(id, qty)) {
            std::cout << "modified order " << id << "\n";
        } else {
            std::cout << "modify rejected: unknown id or non-positive qty\n";
            return CommandResult::Rejected;
        }
        return CommandResult::Accepted;
    }
    case 'P':
        print_book(book, 5);
        return CommandResult::Accepted;
    case 'D': {
        std::size_t n_levels;
        input >> std::ws;
        if ((strict && input.peek() == '-') || !read_args(n_levels) || n_levels == 0) {
            std::cout << "usage: D <n>\n";
            return CommandResult::Rejected;
        }
        print_book(book, n_levels);
        return CommandResult::Accepted;
    }
    case 'H':
        print_help();
        return CommandResult::Accepted;
    case 'Q':
        return CommandResult::Quit;
    default:
        std::cout << "unknown command, type H for help\n";
        return CommandResult::Rejected;
    }
}

bool flush_output() {
    if (!std::cout.flush() || std::ferror(stdout)) {
        std::cerr << "Error: cannot write output.\n";
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    const bool strict = argc == 2 && std::string_view(argv[1]) == "--strict";
    if (argc != 1 && !strict) {
        std::cerr << "Usage: book_demo [--strict]\n";
        return 1;
    }

    std::size_t line_number = 0;
    std::cout << "book_demo - in-memory limit order book\n";
    print_help();

    mdt::OrderBook book;
    std::string line;
    while (true) {
        std::cout << "> ";
        if (!flush_output()) {
            return 1;
        }
        std::getline(std::cin, line);
        // A synchronized stream can report EOF on a stdio read error,
        // even after extracting part of a command.
        if (std::ferror(stdin) || std::cin.bad() || (std::cin.fail() && !std::cin.eof())) {
            std::cerr << "Error: cannot read input.\n";
            return 1;
        }
        if (!std::cin) {
            break;
        }
        ++line_number;
        if (line.empty() || (strict && line == "\r")) {
            continue;
        }
        const auto result = handle_command(book, line, strict);
        if (result == CommandResult::Quit) {
            break;
        }
        if (strict && result == CommandResult::Rejected) {
            std::cerr << "Error: command rejected at line " << line_number << ".\n";
            return 1;
        }
    }
    std::cout << "bye\n";
    return flush_output() ? 0 : 1;
}
