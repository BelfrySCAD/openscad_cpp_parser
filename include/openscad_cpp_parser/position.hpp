#pragma once

#include "openscad_cpp_parser/shared_string.hpp"

#include <string>

namespace oscad {

// One Position per node encodes a full source span via start/end byte
// offsets (0-based), plus the 1-indexed line/column of the span's start.
//
// `origin` is shared: every node of one file holds the same buffer, where a
// std::string copied the file's path into each of them (99% of the parser's
// long-string copies, 37% of all allocations running BOSL2's tests).
struct Position {
    SharedString origin;
    int line = 1;
    int column = 1;
    int start_offset = 0;
    int end_offset = 0;
};

// "{origin}:{line}:{column}[{start_offset}:{end_offset}]"
std::string toString(const Position& pos);

} // namespace oscad
