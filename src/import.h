#pragma once

#include <istream>
#include <string>
#include <utility>
#include <vector>

namespace studycards {

struct ImportResult {
    std::vector<std::pair<std::string, std::string>> rows;  // front, back
    int skipped = 0;                                        // lines that were not a card
};

// Parses a card file. One card per line, either "front<TAB>back" or
// "front :: back". Blank lines and lines starting with '#' are ignored.
ImportResult parse_card_file(std::istream& in);
ImportResult parse_card_text(const std::string& text);

}  // namespace studycards
