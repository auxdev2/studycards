#include "store.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "date.h"

namespace fs = std::filesystem;

namespace studycards {
namespace {

std::string escape_field(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (char c : in) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '\t': out += "\\t"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            default: out += c;
        }
    }
    return out;
}

std::string unescape_field(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '\\' && i + 1 < in.size()) {
            const char next = in[++i];
            switch (next) {
                case 't': out += '\t'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case '\\': out += '\\'; break;
                default: out += next; break;
            }
        } else {
            out += in[i];
        }
    }
    return out;
}

std::string format_ef(double value) {
    std::ostringstream out;
    out << std::setprecision(10) << value;
    return out.str();
}

long long parse_ll(const std::string& text, long long fallback) {
    try {
        return std::stoll(text);
    } catch (const std::exception&) {
        return fallback;
    }
}

int parse_int(const std::string& text, int fallback) {
    try {
        return std::stoi(text);
    } catch (const std::exception&) {
        return fallback;
    }
}

double parse_double(const std::string& text, double fallback) {
    try {
        return std::stod(text);
    } catch (const std::exception&) {
        return fallback;
    }
}

}  // namespace

std::string data_dir() {
    if (const char* dir = std::getenv("STUDYCARDS_DATA_DIR"); dir != nullptr && *dir != '\0') {
        return std::string(dir);
    }
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg != nullptr && *xdg != '\0') {
        return std::string(xdg) + "/studycards";
    }
    if (const char* home = std::getenv("HOME"); home != nullptr && *home != '\0') {
        return std::string(home) + "/.local/share/studycards";
    }
    throw std::runtime_error("cannot find a data directory: set $HOME or $STUDYCARDS_DATA_DIR");
}

std::string slugify(const std::string& name) {
    std::string out;
    bool pending_dash = false;
    for (unsigned char c : name) {
        if (std::isalnum(c) != 0) {
            if (pending_dash && !out.empty()) out += '-';
            pending_dash = false;
            out += static_cast<char>(std::tolower(c));
        } else {
            pending_dash = true;
        }
    }
    if (out.empty()) return "deck";
    return out;
}

std::string deck_path(const std::string& deck_name) {
    return data_dir() + "/decks/" + slugify(deck_name) + ".txt";
}

Deck load_deck(const std::string& name) {
    Deck deck;
    deck.name = name;
    std::ifstream in(deck_path(name));
    if (!in) return deck;

    std::string line;
    Card* current = nullptr;
    bool first_line = true;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (first_line) {
            first_line = false;
            if (line.rfind("studycards-deck", 0) == 0) continue;
        }
        if (line == "card") {
            deck.cards.push_back(Card{});
            current = &deck.cards.back();
            continue;
        }
        const std::size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        const std::string key = line.substr(0, tab);
        const std::string value = line.substr(tab + 1);
        if (key == "deck") {
            deck.name = unescape_field(value);
            continue;
        }
        if (current == nullptr) continue;
        if (key == "id") {
            current->id = parse_ll(value, current->id);
        } else if (key == "front") {
            current->front = unescape_field(value);
        } else if (key == "back") {
            current->back = unescape_field(value);
        } else if (key == "ef") {
            current->ef = parse_double(value, current->ef);
        } else if (key == "interval") {
            current->interval = parse_int(value, current->interval);
        } else if (key == "reps") {
            current->reps = parse_int(value, current->reps);
        } else if (key == "lapses") {
            current->lapses = parse_int(value, current->lapses);
        } else if (key == "due") {
            int64_t days = 0;
            if (parse_iso_date(value, days)) current->due = days;
        } else if (key == "last") {
            int64_t days = 0;
            if (parse_iso_date(value, days)) current->last_review = days;
        }
    }
    return deck;
}

void save_deck(const Deck& deck) {
    const fs::path path(deck_path(deck.name));
    std::error_code ec;
    if (!path.parent_path().empty()) {
        fs::create_directories(path.parent_path(), ec);
        if (ec) throw std::runtime_error("cannot create " + path.parent_path().string() + ": " + ec.message());
    }

    std::ostringstream out;
    out << "studycards-deck\t1\n";
    out << "deck\t" << escape_field(deck.name) << "\n";
    for (const Card& card : deck.cards) {
        out << "card\n";
        out << "id\t" << card.id << "\n";
        out << "front\t" << escape_field(card.front) << "\n";
        out << "back\t" << escape_field(card.back) << "\n";
        out << "ef\t" << format_ef(card.ef) << "\n";
        out << "interval\t" << card.interval << "\n";
        out << "reps\t" << card.reps << "\n";
        out << "lapses\t" << card.lapses << "\n";
        out << "due\t" << format_iso_date(card.due) << "\n";
        out << "last\t" << (card.last_review < 0 ? std::string("-") : format_iso_date(card.last_review)) << "\n";
    }

    const fs::path tmp = path.string() + ".tmp";
    {
        std::ofstream file(tmp, std::ios::binary | std::ios::trunc);
        if (!file) throw std::runtime_error("cannot write " + tmp.string());
        file << out.str();
        if (!file) throw std::runtime_error("failed while writing " + tmp.string());
    }
    fs::rename(tmp, path, ec);
    if (ec) {
        fs::remove(tmp, ec);
        throw std::runtime_error("cannot replace " + path.string());
    }
}

std::vector<std::string> list_decks() {
    std::vector<std::string> names;
    std::error_code ec;
    const fs::path dir = fs::path(data_dir()) / "decks";
    if (!fs::exists(dir, ec)) return names;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".txt") continue;
        const Deck deck = load_deck(entry.path().stem().string());
        if (!deck.name.empty()) names.push_back(deck.name);
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    return names;
}

long long next_card_id(const Deck& deck) {
    long long highest = 0;
    for (const Card& card : deck.cards) {
        if (card.id > highest) highest = card.id;
    }
    return highest + 1;
}

}  // namespace studycards
