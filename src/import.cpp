#include "import.h"

#include <sstream>

namespace studycards {
namespace {

std::string trim(const std::string& text) {
    const char* whitespace = " \t\r\n";
    const std::size_t begin = text.find_first_not_of(whitespace);
    if (begin == std::string::npos) return "";
    const std::size_t end = text.find_last_not_of(whitespace);
    return text.substr(begin, end - begin + 1);
}

}  // namespace

ImportResult parse_card_file(std::istream& in) {
    ImportResult result;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::string front;
        std::string back;
        const std::size_t tab = line.find('\t');
        if (tab != std::string::npos) {
            front = trim(line.substr(0, tab));
            back = trim(line.substr(tab + 1));
        } else {
            const std::size_t sep = line.find("::");
            if (sep != std::string::npos) {
                front = trim(line.substr(0, sep));
                back = trim(line.substr(sep + 2));
            }
        }
        if (front.empty() || back.empty()) {
            ++result.skipped;
            continue;
        }
        result.rows.emplace_back(front, back);
    }
    return result;
}

ImportResult parse_card_text(const std::string& text) {
    std::istringstream in(text);
    return parse_card_file(in);
}

}  // namespace studycards
