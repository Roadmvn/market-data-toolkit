#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "mdt/trade.hpp"

namespace mdt {

struct ParseResult {
    std::vector<Trade> trades;
    std::size_t malformed_lines = 0;
};

// Parses one line of a Binance spot trades CSV:
//   id,price,qty,quote_qty,time,is_buyer_maker,is_best_match
// The ID must be non-negative and both flags valid.
// Price and quantity must be finite and positive,
// quote quantity finite and non-negative, and time at or after the epoch.
// Returns std::nullopt for malformed lines.
std::optional<Trade> parse_line(std::string_view line);

// Accepts an optional UTF-8 BOM and a case-insensitive seven-column header
// on the first nonblank line. Counts malformed lines instead of throwing.
// Throws std::runtime_error only when the file cannot be opened.
ParseResult parse_file(const std::string& path);

} // namespace mdt
